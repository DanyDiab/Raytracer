# Testing Suite Plan

The testing suite will separate correctness checks from performance measurements, with one launcher that can run either group or both.

```text
Testing/
  README.md
  run_tests.sh
  Correctness/
    host/
    cuda/
    fixtures/
  Performance/
    Main.cpp
    TestRegistry.hpp/.cpp
    TestRunner.hpp/.cpp
    RunLog.hpp/.cpp
    TestInstances/
      SponzaRenderTest.cu
      SponzaRenderTest.hpp
    Util/
      CommandRunner.hpp/.cpp
      GitInfo.hpp/.cpp
      SystemInfo.hpp/.cpp
      TestTypes.hpp
    PerformanceLog.jsonl
```

Planned launcher usage:

```bash
./Testing/run_tests.sh
./Testing/run_tests.sh -cor
./Testing/run_tests.sh -perf
./Testing/run_tests.sh -cor -perf
```

With no options, the launcher selects both correctness and performance. `-cor` selects correctness only. `-perf` configures the testing preset, builds `PerformanceInfo`, executes the registered scene profiles, and appends one run record to `Performance/PerformanceLog.jsonl`. Profiles use shared 960×540, 10-sample, 16-bounce, fixed-seed settings across Sponza and a dragon.glb Cornell box, using perspective cameras. Passing both flags selects both groups.

The test launcher's flags are separate from renderer flags. `Flags::ProcessFlags` in `RenderFlags.hpp` currently handles `-dn`, `-pro`, and `-perf` for rendering; its `-perf` means GPU timing for one render, not running the performance-test suite. The launcher should parse `-cor`/`-perf` itself and must not forward those flags to `Raytracer`.

Correctness tests should be organized into host-only and CUDA-backed targets/groups, with CTest labels to select them. The initial `-cor` option runs both groups. If no CUDA runtime device is available, CUDA tests should report skipped while host tests still run. The current project requires a CUDA compiler/toolkit at CMake configure time; making the entire project configurable without CUDA is a separate refactor and is not part of the initial test-suite work.

## Current implementation and workflow

The first four implementation steps are in place:

- CMake has CTest and a pinned GoogleTest dependency (`v1.15.2`), enabled through `BUILD_TESTING`.
- The `testing` configure, build, and test presets use the separate `build-testing/` directory.
- `run_tests.sh` implements the launcher options described above; `-perf` runs `PerformanceInfo` and appends its benchmark parameters, metrics, and metadata to the JSONL log.
- CUDA test helpers wrap the device AABB, triangle, sphere, BVH, and brute-force intersection functions. `DeviceAvailable()` lets CUDA tests skip when no runtime device is available.
- Host and CUDA correctness targets are registered with CTest labels `correctness;host` and `correctness;cuda`.
- The initial deterministic AABB, triangle, and BVH-vs-brute-force tests are implemented. The empty-BVH case also required making BVH construction and traversal handle empty input safely.
- Direct sphere intersection tests are implemented in `Correctness/cuda/SphereIntersectionTests.cpp`: outside, inside, tangent, miss, away-facing, direction-length invariance, and translated-center cases.
- Transform tests are implemented in `Correctness/host/TransformTests.cpp`. They bake geometry through `Mesh::addMeshToScene` and cover translation, rotation, uniform and non-uniform scale, normal handling (inverse-transpose), and baked bounds. Spheres have no transform field, so sphere rotation and non-uniform scale are not tested.
- Mutation checks were run against the transform, sphere, AABB, and mesh code. Each injected bug was caught by its target test, except one sphere mutant (removing the `discriminant < 0` guard) that is behaviorally equivalent because NaN propagation still yields a miss.
- Camera-ray jitter seam: `CameraRayGenerationInfo` has `bool useJitter = true`. `generateRayWithDeviation` scales the random deviation by `useJitter ? 1.0f : 0.0f`, so the PRNG is still advanced and the normal render path is unchanged. `CudaTestHelper` provides `CameraRayForPixel(camInfo, index)` to run the real function from a test. No camera tests exist yet.
- Current status: 30 correctness tests (8 host, 22 CUDA), all passing on a machine with a CUDA device. The seeded render path (`Camera::Render(..., seed)`) is verified to reach `PRNG::initRandStates`; `currTime` is not the RNG seed.
- The release `Raytracer` build succeeds with the jitter change. A full default render is too slow for a quick check (1200×600, 10 spp, 16 bounces); the render-progress (`-pro`) run still needs to be confirmed manually.

Device-level correctness tests require a CUDA-capable test environment. Keep host-only tests, such as scene/resource loading checks, runnable independently where practical.

Use generated in-memory geometry for primitive and BVH cases. Keep tiny, self-contained OBJ/glTF/GLB fixtures under `Correctness/fixtures/` for importer tests. Avoid depending on the downloaded or large assets in `models/` for gating correctness tests; those can be optional integration/stress inputs.

### Configure, build, and run

From the repository root, the launcher configures and builds the testing preset before running correctness tests:

```bash
./Testing/run_tests.sh -cor
```

The equivalent CMake commands are:

```bash
cmake --preset testing
cmake --build --preset testing
ctest --preset testing --output-on-failure
```

To list registered tests:

```bash
ctest --test-dir build-testing -N
```

The current correctness suite contains 30 tests: eight host tests and 22 CUDA tests. CUDA tests skip if no CUDA runtime device is available; host tests remain runnable. The performance runner records BVH build time, AABB/primitive/hit traversal totals and normalized rates, and end-to-end camera render time for each registered perspective scene profile. Scene loading is outside the measured intervals.

### Adding tests

- Put host-only GoogleTest sources in `Correctness/host/`, add them to `RaytracerHostCorrectnessTests`, and register/discover them with the `correctness;host` CTest labels.
- Put CUDA-backed GoogleTest sources in `Correctness/cuda/`, add them to `RaytracerCudaCorrectnessTests`, and use the `correctness;cuda` labels. Use `Testing::CudaTest::DeviceAvailable()` to skip device tests when no runtime device is present.
- Use `CudaTestHelper.cuh` for host-callable wrappers around device-only operations rather than duplicating kernels and CUDA memory transfers in individual tests.
- Keep geometry/BVH fixtures small and deterministic. Put self-contained importer assets in `Correctness/fixtures/`.

## Correctness

Correctness tests should use hand-built geometry and deterministic rays wherever possible. The initial test inventory is:

GoogleTest is the proposed assertion/test framework, with CTest discovering and grouping the test cases. Most tests can be ordinary host-side C++; methods that are `__device__`-only (such as ray/AABB and BVH traversal) need a small CUDA `__global__` test kernel called by a host-side GoogleTest case.

### Projection coverage

Where a test depends on camera-generated rays or rendered images, parameterize it to run with **both perspective and orthographic cameras**. Apply this to camera-ray generation, BVH comparisons using camera rays, and small render regression fixtures. Record the projection type in performance results too. Primitive intersection tests themselves are projection-independent and do not need duplicate cases.

### Geometry and math

- **AABBs:** construct bounds for triangles and spheres; test rays that miss, enter, exit, start inside, travel parallel to a slab, have negative directions, or graze a face/edge/corner.
- **Triangles:** hit and miss from both sides; parallel and coplanar rays; edge/vertex hits; degenerate and skinny triangles; positive hit distance; valid barycentrics that sum to one; interpolated UVs and normals.
- **Spheres:** outside hits, inside hits, tangent hits, misses, and rays directed away from the sphere.
- **Transforms:** verify translated, rotated, and uniformly/non-uniformly scaled geometry, normals, and bounds.
- **Camera rays:** center, corner, and off-center rays for both projection types; check origins/directions, normalized and orthogonal camera basis, and expected FOV/aspect behavior.

### BVH correctness

- Compare BVH traversal against a brute-force scan for the same deterministic rays and small fixtures.
- Check hit/miss, closest distance, material index, UVs, and normals—not just whether both methods hit something.
- Cover empty, one-shape, two-shape, odd/even shape counts, overlapping objects, identical centroids, negative coordinates, and degenerate bounds.
- Include fixed-seed randomized scenes/rays and compare every result to the brute-force reference.

Tree depth is **not** a correctness test and does not measure spatial quality. Median splits can give a balanced depth while still producing poor pruning.

### Loading and scene integration

- Load representative OBJ, and GLB fixtures; verify expected primitive counts and finite positions/normals.
- Verify node transforms and supported triangle list/strip/fan conversion.
- Check every primitive material index, material texture index, texture image index, and decoded image dimensions are valid.
- Test that combining two models remaps materials, textures, and images without cross-linking resources.
- Confirm missing, malformed, or unsupported files fail safely and report useful errors.
- Smoke-test each registered scene: it loads, has valid camera settings, and produces the expected number of shapes.

Animation and frame-advancement tests are deferred until the animation system has a more standardized design.

### Materials and rendering

- Test diffuse, metallic, dielectric/transmission, and emissive behavior with fixed random seeds.
- Check UV texture samples at known coordinates and verify emission factors affect emitted radiance.
- Render tiny deterministic fixtures; check pixel count, finite colors, expected hit/background regions, and no NaNs/Infs.
- Add golden-image tests only after RNG seeds and render settings are controllable; use tolerances rather than exact floating-point equality.

Suggested implementation order: primitives/AABBs, BVH-versus-brute-force, scene/resource invariants, then stochastic material and image tests. Brute-force fixtures should remain small; do not use them on production scenes.

### Remaining correctness coverage

Done: direct sphere intersection cases and transform coverage (see the implementation status above).

Next, in order:

1. **Camera rays (in progress).** Write perspective and orthographic camera-ray tests using `CameraRayForPixel` with `useJitter = false` for exact pixel-center checks: center, corner, and off-center rays; origins and directions; normalized and orthogonal camera basis; FOV and aspect behavior. Parameterize over both projection types. Then add one or two seeded tests on the normal jittered path, checking the deviation stays within the ±1 pixel envelope. Run mutation checks on these tests as well.
2. **OBJ/glTF/GLB importer fixtures.** Tiny, self-contained fixtures under `Correctness/fixtures/`. Verify primitive counts, finite positions and normals, node transforms, triangle list/strip/fan conversion, and that malformed or missing files fail safely with useful errors.
3. **Resource and scene invariants.** Every primitive material index, texture index, and image index is valid; decoded image dimensions are valid; combining two models remaps materials, textures, and images without cross-linking.
4. **Registered-scene smoke tests.** Each registered scene loads, has valid camera settings, and produces the expected shape count.
5. **Deterministic material and texture checks.** UV samples at known coordinates; emission factors scale emitted radiance; diffuse, metallic, and dielectric behavior with fixed seeds.
6. **Tiny render regressions and golden images.** Only after the render settings are confirmed controllable for a small deterministic render. Use tolerances, not exact float equality.
7. **Animation and frame-advancement tests.** Still deferred until the animation system is standardized.

## Performance (initial runner)

`PerformanceInfo` runs the explicit test registry, captures each test's parameters and metrics, and appends one JSON object per complete run to `Performance/PerformanceLog.jsonl`. Each record includes its UTC timestamp, run-level Git and system metadata, and test results with relevant render settings and named metrics with values and units. Camera-render timing covers the complete `Camera::Render` call; scene loading is outside all measured intervals. If a test throws or otherwise reports an error, the run aborts without appending a performance record.

### Multi-scene profiling framework

The performance suite runs a consistent set of measurements across a registry of scenes. Shared benchmark settings remain separate from scene-specific setup:

- `PerformanceConfig` holds common parameters such as resolution, samples per pixel, maximum bounces, random seed, and any shared projection settings.
- A performance-scene wrapper holds a scene name, the configured `Scenes::SceneInfo`, and scene metadata such as primitive count. Reuse `Scenes::SceneInfo` for the renderer-facing camera, viewport, and primitives; do not add benchmark-only metadata to the application scene type.
- Each scene loader accepts `const PerformanceConfig&`, fills in that scene's geometry, camera placement, and other scene-specific details, applies the common render settings, and returns the configured performance-scene wrapper.
- Each registered per-scene profile test accepts the common config and a scene definition/loader. It invokes that loader once, runs the measurements below against the loaded scene, and reports the scene parameters and all metrics as a `TestResult`. This keeps scene loading out of measured intervals without loading the same assets once per measurement. Tests do not append to the log themselves.
- The main runner iterates over the registered per-scene profile tests, passes each the common config, and gathers their outcomes. After all tests succeed, the main runner appends the complete set of outcomes to the JSONL log once. A failed test should continue to prevent a partial run record from being appended.

The initial measurement set for every scene is:

- BVH build time, measured separately from scene loading, with node and primitive counts as context.
- BVH traversal work using a counter-enabled pass, reporting AABB tests and primitive tests separately. These are work counts, not time measurements. Report totals and normalize by camera path samples (`width * height * SPP`); also report counts per traced path ray because each sample can trace multiple rays across bounces. Keep primitive tests distinct from actual primitive hits.
- Normal render timing with traversal counters and progress callbacks disabled. Clearly label whether this is end-to-end `Camera::Render` time or render-only time; do not include BVH build time in a render-only metric.

The counter-enabled pass is diagnostic and must not be used as the render timing result. Use the same render settings and seed for each scene's count and timing passes. Scene loading is shared setup and excluded from these measurements unless scene-load time is deliberately added as its own metric. The current Sponza benchmark disables `-pro` so progress callbacks do not perturb its timing.

The registry currently profiles Sponza and the dragon.glb Cornell box with perspective cameras. Each result name includes the loaded scene's primitive count (for example, `sponza_500000`), and the parameters also record the scene name and primitive count. Keep common settings fixed for comparisons where practical. Scene-to-scene timing still reflects differences in visible geometry and materials, so use traversal counts to help explain those timing differences rather than treating scene identity as the only changed variable.

Use fixed scenes, perspective camera rays, random seeds, and Release builds for these performance profiles. Start with small synthetic primitive sets, then add representative scenes. Do not run brute-force scans over production-sized scenes.

Record:

- Scene/fixture name, projection type, primitive count, resolution, samples, and bounce limit
- BVH-build and end-to-end camera render times
- AABB tests and primitive tests per ray, ideally separated by bounce
- Optional BVH diagnostics such as node count, leaf occupancy, depth distribution, SAH estimate, and child-bound overlap. Treat these as diagnostic metrics, not correctness pass/fail checks.
- Build type, GPU/CPU, commit hash, and whether the working tree was dirty

The generated performance log is excluded from the dirty-tree check so appending a run does not prevent subsequent runs. Source and configuration changes still cause the performance launcher to reject the run. Use repeated runs and medians for timing comparisons; traversal counts are more portable across machines than wall-clock times.

`SceneEstimator` remains useful as an end-to-end scene benchmark, while the planned suite adds focused correctness checks and repeatable BVH measurements.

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
    runs.jsonl
```

Planned launcher usage:

```bash
./Testing/run_tests.sh
./Testing/run_tests.sh -cor
./Testing/run_tests.sh -perf
./Testing/run_tests.sh -cor -perf
```

With no options, the launcher selects both correctness and performance. `-cor` selects correctness only. `-perf` selects performance only, but currently prints that performance tests are not implemented; it does not report a passing performance test. Passing both flags selects both groups.

The test launcher's flags are separate from renderer flags. `Flags::ProcessFlags` in `RenderFlags.hpp` currently handles `-dn`, `-pro`, and `-perf` for rendering; its `-perf` means GPU timing for one render, not running the performance-test suite. The launcher should parse `-cor`/`-perf` itself and must not forward those flags to `Raytracer`.

Correctness tests should be organized into host-only and CUDA-backed targets/groups, with CTest labels to select them. The initial `-cor` option runs both groups. If no CUDA runtime device is available, CUDA tests should report skipped while host tests still run. The current project requires a CUDA compiler/toolkit at CMake configure time; making the entire project configurable without CUDA is a separate refactor and is not part of the initial test-suite work.

## Current implementation and workflow

The first four implementation steps are in place:

- CMake has CTest and a pinned GoogleTest dependency (`v1.15.2`), enabled through `BUILD_TESTING`.
- The `testing` configure, build, and test presets use the separate `build-testing/` directory.
- `run_tests.sh` implements the launcher options described above.
- CUDA test helpers wrap the device AABB, triangle, sphere, BVH, and brute-force intersection functions. `DeviceAvailable()` lets CUDA tests skip when no runtime device is available.
- Host and CUDA correctness targets are registered with CTest labels `correctness;host` and `correctness;cuda`.
- The initial deterministic AABB, triangle, and BVH-vs-brute-force tests are implemented. The empty-BVH case also required making BVH construction and traversal handle empty input safely.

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

The current suite contains one host test and fifteen CUDA tests. CUDA tests skip if no CUDA runtime device is available; host tests remain runnable. Performance tests are still deferred.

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

The following inventory is planned but not yet implemented:

- Direct sphere intersection cases; transform and camera-ray coverage.
- OBJ/glTF/GLB importer fixtures, resource-index invariants, model-combination checks, and registered-scene smoke tests.
- Deterministic material/texture checks. Tiny render regressions, stochastic material tests, and golden-image tests should wait until RNG seeds and render settings are controllable.
- Animation and frame-advancement tests remain deferred until the animation system is more standardized.

## Performance (deferred)

Performance tests are not implemented in the initial suite. Keep the `-perf` launcher option as an explicit placeholder rather than treating it as a passing test. The following is the planned direction once correctness coverage is established.

Use fixed scenes, rays, random seeds, and Release builds. Include both perspective and orthographic camera benchmarks for representative scenes. Start with small synthetic primitive sets, then add representative scenes. Do not run brute-force scans over production-sized scenes.

Record:

- Scene/fixture name, projection type, primitive count, resolution, samples, and bounce limit
- Scene-load, BVH-build, GPU-setup, and render times
- AABB tests and primitive tests per ray, ideally separated by bounce
- Optional BVH diagnostics such as node count, leaf occupancy, depth distribution, SAH estimate, and child-bound overlap. Treat these as diagnostic metrics, not correctness pass/fail checks.
- Build type, GPU/CPU, commit hash, and whether the working tree was dirty

Append one JSON object per run to `Performance/runs.jsonl`. Get the revision with `git rev-parse HEAD`; also record a dirty flag because the commit hash alone does not identify uncommitted changes. Use repeated runs and medians for timing comparisons; traversal counts are more portable across machines than wall-clock times.

`SceneEstimator` remains useful as an end-to-end scene benchmark, while the planned suite adds focused correctness checks and repeatable BVH measurements.

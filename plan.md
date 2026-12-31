# Reproducible Build And Run Workflow

## Goal

Give a new user a simple project workflow:

```text
clone the repository
./install.sh
./run.sh [target] [arguments...]
```

The user should not need to know Conan commands, Docker commands, CMake options, or the order in which those tools must run. The scripts coordinate those tools and present useful errors when the host is missing a required capability.

The goal is a repeatable environment on supported GPU machines. It is not possible to guarantee CUDA and Vulkan support on every operating system or every machine: the host still needs a compatible NVIDIA driver, GPU access, and container GPU support.

## Responsibilities

### Docker image

The Docker image describes the project's Linux user-space environment. It should pin a supported Linux distribution and include the build/runtime tools that should be consistent across machines, such as:

- C++ compiler and standard build tools.
- CMake and the Conan client.
- CUDA Toolkit and CUDA development files, but not the NVIDIA kernel driver.
- Vulkan development files and other system libraries needed by the project.

The image is built from a Dockerfile or pulled from a registry. Pinning the image version (and, for maximum repeatability, its digest) prevents different machines from silently using different toolchains.

An image is a reusable template. Each invocation of `docker run` creates a container instance from that image. A container is not a full virtual machine: it runs processes using the host Linux kernel while providing an isolated user-space filesystem and process environment.

### Conan

Conan manages third-party C++ libraries, not the host NVIDIA driver. The project should declare these dependencies in a Conan recipe, likely `conanfile.py`, and commit a lockfile such as `conan.lock` to pin resolved dependency versions.

Conan's install step downloads prebuilt packages when available and builds packages from source when needed. Conan generates CMake integration files in the build directory. Those generated files are build output; the installer should not rewrite the project's dependency declarations during each run.

The project currently gets some libraries through CMake `FetchContent` and some through system packages. During a migration, each dependency should have one owner. A library should not be fetched by both Conan and `FetchContent`.

### Host machine

The host provides hardware and kernel-level capabilities that should not be installed inside the image:

- The NVIDIA driver compatible with the CUDA Toolkit in the image.
- The physical GPU and its device interfaces.
- Docker Engine and NVIDIA Container Toolkit (or equivalent provider-managed GPU-container support).
- Vulkan driver/ICD and display access when running the graphical application.

The container runtime exposes the host GPU and compatible driver components to the container. The image provides the CUDA compiler and user-space development environment; it does not replace or contain the host's kernel driver.

The installer should detect missing host capabilities early and report what is missing. Automatically replacing GPU drivers or silently reconfiguring Docker is out of scope because those operations are host-specific and can disrupt a cloud VM.

## Proposed User Workflow

### `./install.sh`

The host-side installer acts as a launcher and orchestrator:

1. Check that the host is a supported platform and that Docker and GPU access are available.
2. Build or pull the project's pinned development image if it is not already available locally.
3. Start a temporary container from that image and mount the repository into it.
4. Run Conan using the committed recipe and lockfile.
5. Configure and build the CMake targets.
6. Download and process project models.
7. Return the container command's output and exit status to the user's terminal.

The container writes build products and models into the mounted repository, so those files remain on the host after the temporary container exits. Conan's package cache should also be mounted to persistent storage so packages do not need to be downloaded or rebuilt every time.

The installer should not copy installed system packages from the container onto the host. Dependencies remain in the image and are available whenever a container is started from that image.

### `./run.sh`

The run script starts a new temporary container from the same image, mounts the same repository and caches, exposes the GPU and any required display interfaces, then runs the requested executable inside the container.

While the project has multiple executable entry points, `./run.sh` can dispatch to a named target and pass the remaining arguments through unchanged. For example:

```bash
./run.sh raytracer -perf -pro
./run.sh scene-estimator --scene Models/example.glb
```

The exact target names and argument syntax should match the project's CMake targets and application command-line interfaces. Once the main Vulkan application owns the other workflows, plain `./run.sh` can launch that application by default.

`./run.sh` should not repeat Conan dependency resolution on every invocation. The initial install builds the targets. A later implementation can choose whether `run.sh` also performs a quick incremental CMake build before launching, which is convenient after source edits but is separate from installing dependencies.

## Multiple Entry Points And Future UI

The container workflow does not require the project to have only one executable. The install step can build several CMake targets, and the run script can dispatch among them.

When the main Vulkan application gains buttons for tools such as scene cost estimation, the application can start the corresponding executable as a child process inside its existing container. It does not need to launch a nested Docker container for each button. The child process will see the same image, mounted project files, libraries, and GPU access as the main application.

Pausing or coordinating the current render while a child workflow runs is application-level process and rendering logic. It is independent of Conan and Docker and can be designed separately.

## What Persists

- The Docker image remains cached locally after a temporary container exits.
- Files written under the mounted repository, including build outputs and downloaded models, remain on the host.
- Conan packages persist when its cache is mounted to a host directory or named Docker volume.
- Changes made only in an unmounted, temporary container filesystem disappear when that container is removed.
- The host NVIDIA driver is unchanged by container creation or removal.

Build outputs are not automatically standalone applications. Running the program inside the same image ensures it uses the user-space libraries it was built against. Running the binary directly on the host would require separately packaging or installing compatible runtime libraries, and would reintroduce host dependency differences.

## Performance And Resource Considerations

On a supported Linux host, containers run native processes and do not emulate a CPU or GPU. CPU and GPU performance should be close to running the same process directly on the host. GPU memory is the host GPU's physical VRAM, not a second virtual pool.

Containers use host RAM for their processes. The image and Conan cache primarily consume disk space; Docker does not load the full image into RAM at startup. Linux bind mounts should be efficient for this project. File sharing can be slower with Docker Desktop on non-Linux hosts.

The container should not have unnecessary CPU or memory limits. The CUDA image and Conan cache can be large, so disk usage and cleanup instructions should be documented.

## GPU, CUDA, And Vulkan Constraints

- The host driver must be compatible with the CUDA user-space version in the image.
- CUDA Toolkit version, image version, Conan lockfile, and target Linux distribution should be pinned and tested together.
- The current CMake configuration uses `CMAKE_CUDA_ARCHITECTURES native`. This is convenient when building and running on the same GPU machine, but it can make an artifact specific to that machine's GPU architecture. Supporting artifacts across multiple GPU models may require building for an explicit set of architectures.
- CUDA needs the GPU exposed during configuration/build if the selected architecture mode requires detecting the local GPU.
- Vulkan development libraries in the image do not replace the host Vulkan driver/ICD. Running the graphical application also requires passing through the appropriate display socket and graphics devices.
- Docker GPU support on macOS and other non-Linux hosts is not equivalent to a Linux NVIDIA GPU VM. The supported host matrix must be stated rather than promising operation on every system.

## Implementation Stages

1. Decide and document the supported host platform and minimum NVIDIA driver requirements.
2. Add the pinned container image definition and verify it contains the required compiler, CUDA Toolkit, Vulkan development files, and system libraries.
3. Add a Conan recipe and lockfile for dependencies that are available and appropriate for Conan. Migrate dependencies away from `FetchContent` one at a time.
4. Keep host installation limited to Docker/GPU-container prerequisites and provide clear diagnostics instead of changing host drivers automatically.
5. Make `install.sh` build or pull the image, persist the Conan cache, and run dependency installation, CMake configuration/build, and model processing in the container.
6. Make `run.sh` start the same image, expose GPU/display access, dispatch to current executable targets, and forward arguments safely.
7. Test on a clean supported GPU VM, a VM with the image already cached, and a VM missing GPU-container support. Verify that missing prerequisites fail early with actionable messages.
8. Test runtime GPU access, Vulkan/display access, file persistence, Conan cache reuse, and behavior across the supported GPU architectures.

## Decisions To Confirm

- Which Linux distributions and cloud GPU VM types are officially supported?
- Should `./run.sh` require an explicit target while multiple entry points exist, or default to the ray tracer until the main UI is ready?
- Should `./run.sh` perform an incremental build before launching, or should users rerun `./install.sh` after source changes?
- Which CUDA Toolkit versions and GPU architectures should be supported and tested?

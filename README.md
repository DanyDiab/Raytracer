# What Is This?

This is a path tracing engine built in C++ with CUDA for rendering and Vulkan for presenting, it has support for the following:
- Path tracing on the **GPU** with **CUDA**
- A CPU-built, GPU-traversed **BVH** (bounding volume hierarchy) to cull ray–shape intersection tests
- *Triangles* and *Spheres*, with a per-object material (albedo, emission, metallic with roughness, and transmission with index of refraction)
- Perspective **and** Orthographic (yes!, wow! OrthoGraphic!!!) cameras with adjustable FOVs
- Custom CUDA <-> Vulkan interop layer to avoid CPU as a middle man
- Obj Reader and Gltf Readers
- Some Command Line Flags: `-dn` debug normals, `-pro` progress output, `-perf` performance metrics, and `-hm` heatmap rendering
- A Scene Cost Estimator which estimates the cost of a scene at different SPP (Samples Per Pixel)
- A correctness testing suite with host-side and CUDA-backed tests using GoogleTest and CTest
- An installer script (```./install.sh```) that downloads all needed dependencies, and downloads models using curl then converts them all to ```.glb```, then builds using cmake

This is my passion project that is currently in development (when I have time)

I have some long terms goals for this project (If you interested in learning about what those are please reach out :) (I wont bite) )

## Examples

These are some renders from my project, I plan on adding more here later when things are more fleshed out:

Note that the gifs in here were rendered as a series of frames, then converted to mp4 using `ffmpeg`, then converted to gifs using external tools.

Delorean:

![Delorean](outputs/Delorean.png)

Glass ball:

![Glass ball](outputs/GlassBall.gif)

Rat Spin: 

![Rat Spin](outputs/rat.gif)

Cornell box:

![Cornell box](outputs/CornellBox.jpg)

## How To Run

1. run ```./install.sh```
2. Configure which scene to Render in ```Main.cpp```
3. run ```cmake --build --preset release``` to compile the project
4. run ```./build/Raytracer``` 
  - You can add ```-perf``` (show timing metrics) or ```-pro``` (show progress while rendering) flags

The installer reuses a CUDA Toolkit with a working `nvcc` and the required CURAND header, found through `nvcc` or under `/usr/local/cuda*`. If no usable toolkit is found, it falls back to CUDA Toolkit 12.8 without installing a GPU driver. Set `CUDA_TOOLKIT_VERSION` to change the fallback version. To select a nonstandard existing installation or install the optional Nsight Compute profiler:

```bash
CUDA_TOOLKIT_ROOT=/opt/cuda ./install.sh
INSTALL_NSIGHT_COMPUTE=1 ./install.sh
```

## In Progress | Whats next
- Scene Tools
- Vulkan Rendering Tools using a UI
- clear coat material support
- More in-depth performance testing
- BVH visualization
- Optimzatizations
- Denoising | Upsampling
- Make -pro use the better time like the scene estimator

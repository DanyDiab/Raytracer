# What Is This?

This is a path tracing engine built in C++ with CUDA, it has support for the following:
- Path tracing on the **GPU** with **CUDA**
- A CPU-built, GPU-traversed **BVH** (bounding volume hierarchy) to cull ray–shape intersection tests
- *Spheres* and *Triangles*, with a per-object material (albedo, emission, metallic with roughness, and transmission with index of refraction)
- Perspective **and** Orthographic (yes!, wow! OrthoGraphic!!!) cameras with adjustable FOVs
- Obj Reader and Gltf Readers
- Some Command Line Flags: `-dn` debug normals, `-pro` progress output, `-perf` performance metrics
- A Scene Cost Estimator which estimates the cost of a scene at different SPP (Samples Per Pixel)
- A correctness testing suite with host-side and CUDA-backed tests using GoogleTest and CTest

This is my passion project that is currently in development (when I have time)

I have some long terms goals for this project (If you interested in learning about what those are please reach out :) (I wont bite) )

## In Progress | Whats next
- Vulkan Capabilities
- MORE Scene Tools
- Proper clear coat material support
- More in-depth performance testing
- Heat map visualization
- BVH visualization
- Optimzatizations are NEEDED with a goal of realtime
- Denoising | Upsampling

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

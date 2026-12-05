# RGLUnreal

Project plugin that exposes the RobotecGPULidar 0.21.0 C API to Unreal Engine 5.8 on Win64.

The project-level architecture and validation plan for the multi-LiDAR research
testbed is documented in `Docs/RGL_Multi_Lidar_Initial_Testbed.md`.
The phased project plan and deliverables are documented in
`Docs/PROJECT_ROADMAP.md`.

The bundled native library was built from RobotecAI/RobotecGPULidar `develop`
commit `d615cd52fcf34bbe14a300375296d55fc9455c1e` with:

- Visual Studio 2022 / MSVC 14.44
- CUDA Toolkit 12.8
- NVIDIA OptiX SDK 7.2

## C++ usage

Add `RGLUnreal` to the consuming module's dependency list:

```csharp
PrivateDependencyModuleNames.Add("RGLUnreal");
```

Include the complete native C API:

```cpp
#include "RGLAPI.h"

int32 Major = 0;
int32 Minor = 0;
int32 Patch = 0;
const rgl_status_t Status = rgl_get_version_info(&Major, &Minor, &Patch);
```

The public native headers are under `Source/ThirdParty/RGL/include`. The import
library is linked by `RGLUnreal.Build.cs`, and the DLL is staged next to the
target executable for packaged builds.

## Blueprint diagnostics

The `RGL Blueprint Library` exposes:

- `Is RGL Available`
- `Get RGL Version`
- `Get RGL Native Library Path`

These functions verify that the plugin module and native DLL are loaded.

## Scene, sensors and ROS 2

See the [release runtime and verification guide](../../README.md) for scene registration, per-sensor noise, FIRST/LAST, original ROS 2 topics and the automation runner.

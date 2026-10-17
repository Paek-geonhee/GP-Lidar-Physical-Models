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

## World geometry registration

`URGLSceneSubsystem` scans ordinary registered `UStaticMeshComponent` objects
when a game or PIE world begins play and mirrors LOD0 geometry into RGL's
default scene. It owns the scene-side resources: identical `UStaticMesh`
assets share one reference-counted `rgl_mesh_t`, while every component receives
its own `rgl_entity_t`, stable entity ID, reverse lookup, and transform updates.
Unreal centimeters/left-handed coordinates are converted centrally to RGL
meters/right-handed coordinates by `FRGLCoordinateConverter`.

Call `RebuildScene()` after a bulk level change, or
`RegisterStaticMeshComponent()` / `UnregisterStaticMeshComponent()` for
dynamically managed components. `UInstancedStaticMeshComponent` and HISM are
intentionally skipped until per-instance entity synchronization is added.

Run the headless registration test in the configured ROS 2/CUDA environment:

```bat
Scripts\Run-RGLSceneTests.cmd
```

## ROS 2 smoke test

The bundled native library is the ROS 2 Jazzy-enabled RGL 0.21.0 build. Run the
opt-in GPU raytrace publisher with:

```bat
Scripts\Run-RGLROS2SmokeTest.cmd
```

The `RGLROS2Test` module creates a square at 5 m, traces one ray against it on
the GPU, and publishes a `PointCloud2` at 10 Hz on
`/rgl/smoke_test/points` with frame `rgl_smoke_test`. It uses best-effort,
volatile QoS, domain 42, and `rmw_fastrtps_cpp`. The module does nothing unless
`-RGLRos2SmokeTest` is present.

Windows Defender Firewall must allow inbound UDP for
`UnrealEditor-Cmd.exe` on the Private profile. Run once as Administrator:

```bat
netsh advfirewall firewall add rule name="GP RGL ROS2 Smoke Test" dir=in action=allow program="C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" protocol=UDP profile=private
```

# Rapyuta ROS 2 plugin integration decision

Last verified: 2026-09-26

## Decision

Do **not** enable or vendor `rclUE` or `RapyutaSimulationPlugins` into this
Win64 project yet.  This is an intentional build-safety gate, not a completed
runtime integration.

The current project uses Unreal Engine 5.8.3 on Win64.  Upstream `rclUE`
explicitly states that Windows is unsupported, its module is allow-listed for
Linux, and its build rules only discover and stage Linux `.so` libraries.
`RapyutaSimulationPlugins` depends on `rclUE` and also carries Linux-only
third-party builds of assimp, ignition-math, ignition-utils, and sdformat.
Putting these plugins in `Plugins/` and enabling them on this machine would
therefore make the project unbuildable rather than provide ROS 2 support.

The closest upstream combinations are:

| ROS 2 | rclUE branch | Rapyuta branch | Upstream-tested platform |
| --- | --- | --- | --- |
| Jazzy | `UE5_devel_jazzy` | no documented Jazzy-specific branch | Ubuntu 24.04 / UE 5.1 (experimental) |
| Humble | `UE5.5_devel_humble` | `UE5.5` | Ubuntu 22.04 / UE 5.5 |

Neither combination supports this project's UE 5.8/Win64 target.  The official
example repository's compatibility table currently stops at UE 5.5.3.

## Source facts recorded for reproducibility

- Project engine: UE 5.8.3, changelist 58210709.
- `rclUE` Jazzy inspection commit:
  `952a60e98298172e7661e1f67d92fcd97d2967cc`.
- `RapyutaSimulationPlugins` nearest versioned inspection commit (UE 5.5):
  `c8f2c4804c580b4dc84ae4082060897f16ee7f52`.
- Both repositories use Apache License 2.0.
- Neither inspected repository has Git submodules.  Large assets in
  `RapyutaSimulationPlugins` use Git LFS, so a future checkout must run
  `git lfs pull`.
- The Jazzy `rclUE` checkout bundles Linux ROS 2 shared objects, including
  `librcl.so`, `librmw.so`, `librmw_implementation.so`,
  `librmw_fastrtps_cpp.so`, `libfastrtps.so`, and `libfastcdr.so`.

Official sources:

- <https://github.com/rapyuta-robotics/rclUE>
- <https://github.com/rapyuta-robotics/RapyutaSimulationPlugins>
- <https://github.com/rapyuta-robotics/turtlebot3-UE>
- <https://github.com/rapyuta-robotics/UE_tools>

## RGL / ROS 2 runtime ownership

The checked-in RGL integration currently stages only
`RobotecGPULidar.dll`; no `rcl`, `rmw`, Fast DDS/Fast RTPS, or Fast CDR DLL is
present beside it.  Its public header exposes the optional RGL ROS 2 extension,
but the current native package does not include a second visible ROS 2 runtime.
There is therefore no present DLL-name collision.

Do not later enable both a ROS-enabled RGL native package and rclUE with
independently bundled ROS 2 libraries in the same Unreal process.  Different
ROS distributions or builds can export the same `rcl`/`rmw`/Fast DDS library
names with incompatible ABI, resolve transitive dependencies from the wrong
directory, register competing RMW implementations, and initialize/shut down
separate ROS contexts in an unsafe order.

The project must have one ROS 2 runtime owner:

1. Prefer rclUE for Unreal-facing publishers/subscribers and keep the RGL ROS 2
   extension disabled; publish RGL point buffers through rclUE.
2. Pin every ROS library to one Jazzy build and one RMW implementation
   (`rmw_fastrtps_cpp` if following upstream rclUE).
3. Initialize and shut down ROS once, in the owning plugin.  Sensor plugins
   consume that context and must not call global ROS initialization/finalization.
4. Stage ROS libraries from one directory only and audit the packaged binary's
   dependency resolution before distribution.

## Safe path to a usable integration

The supported route is a Linux project target using an upstream-matched Unreal
version.  For the requested future Jazzy configuration, start with Ubuntu
24.04 plus `rclUE/UE5_devel_jazzy`, port and validate it against UE 5.8, then
port `RapyutaSimulationPlugins` on top.  Only after that port builds should the
repositories be pinned under:

```
Plugins/rclUE
Plugins/RapyutaSimulationPlugins
```

Required descriptor changes for that Linux port are to retain a Linux platform
allow-list on both modules and declare the explicit `rclUE` plugin dependency.
Do not add Win64 until all ROS 2 and simulation third-party libraries have been
built with the same MSVC toolset and runtime as UE 5.8 and upstream code has
been audited for Windows support.

## Validation performed

The existing `GPEditor Win64 Development` target builds successfully with UE
5.8.3 before introducing either unsupported plugin.  No existing project or
RGL files were modified.

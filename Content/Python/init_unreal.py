"""Apply the shared ROS 2 development environment to the running Unreal Editor.

The batch file remains the single source of truth.  A child cmd process prints its
fully configured environment and this startup hook copies it into the editor process
before PIE can create the RGL scene or LiDAR graph.
"""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import builtins

import unreal


if not hasattr(builtins, "_rgl_dll_directory_handles"):
    builtins._rgl_dll_directory_handles = []


def _project_root() -> Path:
    return Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))


def _capture_batch_environment(script: Path) -> dict[str, str]:
    pixi = Path.home() / ".pixi" / "bin" / "pixi.exe"
    manifest = Path("C:/pixi_ws/pixi.toml")
    if pixi.is_file() and manifest.is_file():
        command = [
            str(pixi),
            "run",
            "--manifest-path",
            str(manifest),
            "cmd",
            "/d",
            "/c",
            f"call {script} --print-env",
        ]
    else:
        command = ["cmd.exe", "/d", "/s", "/c", f'call "{script}" --print-env']

    completed = subprocess.run(
        command,
        check=False,
        capture_output=True,
        text=True,
        encoding="mbcs",
        errors="replace",
        timeout=60,
    )
    if completed.returncode != 0:
        raise RuntimeError(
            f"environment script failed with exit code {completed.returncode}: "
            f"{completed.stderr.strip()}"
        )

    environment = {}
    for line in completed.stdout.splitlines():
        if "=" not in line:
            continue
        name, value = line.split("=", 1)
        if name and not name.startswith("["):
            environment[name] = value
    return environment


def _register_dll_directories(path_value: str) -> int:
    if not hasattr(os, "add_dll_directory"):
        return 0
    added = 0
    for raw_path in path_value.split(os.pathsep):
        directory = raw_path.strip().strip('"')
        if directory and os.path.isdir(directory):
            try:
                builtins._rgl_dll_directory_handles.append(os.add_dll_directory(directory))
                added += 1
            except OSError:
                pass
    return added


def apply_rgl_ros2_environment() -> None:
    script = _project_root() / "Scripts" / "Enter-ROS2Environment-Inner.cmd"
    if not script.is_file():
        unreal.log_error(f"LogRGLRuntimeBootstrap: script not found: {script}")
        return

    try:
        environment = _capture_batch_environment(script)
        os.environ.update(environment)
        dll_directory_count = _register_dll_directories(environment.get("PATH", ""))
        unreal.log(
            "LogRGLRuntimeBootstrap: environment applied from "
            f"{script}; ROS_DOMAIN_ID={os.environ.get('ROS_DOMAIN_ID', '<unset>')} "
            f"RMW_IMPLEMENTATION={os.environ.get('RMW_IMPLEMENTATION', '<unset>')} "
            f"dll_directories={dll_directory_count}"
        )
    except Exception as error:
        unreal.log_error(f"LogRGLRuntimeBootstrap: {error}")


apply_rgl_ros2_environment()

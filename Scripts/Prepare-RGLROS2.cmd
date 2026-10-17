@echo off
setlocal

set "PIXI_EXE=%USERPROFILE%\.pixi\bin\pixi.exe"
set "PIXI_MANIFEST=C:\pixi_ws\pixi.toml"
set "ROS_ROOT=C:\pixi_ws\ros2-windows"
set "RGL_ROOT=C:\Users\user\Dev\RobotecGPULidar"
set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8"
set "OptiX_INSTALL_DIR=C:\ProgramData\NVIDIA Corporation\OptiX SDK 7.2.0"
set "CUDACXX=%CUDA_PATH%\bin\nvcc.exe"
set "VSDEVCMD=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"

if not exist "%PIXI_EXE%" (
  echo [ERROR] Pixi not found: %PIXI_EXE%
  exit /b 1
)
if not exist "%PIXI_MANIFEST%" (
  echo [ERROR] Pixi manifest not found: %PIXI_MANIFEST%
  exit /b 1
)
if not exist "%ROS_ROOT%\local_setup.bat" (
  echo [ERROR] ROS 2 setup not found: %ROS_ROOT%\local_setup.bat
  exit /b 1
)
if not exist "%RGL_ROOT%\setup.py" (
  echo [ERROR] RGL setup.py not found: %RGL_ROOT%\setup.py
  exit /b 1
)
if not exist "%VSDEVCMD%" (
  echo [ERROR] Visual Studio developer environment not found: %VSDEVCMD%
  exit /b 1
)

call "%VSDEVCMD%" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b %errorlevel%
set "PATH=%CUDA_PATH%\bin;%PATH%"

"%PIXI_EXE%" run --manifest-path "%PIXI_MANIFEST%" cmd /d /c "call "%ROS_ROOT%\local_setup.bat" && cd /d "%RGL_ROOT%" && python setup.py --install-ros2-deps"
exit /b %errorlevel%

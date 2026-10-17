@echo off

set "ROS_WORKSPACE=C:\pixi_ws"
set "ROS_ROOT=%ROS_WORKSPACE%\ros2-windows"
set "RGL_ROOT=C:\Users\user\Dev\RobotecGPULidar"
set "PIXI_ENV=%ROS_WORKSPACE%\.pixi\envs\default"
set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8"
set "ROS_DOMAIN_ID=42"
set "RMW_IMPLEMENTATION=rmw_fastrtps_cpp"

if not exist "%ROS_ROOT%\local_setup.bat" (
  echo [ERROR] ROS 2 setup not found: %ROS_ROOT%\local_setup.bat
  exit /b 1
)
if not exist "%CUDA_PATH%\bin\nvcc.exe" (
  echo [ERROR] CUDA compiler not found: %CUDA_PATH%\bin\nvcc.exe
  exit /b 1
)

call "%ROS_ROOT%\local_setup.bat"
if errorlevel 1 exit /b %errorlevel%

set "RADAR_MSGS_RUNTIME=%RGL_ROOT%\external\radar_msgs\build\radar_msgs\Release"
if not exist "%RADAR_MSGS_RUNTIME%\radar_msgs__rosidl_typesupport_cpp.dll" (
  echo [ERROR] radar_msgs ROS 2 runtime not found: %RADAR_MSGS_RUNTIME%
  exit /b 1
)

set "PATH=%RADAR_MSGS_RUNTIME%;%PIXI_ENV%;%PIXI_ENV%\Scripts;%PIXI_ENV%\Library\bin;%CUDA_PATH%\bin;%PATH%"
cd /d "%~dp0.."

ros2 --help >nul 2>nul
if errorlevel 1 (
  echo [ERROR] ros2.exe was found but its Jazzy runtime dependencies could not be loaded.
  exit /b 1
)

echo ROS 2 Jazzy environment ready
echo ROS_DOMAIN_ID=%ROS_DOMAIN_ID%
echo RMW_IMPLEMENTATION=%RMW_IMPLEMENTATION%
where ros2

if /I "%~1"=="--print-env" (
  set
  exit /b 0
)

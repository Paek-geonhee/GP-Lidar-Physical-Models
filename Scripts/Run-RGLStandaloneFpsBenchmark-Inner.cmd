@echo off
setlocal

set "ROS_ROOT=C:\pixi_ws\ros2-windows"
set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8"
set "RGL_ROOT=C:\Users\user\Dev\RobotecGPULidar"
set "PROJECT_ROOT=%~dp0.."
set "GAME_EXE=C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"

if not exist "%ROS_ROOT%\local_setup.bat" exit /b 1
if not exist "%GAME_EXE%" exit /b 1

call "%ROS_ROOT%\local_setup.bat"
if errorlevel 1 exit /b %errorlevel%

set "ROS_DOMAIN_ID=42"
set "RMW_IMPLEMENTATION=rmw_fastrtps_cpp"
set "PATH=%RGL_ROOT%\external\radar_msgs\build\radar_msgs\Release;%CUDA_PATH%\bin;%PATH%"

"%GAME_EXE%" "%PROJECT_ROOT%\GP.uproject" /Game/SimBlank/Levels/SimBlank -game -RGLStandaloneFpsBenchmark -windowed -ResX=1280 -ResY=720 -NoVSync "-ExecCmds=t.MaxFPS 0;r.VSync 0" -log
exit /b %errorlevel%

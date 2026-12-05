@echo off
setlocal

set "ROS_ROOT=C:\pixi_ws\ros2-windows"
set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8"
set "UE_EDITOR=C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "RGL_ROOT=C:\Users\user\Dev\RobotecGPULidar"
set "PROJECT_ROOT=%~dp0.."

if not exist "%ROS_ROOT%\local_setup.bat" exit /b 1
if not exist "%CUDA_PATH%\bin\nvcc.exe" exit /b 1
if not exist "%UE_EDITOR%" exit /b 1

call "%ROS_ROOT%\local_setup.bat"
if errorlevel 1 exit /b %errorlevel%

set "ROS_DOMAIN_ID=42"
set "RMW_IMPLEMENTATION=rmw_fastrtps_cpp"
set "PATH=%RGL_ROOT%\external\radar_msgs\build\radar_msgs\Release;%CUDA_PATH%\bin;%PATH%"

"%UE_EDITOR%" "%PROJECT_ROOT%\GP.uproject" -unattended -nop4 -nosplash -NullRHI "-ExecCmds=Automation RunTests RGL." "-TestExit=Automation Test Queue Empty" "-ReportExportPath=%PROJECT_ROOT%/Saved/Automation/release-%RANDOM%-%RANDOM%" -RGLBeamSubmitAudit -log
exit /b %errorlevel%

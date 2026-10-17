@echo off
setlocal

set "ROS_ROOT=C:\pixi_ws\ros2-windows"
set "PROJECT_ROOT=%~dp0.."

call "%ROS_ROOT%\local_setup.bat"
if errorlevel 1 exit /b %errorlevel%

set "ROS_DOMAIN_ID=42"
set "RMW_IMPLEMENTATION=rmw_fastrtps_cpp"

start "RGL LiDAR RViz2" rviz2 -d "%PROJECT_ROOT%\Config\RGLLidar.rviz"
exit /b 0


@echo off
setlocal

call "%~dp0Enter-ROS2Environment-Inner.cmd"
if errorlevel 1 exit /b %errorlevel%

echo === Topic info ===
ros2 topic info /rgl/lidar/points -v
if errorlevel 1 exit /b %errorlevel%

echo === One PointCloud2 message ===
ros2 topic echo --once /rgl/lidar/points sensor_msgs/msg/PointCloud2
exit /b %errorlevel%


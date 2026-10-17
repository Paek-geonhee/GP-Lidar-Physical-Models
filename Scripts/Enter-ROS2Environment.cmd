@echo off
setlocal

set "PIXI_EXE=%USERPROFILE%\.pixi\bin\pixi.exe"

if not exist "%PIXI_EXE%" (
  for %%P in (pixi.exe) do set "PIXI_EXE=%%~$PATH:P"
)
if not exist "%PIXI_EXE%" (
  echo [ERROR] pixi was not found.
  exit /b 1
)

"%PIXI_EXE%" run --manifest-path C:\pixi_ws\pixi.toml cmd /d /k ""%~dp0Enter-ROS2Environment-Inner.cmd""

@echo off
setlocal

set "PIXI_EXE=%USERPROFILE%\.pixi\bin\pixi.exe"
if not exist "%PIXI_EXE%" exit /b 1

"%PIXI_EXE%" run --manifest-path C:\pixi_ws\pixi.toml cmd /d /c ""%~dp0Run-RGLStandaloneFpsBenchmark-Inner.cmd""
exit /b %errorlevel%

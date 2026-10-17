@echo off
setlocal

set "INSIGHTS_EXE=C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealInsights.exe"

if not exist "%INSIGHTS_EXE%" (
  echo [ERROR] Unreal Insights was not found at:
  echo         %INSIGHTS_EXE%
  echo Install or repair Unreal Engine 5.8 from Epic Games Launcher.
  exit /b 1
)

start "Unreal Insights" "%INSIGHTS_EXE%" %*
exit /b 0

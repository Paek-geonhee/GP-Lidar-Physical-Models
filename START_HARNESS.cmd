@echo off
setlocal
pushd "%~dp0"
python -B "%~dp0Scripts\Sync-GPHarnessLive.py" --event manual --render-viewer
if errorlevel 1 echo Live refresh failed. Opening the last available viewer.
start "" "%~dp0HarnessViewer.html"
popd
endlocal

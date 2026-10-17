[CmdletBinding()]
param(
    [string]$RosRoot = "C:\pixi_ws\ros2-windows",
    [string]$RglRoot = "C:\Users\user\Dev\RobotecGPULidar",
    [string]$CudaRoot = "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8",
    [string]$OptixRoot = "C:\ProgramData\NVIDIA Corporation\OptiX SDK 7.2.0"
)

$ErrorActionPreference = "Stop"
$failures = [System.Collections.Generic.List[string]]::new()
$warnings = [System.Collections.Generic.List[string]]::new()

function Write-Check([string]$Name, [bool]$Ok, [string]$Detail) {
    $status = if ($Ok) { "OK" } else { "MISSING" }
    $color = if ($Ok) { "Green" } else { "Red" }
    Write-Host ("[{0}] {1}: {2}" -f $status, $Name, $Detail) -ForegroundColor $color
}

function Test-Command([string]$Name, [bool]$Required = $true) {
    $command = Get-Command $Name -ErrorAction SilentlyContinue
    $ok = $null -ne $command
    Write-Check $Name $ok $(if ($ok) { $command.Source } else { "not on PATH" })
    if (-not $ok -and $Required) { $failures.Add("Command not found: $Name") }
    return $command
}

Write-Host "ROS 2 / RGL prerequisite check" -ForegroundColor Cyan
Write-Host "ROS root : $RosRoot"
Write-Host "RGL root : $RglRoot"
Write-Host "CUDA root: $CudaRoot"
Write-Host "OptiX root: $OptixRoot"
Write-Host ""

$null = Test-Command "git"
$null = Test-Command "cmake"
$pixi = Get-Command "pixi" -ErrorAction SilentlyContinue
if ($null -eq $pixi) {
    $userPixi = Join-Path $env:USERPROFILE ".pixi\bin\pixi.exe"
    if (Test-Path $userPixi) { $pixi = Get-Item $userPixi }
}
$pixiOk = $null -ne $pixi
Write-Check "pixi" $pixiOk $(if ($pixiOk) { $pixi.FullName } else { "not installed" })
if (-not $pixiOk) { $failures.Add("Pixi was not found") }

$cudaOk = Test-Path (Join-Path $CudaRoot "bin\nvcc.exe")
Write-Check "CUDA 12.8 nvcc" $cudaOk (Join-Path $CudaRoot "bin\nvcc.exe")
if (-not $cudaOk) { $failures.Add("CUDA 12.8 compiler not found") }

$optixOk = Test-Path (Join-Path $OptixRoot "include\optix.h")
Write-Check "OptiX 7.2" $optixOk (Join-Path $OptixRoot "include\optix.h")
if (-not $optixOk) { $failures.Add("OptiX 7.2 SDK not found") }

$rosSetup = Join-Path $RosRoot "local_setup.bat"
$rosOk = Test-Path $rosSetup
Write-Check "ROS 2 Jazzy setup" $rosOk $rosSetup
if (-not $rosOk) { $failures.Add("ROS 2 Jazzy binary installation not found") }

if ($pixiOk) {
    $pixiWorkspace = Split-Path $RosRoot -Parent
    $pixiManifestOk = Test-Path (Join-Path $pixiWorkspace "pixi.toml")
    Write-Check "ROS 2 Pixi manifest" $pixiManifestOk (Join-Path $pixiWorkspace "pixi.toml")
    if (-not $pixiManifestOk) { $failures.Add("ROS 2 Pixi manifest not found") }
}

$rglOk = Test-Path (Join-Path $RglRoot "setup.py")
Write-Check "RGL source" $rglOk $RglRoot
if (-not $rglOk) { $failures.Add("RGL source checkout not found") }

$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $vs2019 = & $vswhere -version "[16.0,17.0)" -products * -property installationPath
    $vs2022 = & $vswhere -version "[17.0,18.0)" -products * -property installationPath
    Write-Check "Visual Studio 2019" (-not [string]::IsNullOrWhiteSpace($vs2019)) $(if ($vs2019) { $vs2019 } else { "not installed" })
    Write-Check "Visual Studio 2022" (-not [string]::IsNullOrWhiteSpace($vs2022)) $(if ($vs2022) { $vs2022 } else { "not installed" })
    if ([string]::IsNullOrWhiteSpace($vs2019)) {
        $warnings.Add("RGL's Windows ROS 2 instructions specify the VS 2019 x64 Native Tools prompt")
    }
} else {
    $warnings.Add("vswhere.exe was not found; Visual Studio versions could not be checked")
}

if ($env:CUDA_PATH -and ($env:CUDA_PATH -ne $CudaRoot)) {
    $warnings.Add("CUDA_PATH currently points to '$env:CUDA_PATH'; the project baseline is '$CudaRoot'")
}

Write-Host ""
if ($warnings.Count -gt 0) {
    Write-Host "Warnings:" -ForegroundColor Yellow
    $warnings | ForEach-Object { Write-Host " - $_" -ForegroundColor Yellow }
}

if ($failures.Count -gt 0) {
    Write-Host ""
    Write-Host "Not ready:" -ForegroundColor Red
    $failures | ForEach-Object { Write-Host " - $_" -ForegroundColor Red }
    exit 1
}

Write-Host ""
Write-Host "All required prerequisites were found." -ForegroundColor Green
exit 0

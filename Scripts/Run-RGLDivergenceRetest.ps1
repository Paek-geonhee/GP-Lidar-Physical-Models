param(
 [Parameter(Mandatory=$true)][string]$RunId,
 [ValidateSet(1,2)][int]$Variant=1,
 [ValidateSet('keep','recreate')][string]$WorldMode='keep',
 [switch]$NativeNoise,[switch]$Gate,[switch]$CoarseOnly,[switch]$ProfileRun,
 [ValidateSet('strict-v1','relaxed-v2')][string]$IdlePolicy='relaxed-v2',
 [ValidateSet('legacy','frustum','cone')][string]$MeshPath='legacy',
 [ValidateRange(-1,4096)][int]$MeshBudget=-1,
 [ValidateRange(0,255)][int]$MeshOptimization=0,
 [switch]$StaticGate,
 [switch]$MeshCpuProfile,
 [ValidatePattern('^[A-Za-z0-9_-]*$')][string]$MeshGateRunId='',
 [switch]$AllowBusyDiagnostic,
 [ValidateSet('baseline','leaf-planes','depth-slab','inside-edges','leaf-depth','leaf-edges','depth-edges','all')][string]$ConeMode='baseline',
 [ValidateRange(-1,2)][int]$RepeatIndex=-1
)
$ErrorActionPreference='Stop'
if($StaticGate -and (!$Gate -or $NativeNoise)){throw 'StaticGate requires a Noise OFF functional gate'}
if($RunId -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid run ID'}
$meshExperiment=$MeshPath -ne 'legacy' -or $MeshBudget -ge 0
if($meshExperiment -and $Variant -ne 2){throw 'Mesh path/budget apply only to variant 2'}
if($MeshPath -ne 'cone' -and $ConeMode -ne 'baseline'){throw 'ConeMode requires -Variant 2 -MeshPath cone'}
$coneMasks=@{baseline=0;'leaf-planes'=1;'depth-slab'=2;'leaf-depth'=3;'inside-edges'=4;'leaf-edges'=5;'depth-edges'=6;all=7}
$coneMask=$coneMasks[$ConeMode]
if($MeshCpuProfile -and (!$meshExperiment -or $Gate)){throw 'MeshCpuProfile requires an explicit mesh experiment without -Gate'}
if($RepeatIndex -ge 0 -and (!$ProfileRun -or !$MeshCpuProfile -or $Gate -or $WorldMode -ne 'recreate')){
 throw 'RepeatIndex requires -ProfileRun -MeshCpuProfile -WorldMode recreate'
}
if($AllowBusyDiagnostic -and (!$meshExperiment -or (!$Gate -and !$ProfileRun))){throw 'Busy diagnostics require an explicit mesh experiment and -Gate or -ProfileRun'}
$project=Split-Path $PSScriptRoot -Parent
$root=Join-Path $project 'Artifacts/DivergenceRuntime'
New-Item -ItemType Directory -Path $root -Force | Out-Null
$lock=[IO.File]::Open((Join-Path $root 'execution.lock'),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
$processes=@()
try {
 $noiseCondition=if($NativeNoise){'native-noise'}else{'zero-noise'}
 if(!$Gate -and $MeshGateRunId){
  $gateRaw=Join-Path $root $MeshGateRunId
  $gateManifest=Get-Content -Raw (Join-Path $gateRaw 'manifest.json') | ConvertFrom-Json
  $gateResult=Get-Content -Raw (Join-Path $gateRaw 'runner-result.json') | ConvertFrom-Json
  $gateAccounting=Get-Content -Raw (Join-Path $gateRaw 'analysis.json') | ConvertFrom-Json
  if(!$gateResult.passed -or !$gateAccounting.rawAccountingPassed -or !$gateManifest.gate -or $gateManifest.variant -ne $Variant -or
     $gateManifest.meshPath -ne $MeshPath -or $gateManifest.meshBudget -ne $MeshBudget -or ([int]$gateManifest.meshOptimization) -ne $MeshOptimization -or $gateManifest.nativeNoise -ne [bool]$NativeNoise -or
     $gateManifest.moduleSha256 -ne (Get-FileHash (Join-Path $project 'Plugins/RGLUnreal/Binaries/Win64/UnrealEditor-RGLUnreal.dll')).Hash){
   throw 'Mesh gate must pass for the same path, budget, Noise and Editor binary'
  }
  if($MeshPath -eq 'cone' -and ($gateManifest.coneMode -ne $ConeMode -or
     $gateManifest.coneOptimization -ne $coneMask -or !$gateResult.coneModeVerified)){
   throw 'A new 4-sensor gate must verify the same ConeMode'
  }
 }elseif(!$Gate -and ($meshExperiment -or !(Test-Path (Join-Path $root "retest-12-20261101-01/variant-$Variant-four-$noiseCondition-gate.json")))){
  throw 'New matching 4-sensor automatic gate required; use -MeshGateRunId for mesh comparisons'
 }
 $busy=Get-Process UnrealEditor-Cmd,rviz2 -ErrorAction SilentlyContinue
 if($busy){throw 'Conflicting Unreal/RViz process exists; do not stop user processes'}
 $raw=Join-Path $root $RunId
 if(Test-Path $raw){throw 'Run exists; raw overwrite forbidden'}
 New-Item -ItemType Directory -Path $raw | Out-Null
 & python (Join-Path $PSScriptRoot 'Measure-RGLDivergenceResources.py') --raw $raw --idle --idle-policy $IdlePolicy
 $idleExitCode=$LASTEXITCODE
 $idleGatePassed=$idleExitCode -eq 0
 if(!$idleGatePassed -and !$AllowBusyDiagnostic){throw "Fresh idle gate failed under policy $IdlePolicy; see idle-result.json"}
 $idleResult=Get-Content -Raw (Join-Path $raw 'idle-result.json') | ConvertFrom-Json
 if(!$idleGatePassed -and ($idleExitCode -ne 1 -or $idleResult.policy -ne $IdlePolicy -or $idleResult.passed -ne $false -or !$idleResult.validSamples)){throw 'Idle monitor failed without valid policy evidence'}
 $snapshot=Join-Path $raw 'source-snapshot';New-Item -ItemType Directory -Path $snapshot | Out-Null
 $hashes=[ordered]@{}
 $files=@(Get-ChildItem (Join-Path $project 'Plugins/RGLUnreal/Source/RGLUnreal') -File -Recurse | Where-Object {$_.Extension -in @('.h','.cpp','.inl','.cs')})
 $files+=Get-Item $PSCommandPath,(Join-Path $PSScriptRoot 'Check-RGLDivergenceRetest.py'),(Join-Path $PSScriptRoot 'Measure-RGLDivergenceResources.py'),(Join-Path $PSScriptRoot 'Analyze-RGLDivergenceRetest.py'),(Join-Path $project 'Config/DefaultRGLUnified.ini')
 foreach($file in $files){$relative=$file.FullName.Substring($project.Length+1);$dest=Join-Path $snapshot $relative;New-Item -ItemType Directory -Path (Split-Path $dest -Parent) -Force | Out-Null;Copy-Item -LiteralPath $file.FullName -Destination $dest;$hashes[$relative]=(Get-FileHash -LiteralPath $file.FullName).Hash}
 $manifest=[ordered]@{runId=$RunId;variant=$Variant;worldMode=$WorldMode;cpuNoise=$false;nativeNoise=[bool]$NativeNoise;gate=[bool]$Gate;profile=[bool]$ProfileRun;coarseOnly=[bool]$CoarseOnly;sensors=$(if($Gate){4}else{10});warmupSeconds=$(if($Gate){1}else{10});measureSeconds=$(if($Gate){3}else{30});repeats=$(if($Gate -or $ProfileRun){1}else{3});requestHz=10;head=(& git -C $project rev-parse HEAD);workingTreeIsSource=$true;sourceSha256=$hashes;moduleSha256=(Get-FileHash (Join-Path $project 'Plugins/RGLUnreal/Binaries/Win64/UnrealEditor-RGLUnreal.dll')).Hash;nativeDllSha256=(Get-FileHash (Join-Path $project 'Plugins/RGLUnreal/Source/ThirdParty/RGL/bin/Win64/RobotecGPULidar.dll')).Hash;mapSha256=(Get-FileHash (Join-Path $project 'Content/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon.umap')).Hash;GPU=(& nvidia-smi --query-gpu=name,driver_version --format=csv,noheader);startedAt=(Get-Date).ToString('o');scope='whole capture latency, U-Z/U-N/U-C; same configured Native Noise flag across routes; not full module completion';geometry='common full angle 0.15deg noise-off; 0.5deg Native Noise on';unknownMetrics=@('actual CUDA launch count','per-capture RGL peak VRAM');RHI='NullRHI'}
 $manifest['idlePolicy']=[ordered]@{id=$idleResult.policy;aggregation=$idleResult.aggregation;samples=$idleResult.sampleCount;cpuLimitPercent=$idleResult.cpuLimitPercent;gpuLimitPercent=$idleResult.gpuLimitPercent;meanCPU=$idleResult.meanCPU;meanGPU=$idleResult.meanGPU;maxCPU=$idleResult.maxCPU;maxGPU=$idleResult.maxGPU}
 $manifest['comparisonCohort']='DVG-RETEST-12/'+$idleResult.policy
 $manifest['idleGatePassed']=$idleGatePassed
 if(!$idleGatePassed){$manifest['comparisonCohort']+='/busy-diagnostic'}
 $manifest['meshPath']=$MeshPath
 $manifest['meshBudget']=$MeshBudget
 $manifest['meshOptimization']=$MeshOptimization
 if($MeshPath -eq 'cone'){
  $manifest['coneMode']=$ConeMode
  $manifest['coneOptimization']=$coneMask
 }
 $manifest['staticGate']=[bool]$StaticGate
 $manifest['meshCpuProfile']=[bool]$MeshCpuProfile
 $manifest['meshGateRunId']=$MeshGateRunId
 $manifest['repeatIndex']=$RepeatIndex
 $manifest | ConvertTo-Json -Depth 12 | Set-Content (Join-Path $raw 'manifest.json') -Encoding utf8
 $pixi=Join-Path $env:USERPROFILE '.pixi/bin/pixi.exe'
 function Start-RetestRos([string]$Name,[string]$Command){
  $batch=Join-Path $raw ($Name+'.cmd')
  "@echo off`r`ncall `"$PSScriptRoot\Enter-ROS2Environment-Inner.cmd`"`r`nif errorlevel 1 exit /b %errorlevel%`r`n$Command`r`nexit /b %errorlevel%" | Set-Content $batch -Encoding ascii
  Start-Process $pixi -ArgumentList ('run --manifest-path C:\pixi_ws\pixi.toml cmd /d /c ""'+$batch+'""') -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $raw ($Name+'.log')) -RedirectStandardError (Join-Path $raw ($Name+'.stderr.log'))
 }
 $checker=Start-RetestRos 'checker' ('python "'+$PSScriptRoot+'\Check-RGLDivergenceRetest.py" --raw "'+$raw+'"');$processes+=$checker
 for($i=0;$i -lt 60 -and !(Test-Path (Join-Path $raw 'subscriber-ready.json'));$i++){if($checker.HasExited){throw 'Checker exited'};Start-Sleep -Seconds 1}
 if(!(Test-Path (Join-Path $raw 'subscriber-ready.json'))){throw 'Checker ready timeout'}
 $monitor=Start-Process python -ArgumentList ('"'+$PSScriptRoot+'\Measure-RGLDivergenceResources.py" --raw "'+$raw+'"') -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $raw 'monitor.log') -RedirectStandardError (Join-Path $raw 'monitor.stderr.log');$processes+=$monitor
 $flags=' -RGLDvgVariant='+$Variant+' -RGLDvgWorld='+$WorldMode+' -RGLDvgSensors='+$manifest.sensors
 $pathNumber=@{legacy=0;frustum=1;cone=2}[$MeshPath]
 $flags+=' -RGLDvgMeshPath='+$pathNumber+' -RGLDvgMeshBudget='+$MeshBudget+' -RGLDvgOptimization='+$MeshOptimization
 if($MeshPath -eq 'cone'){$flags+=' -RGLDvgConeOptimization='+$coneMask}
 if($NativeNoise){$flags+=' -RGLDvgNativeNoise'};if($Gate){$flags+=' -RGLDvgGate'};if($CoarseOnly){$flags+=' -RGLDvgCoarseOnly'}
 if($ProfileRun){$flags+=' -RGLDvgProfile'}
 if($MeshCpuProfile){$flags+=' -RGLDvgMeshCpuProfile'}
 if($RepeatIndex -ge 0){$flags+=' -RGLDvgRepeatIndex='+$RepeatIndex}
 if($StaticGate){$flags+=' -RGLDvgStaticGate'}
 $command='"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "'+$project+'\GP.uproject" -NullRHI -unattended -nop4 -nosplash -NoSound -NoLiveCoding "-ExecCmds=Automation RunTests GP.Experiments.DivergenceRetest" "-TestExit=Automation Test Queue Empty" "-ReportExportPath='+$raw+'\automation" "-RGLDvgRetestRaw='+$raw+'" "-abslog='+$raw+'\unreal.log" -stdout -FullStdOutLogOutput'+$flags
 $editor=Start-RetestRos 'editor' $command;$processes+=$editor
 $editor.WaitForExit();$editor.Refresh()
 'complete' | Set-Content (Join-Path $raw 'finished.ready') -Encoding ascii
 $checker.WaitForExit(30000) | Out-Null;$monitor.WaitForExit(5000) | Out-Null
 $report=Get-Content -Raw (Join-Path $raw 'automation/index.json') | ConvertFrom-Json
 $receipt=if(Test-Path (Join-Path $raw 'receipt.json')){Get-Content -Raw (Join-Path $raw 'receipt.json') | ConvertFrom-Json}else{[pscustomobject]@{passed=$false;reason='checker receipt missing; inspect checker.stderr.log'}}
 $coneModeVerified=$false
 if($MeshPath -eq 'cone'){
  $coneAck=Join-Path $raw 'cone-mode.txt'
  $coneModeVerified=(Test-Path -LiteralPath $coneAck) -and ((Get-Content -Raw -LiteralPath $coneAck).Trim() -eq [string]$coneMask)
 }
 $passed=$editor.ExitCode -eq 0 -and $report.failed -eq 0 -and ($report.succeeded+$report.succeededWithWarnings) -gt 0 -and $report.notRun -eq 0 -and $report.inProcess -eq 0 -and $receipt.passed -and ($MeshPath -ne 'cone' -or $coneModeVerified)
 [ordered]@{passed=$passed;editorExit=$editor.ExitCode;automation=$report.succeeded;warnings=$report.succeededWithWarnings;receipt=$receipt.passed;coneModeVerified=$coneModeVerified;finishedAt=(Get-Date).ToString('o')} | ConvertTo-Json | Set-Content (Join-Path $raw 'runner-result.json') -Encoding utf8
 if($MeshPath -eq 'cone' -and !$coneModeVerified){throw "Editor did not acknowledge ConeMode $ConeMode. Build the updated Editor target and inspect $raw"}
 if(!$passed){throw "Retest functional/receipt failed: $raw"}
 & python (Join-Path $PSScriptRoot 'Analyze-RGLDivergenceRetest.py') --raw $raw
 if($LASTEXITCODE -ne 0){throw 'Retest analysis failed; raw preserved'}
 Write-Output $raw
} finally {
 foreach($p in $processes){$p.Refresh();if(!$p.HasExited){& taskkill /PID $p.Id /T /F | Out-Null}}
 $lock.Dispose()
}

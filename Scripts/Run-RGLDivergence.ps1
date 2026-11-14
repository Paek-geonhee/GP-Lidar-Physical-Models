param(
 [Parameter(Mandatory=$true)][string]$RunId,
 [ValidateSet('native-contract','variant-contract','common-contract','regression','moving')][string]$Mode='moving',
 [ValidateRange(1,3)][int]$Variant=1,
 [ValidateSet(4,10)][int]$SensorCount=4,
 [ValidateRange(3,10000)][int]$Frames=41,
 [switch]$NativeNoise,
 [switch]$LiveGate,
 [switch]$IncludeContracts,
 [switch]$ResultGuided,
 [double]$Uniform=-1,
 [switch]$Retest
)
$ErrorActionPreference='Stop'
if($RunId -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid run ID'}
if($ResultGuided -and $Variant -ne 3){throw 'ResultGuided belongs to variant 3'}
$method=if($Variant -eq 1){0}elseif($Variant -eq 2){1}elseif($ResultGuided){3}else{2}
$project=Split-Path $PSScriptRoot -Parent
$root=Join-Path $project 'Artifacts/DivergenceRuntime'
New-Item -ItemType Directory -Path $root -Force | Out-Null
$exclusive=[IO.File]::Open((Join-Path $root 'execution.lock'),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
$processes=@()
try {
 $sequence=if($Retest){Join-Path $root 'retest-12-20261101-01/dispatch.json'}else{Join-Path $root 'sequence.json'}
 if($Retest -and ($Variant -eq 3 -or $LiveGate)){throw 'Retest permits variants 1/2 only and no UI'}
 if(!(Test-Path $sequence)){[ordered]@{currentVariant=1;phase='testing';completed=@()} | ConvertTo-Json | Set-Content $sequence -Encoding utf8}
 $gate=Get-Content -Raw $sequence | ConvertFrom-Json
 if($gate.currentVariant -ne $Variant){throw "Serial test gate allows variant $($gate.currentVariant), requested $Variant"}
 if($Retest -and $SensorCount -eq 10 -and $Mode -eq 'moving'){
  if(!(Test-Path (Join-Path $root "retest-12-20261101-01/variant-$Variant-four-functional-gate.json"))){throw 'New 4-sensor functional gate required for retest'}
 }
 if(!$Retest -and $SensorCount -eq 10 -and $Mode -eq 'moving'){
  $four=Join-Path $root "variant-$Variant-method-$method-four-sensor-gate.json"
  if(!(Test-Path $four)){throw '4-sensor functional/receipt/live visual gate is required before 10 sensors'}
  $fourResult=Get-Content -Raw $four | ConvertFrom-Json
  if(!$fourResult.functional -or !$fourResult.receipt -or !$fourResult.liveVisual -or !$fourResult.resourcesReleased){throw '4-sensor gate incomplete'}
  if([bool]$fourResult.nativeNoise -ne [bool]$NativeNoise){throw 'Native Noise condition must match the 4-sensor gate'}
 }
 $raw=Join-Path $root $RunId
 if(Test-Path $raw){throw 'Run exists; never overwrite raw evidence'}
 New-Item -ItemType Directory -Path $raw | Out-Null
 $snapshot=Join-Path $raw 'source-snapshot';New-Item -ItemType Directory -Path $snapshot | Out-Null
 $sourceHashes=[ordered]@{}
 $sources=@(Get-ChildItem (Join-Path $project 'Plugins/RGLUnreal/Source/RGLUnreal') -Recurse -File | Where-Object {$_.Extension -in @('.h','.cpp','.inl','.cs')})
 $sources+=Get-Item $PSCommandPath,(Join-Path $PSScriptRoot 'Check-RGLDivergenceLive.py'),(Join-Path $PSScriptRoot 'Analyze-RGLDivergence.py'),(Join-Path $project 'Config/DefaultRGLUnified.ini')
 $sources+=Get-Item (Join-Path $PSScriptRoot 'Audit-RGLDivergencePostOrigin.py')
 foreach($source in $sources){$relative=$source.FullName.Substring($project.Length+1);$target=Join-Path $snapshot $relative;New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force | Out-Null;Copy-Item -LiteralPath $source.FullName -Destination $target;$sourceHashes[$relative]=(Get-FileHash -LiteralPath $source.FullName).Hash}
 $filter=if($Mode -in @('native-contract','variant-contract')){if($Variant -eq 1){'RGL.Divergence.NativeReference.'}elseif($Variant -eq 2){'RGL.Divergence.MeshGuided.'}else{'RGL.Divergence.SpacingAdaptive.'}}elseif($Mode -eq 'common-contract'){'RGL.Divergence.Main.'}elseif($Mode -eq 'regression'){'RGL.Divergence.Main.+RGL.Scene.+RGL.Sensor.'}elseif($Variant -eq 1){'RGL.Divergence.Integration.NativeReference'}elseif($Variant -eq 2){'RGL.Divergence.Integration.MeshGuided'}elseif($ResultGuided){'RGL.Divergence.Integration.ResultGuided'}else{'RGL.Divergence.Integration.SpacingAdaptive'}
 if($IncludeContracts -and $Mode -eq 'moving'){if($Variant -eq 1){$filter+='+RGL.Divergence.NativeReference.'};$filter+='+RGL.Divergence.Main.'}
 if($IncludeContracts -and $Mode -eq 'variant-contract'){$filter+='+RGL.Divergence.Main.'}
 $manifest=[ordered]@{runId=$RunId;variant=$Variant;mode=$Mode;filter=$filter;method=$method;sensors=$SensorCount;frames=$Frames;nativeNoise=[bool]$NativeNoise;startedAt=(Get-Date).ToString('o');head=(& git -C $project rev-parse HEAD);workingTreeIsSource=$true;sourceSha256=$sourceHashes;mapSha256=(Get-FileHash (Join-Path $project 'Content/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon.umap')).Hash;nativeDllSha256=(Get-FileHash (Join-Path $project 'Plugins/RGLUnreal/Source/ThirdParty/RGL/bin/Win64/RobotecGPULidar.dll')).Hash;editorModuleSha256=(Get-FileHash (Join-Path $project 'Plugins/RGLUnreal/Binaries/Win64/UnrealEditor-RGLUnreal.dll')).Hash;GPU=(& nvidia-smi --query-gpu=name,driver_version --format=csv,noheader);scope='functional integration; this run alone is not statistical/performance/full stage validation';RHI='NullRHI';ROS='Jazzy';domain=42;RMW='rmw_fastrtps_cpp';raw=$raw;serialGate=$gate}
 $manifest | ConvertTo-Json -Depth 12 | Set-Content (Join-Path $raw 'manifest.json') -Encoding utf8
 $pixi=Join-Path $env:USERPROFILE '.pixi/bin/pixi.exe'
 function Start-Ros([string]$Name,[string]$Command){
  $batch=Join-Path $raw ($Name+'.cmd')
  "@echo off`r`ncall `"$PSScriptRoot\Enter-ROS2Environment-Inner.cmd`"`r`nif errorlevel 1 exit /b %errorlevel%`r`n$Command`r`nexit /b %errorlevel%" | Set-Content $batch -Encoding ascii
  $argsText='run --manifest-path C:\pixi_ws\pixi.toml cmd /d /c ""'+$batch+'""'
  Start-Process $pixi -ArgumentList $argsText -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $raw ($Name+'.log')) -RedirectStandardError (Join-Path $raw ($Name+'.stderr.log'))
 }
 $checker=$null
 if($Mode -eq 'moving'){
  $checker=Start-Ros 'checker' ('python "'+$PSScriptRoot+'\Check-RGLDivergenceLive.py" --raw "'+$raw+'" --method '+$method+' --sensors '+$SensorCount)
  $processes+=$checker
  for($i=0;$i -lt 60 -and !(Test-Path (Join-Path $raw 'subscriber-ready.json'));$i++){if($checker.HasExited){throw 'Checker exited before ready'};Start-Sleep -Seconds 1}
  if(!(Test-Path (Join-Path $raw 'subscriber-ready.json'))){throw 'Checker readiness timeout'}
 }
 $noiseFlag=if($NativeNoise){' -RGLDvgNoise'}else{''}
 if($Retest){$noiseFlag+=' "-RGLDvgRetestRaw='+$raw+'"'}
 if($Uniform -ge 0){$noiseFlag+=' -RGLDvgUniform='+$Uniform.ToString([Globalization.CultureInfo]::InvariantCulture)}
 if($LiveGate){$noiseFlag+=' -RGLDvgLiveGate'}
 $command='"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "'+$project+'\GP.uproject" -NullRHI -unattended -nop4 -nosplash -NoSound -NoLiveCoding "-ExecCmds=Automation RunTests '+$filter+'" "-TestExit=Automation Test Queue Empty" "-ReportExportPath='+$raw+'\automation" "-RGLDvgRaw='+$raw+'" -RGLDvgSensors='+$SensorCount+' -RGLDvgFrames='+$Frames+' "-abslog='+$raw+'\unreal.log" -stdout -FullStdOutLogOutput'+$noiseFlag
 $editor=Start-Ros 'editor' $command;$processes+=$editor
 if($LiveGate -and $Mode -eq 'moving'){
  foreach($route in @('individual','native','cpu')){
   $ready=$false
   for($poll=0;$poll -lt 300;$poll++){
    $editor.Refresh();if($editor.HasExited){throw 'PIE ended before live visualization gate'}
    $receiptPath=Join-Path $raw 'routes-ready.json'
    if(Test-Path $receiptPath){try{$ready=(Get-Content -Raw $receiptPath | ConvertFrom-Json).$route}catch{$ready=$false}}
    if($ready){break};Start-Sleep -Seconds 1
   }
   if(!$ready){throw "Original receipt not ready for $route"}
   $config="Panels:`n  - Class: rviz_common/Displays`n    Name: Displays`nVisualization Manager:`n  Class: ''`n  Global Options:`n    Fixed Frame: map`n    Background Color: 18; 24; 36`n    Frame Rate: 30`n  Displays:`n"
   $colors=@('255; 220; 60','255; 140; 60','70; 220; 255','245; 245; 245')
   for($sensor=0;$sensor -lt $SensorCount;$sensor++){
    $group=if($SensorCount -eq 4){$sensor}elseif($sensor -eq 9){3}else{[int][Math]::Floor($sensor/3)}
    $topic='/rgl/divergence/m{0}/n{1}/{2}/sensor_{3:d2}/points' -f $method,$SensorCount,$route,$sensor
    $config+="    - Class: rviz_default_plugins/PointCloud2`n      Name: Sensor $sensor group $group`n      Enabled: true`n      Topic:`n        Value: $topic`n        Reliability Policy: Best Effort`n        Durability Policy: Volatile`n        History Policy: Keep Last`n        Depth: 5`n      Position Transformer: XYZ`n      Color Transformer: FlatColor`n      Color: $($colors[$group])`n      Style: Points`n      Size (Pixels): 3`n      Alpha: 1`n      Decay Time: 0`n"
   }
   $config+="  Enabled: true`n  Views:`n    Current:`n      Class: rviz_default_plugins/Orbit`n      Distance: 200`n      Focal Point: {X: 0, Y: 0, Z: 0}`n      Pitch: 1.3`n      Yaw: 0.7`n      Target Frame: map`nWindow Geometry:`n  Width: 1400`n  Height: 900`n"
   $rvizConfig=Join-Path $raw ($route+'.rviz');$config | Set-Content $rvizConfig -Encoding utf8
   $rvizProcess=Start-Ros ('rviz-'+$route) ('rviz2 -d "'+$rvizConfig+'"');$processes+=$rvizProcess
   [ordered]@{route=$route;originalReceiptAcknowledged=$true;rvizPid=$rvizProcess.Id;config=$rvizConfig;time=(Get-Date).ToString('o')} | ConvertTo-Json | Set-Content (Join-Path $raw 'visual-phase.json') -Encoding utf8
   $visualAck=Join-Path $raw ('visual-'+$route+'.ready')
   for($poll=0;$poll -lt 300 -and !(Test-Path $visualAck);$poll++){if($editor.HasExited){throw 'PIE stopped before visual QA'};Start-Sleep -Seconds 1}
   if(!(Test-Path $visualAck)){throw "Live visual QA timeout for $route"}
   $rvizProcess.Refresh();if(!$rvizProcess.HasExited){& taskkill /PID $rvizProcess.Id /T /F | Out-Null}
  }
 }
 $editor.WaitForExit();$editor.Refresh()
 $report=Get-Content -Raw (Join-Path $raw 'automation/index.json') | ConvertFrom-Json
 $automationPassed=$report.failed -eq 0 -and ($report.succeeded+$report.succeededWithWarnings) -gt 0 -and $report.notRun -eq 0 -and $report.inProcess -eq 0
 $receiptPassed=$null
 if($checker){$checker.WaitForExit(30000) | Out-Null;if(Test-Path (Join-Path $raw 'receipt.json')){$receiptPassed=(Get-Content -Raw (Join-Path $raw 'receipt.json') | ConvertFrom-Json).passed}}
 $result=[ordered]@{editorExit=$editor.ExitCode;automationPassed=$automationPassed;automationSucceeded=$report.succeeded;automationSucceededWithWarnings=$report.succeededWithWarnings;automationFailed=$report.failed;receipt=$receiptPassed;finishedAt=(Get-Date).ToString('o');automaticFullGateRelease=$false;scope=$manifest.scope}
 $result | ConvertTo-Json | Set-Content (Join-Path $raw 'runner-result.json') -Encoding utf8
 if($editor.ExitCode -ne 0 -or !$automationPassed -or ($Mode -eq 'moving' -and !$receiptPassed)){throw "Divergence run failed: $raw"}
 Write-Output $raw
} finally {
 foreach($process in $processes){$process.Refresh();if(!$process.HasExited){$taskPid=$process.Id; & taskkill /PID $taskPid /T /F | Out-Null}}
 $exclusive.Dispose()
}

param([ValidateSet('Build','Assets','Readback','Automation','Multiplayer','Singleplayer','Lifecycle')][string]$Mode='Readback')
$engineRoot='C:/Users/huaqijiang/Documents/Study/UE5'
$projectFile=(Resolve-Path './Lyra.uproject').Path
$projectRoot=(Get-Location).Path
if($Mode -eq 'Build') {
 & "$engineRoot/Engine/Build/BatchFiles/Build.bat" LyraEditor Win64 Development "-Project=$projectFile" -Module=LyraGame+LyraEditor+ShooterCoreRuntime -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=16 "-Log=$projectRoot/Saved/InteractionRebuild.log"
 exit $LASTEXITCODE
}
$shared=@($projectFile,'-EnablePlugins=PythonScriptPlugin','-unattended','-nullrhi','-nosound','-NoSourceControl','-ddc=NoZenLocalFallback',"-LocalDataCachePath=$projectRoot/DerivedDataCache","-abslog=$projectRoot/Saved/Interaction$Mode.log")
if($Mode -eq 'Automation') {
 & "$engineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @shared '-ExecCmds=Automation RunTests Lyra.Explorer.Interaction' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$projectRoot/Development/Interaction/Automation"
} elseif($Mode -in @('Multiplayer','Singleplayer','Lifecycle')) {
 $scriptName=if($Mode -eq 'Multiplayer'){'pie_multiplayer.py'}elseif($Mode -eq 'Lifecycle'){'pie_lifecycle.py'}else{'pie_singleplayer.py'}
 & "$engineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @shared "-ExecutePythonScript=$projectRoot/Development/Interaction/$scriptName"
} else {
 $scriptName=if($Mode -eq 'Assets'){'author_assets.py'}else{'readback_assets.py'}
 & "$engineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @shared -run=pythonscript '-NoShaderCompile' "-script=$projectRoot/Development/Interaction/$scriptName"
}
exit $LASTEXITCODE

param([Parameter(Mandatory=$true)][string]$Script, [string]$Log='ResourceTool.log')
$engineRoot='C:/Users/huaqijiang/Documents/Study/UE5'
$projectFile=(Resolve-Path './Lyra.uproject').Path
$scriptFile=(Resolve-Path $Script).Path
& "$engineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $projectFile -EnablePlugins=PythonScriptPlugin -run=pythonscript "-script=$scriptFile" -unattended -nullrhi -nosound -NoShaderCompile -NoSourceControl -ddc=NoZenLocalFallback "-LocalDataCachePath=$((Get-Location).Path)/DerivedDataCache" "-abslog=$((Get-Location).Path)/Saved/Accolades/$Log"
exit $LASTEXITCODE

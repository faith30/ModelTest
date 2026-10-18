param([string]$Prefix='Final')
$engineRoot='C:/Users/huaqijiang/Documents/Study/UE5'
$projectFile=(Resolve-Path './Lyra.uproject').Path
$base=(Get-Location).Path
$common=@('-unattended','-nullrhi','-nosound','-NoShaderCompile','-NoSourceControl','-ddc=NoZenLocalFallback',"-LocalDataCachePath=$base/DerivedDataCache")
$cases=@(
    @{Name='DedicatedServer'; URL='/ShooterMaps/Maps/L_Expanse?Experience=B_ShooterGame_Elimination?NumBots=8'; Extra=@('-server','-port=7787','-ExecCmds="Lyra.Accolades.CombatProbe 5 0"')},
    @{Name='DedicatedClientA'; URL='127.0.0.1:7787'; Extra=@('-game')},
    @{Name='DedicatedClientB'; URL='127.0.0.1:7787'; Extra=@('-game')},
    @{Name='ListenHost'; URL='/ShooterMaps/Maps/L_Expanse?listen?Experience=B_ShooterGame_Elimination?NumBots=8'; Extra=@('-game','-port=7788','-ExecCmds="Lyra.Accolades.CombatProbe 5 0,Lyra.Accolades.CombatProbe 5 1"')},
    @{Name='ListenClient'; URL='127.0.0.1:7788'; Extra=@('-game')},
    @{Name='ControlPoints'; URL='/ShooterMaps/Maps/L_Expanse?Experience=B_LyraShooterGame_ControlPoints?NumBots=8'; Extra=@('-game','-ExecCmds="Lyra.Accolades.CombatProbe 5 0"')}
)
$processes=@()
foreach($case in $cases) {
    $args=@(('"'+$projectFile+'"'),$case.URL)+$common+$case.Extra+@("-abslog=$base/Saved/Accolades/$Prefix$($case.Name).log")
    $process=Start-Process -FilePath "$engineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $args -WindowStyle Hidden -PassThru
    $processes+=@{Name=$case.Name;Id=$process.Id;Arguments=$args}
}
$processes | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "Saved/Accolades/$Prefix-processes.json"
$processes | ForEach-Object { Write-Output "$($_.Name): $($_.Id)" }

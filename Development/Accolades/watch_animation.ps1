param([int]$ProcessId,[string]$Log='Saved/Accolades/AimFireIsolated.log',[int]$Seconds=120,[int]$FinalCount=2)
$until=[DateTime]::UtcNow.AddSeconds($Seconds)
$seen=0
while ([DateTime]::UtcNow -lt $until) {
    $count=@(Select-String -LiteralPath $Log -SimpleMatch 'Accolade presented player=').Count
    if ($count -gt $seen) {
        & "$PSScriptRoot/capture_window.ps1" -ProcessId $ProcessId -Output "Saved/Accolades/fire-toast-$count-enter.png"
        Start-Sleep -Milliseconds 300
        & "$PSScriptRoot/capture_window.ps1" -ProcessId $ProcessId -Output "Saved/Accolades/fire-toast-$count-visible.png"
        if ($count -eq $FinalCount) {
            Start-Sleep -Milliseconds 2250
            & "$PSScriptRoot/capture_window.ps1" -ProcessId $ProcessId -Output "Saved/Accolades/fire-toast-$count-leaving.png"
            Start-Sleep -Milliseconds 450
            & "$PSScriptRoot/capture_window.ps1" -ProcessId $ProcessId -Output "Saved/Accolades/fire-toast-$count-removed.png"
            break
        }
        $seen=$count
    }
    Start-Sleep -Milliseconds 50
}

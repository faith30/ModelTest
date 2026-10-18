param([int]$ProcessId,[string]$Log='Saved/Accolades/VisualStandalone2.log',[int]$Seconds=90,[string]$Prefix='toast')
$until=[DateTime]::UtcNow.AddSeconds($Seconds)
$seen=0
while ([DateTime]::UtcNow -lt $until) {
    $count=@(Select-String -LiteralPath $Log -SimpleMatch 'Accolade presented player=').Count
    if ($count -gt $seen) {
        Start-Sleep -Milliseconds 300
        & "$PSScriptRoot/capture_window.ps1" -ProcessId $ProcessId -Output "Saved/Accolades/$Prefix-$count.png"
        Write-Output "Captured $Prefix-$count.png"
        $seen=$count
    }
    Start-Sleep -Milliseconds 100
}

param([string]$Action = 'status')
# QQ Music transport helper for DaFeiYu Pet (v1.4+).
# Uses the Windows System Media Transport Controls session exposed by QQMusic.exe.
# Pure ASCII on purpose: Windows PowerShell 5.1 reads BOM-less scripts as ANSI.
$ErrorActionPreference = 'Stop'
try {
    Add-Type -AssemblyName System.Runtime.WindowsRuntime
    $asTaskGeneric = ([System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
        $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
    })[0]
    function Await($WinRtTask, $ResultType) {
        $asTask = $asTaskGeneric.MakeGenericMethod($ResultType)
        $netTask = $asTask.Invoke($null, @($WinRtTask))
        $netTask.Wait(-1) | Out-Null
        $netTask.Result
    }
    [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager, Windows.Media.Control, ContentType = WindowsRuntime] | Out-Null
    [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionPlaybackStatus, Windows.Media.Control, ContentType = WindowsRuntime] | Out-Null
    $mgr = Await ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager]::RequestAsync()) ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager])
    $s = $mgr.GetSessions() | Where-Object { $_.SourceAppUserModelId -eq 'QQMusic.exe' } | Select-Object -First 1
    if (-not $s) { Write-Output '{"ok":false,"error":"not_running"}'; exit 0 }
    $ok = $true
    $err = ''
    try {
        if ($Action -eq 'toggle') { $ok = Await ($s.TryTogglePlayPauseAsync()) ([bool]) }
        elseif ($Action -eq 'play') { $ok = Await ($s.TryPlayAsync()) ([bool]) }
        elseif ($Action -eq 'pause') { $ok = Await ($s.TryPauseAsync()) ([bool]) }
        elseif ($Action -eq 'prev') { $ok = Await ($s.TrySkipPreviousAsync()) ([bool]) }
        elseif ($Action -eq 'next') { $ok = Await ($s.TrySkipNextAsync()) ([bool]) }
    } catch { $ok = $false; $err = $_.Exception.Message }
    Start-Sleep -Milliseconds 120
    $status = 0
    $title = ''
    try { $status = [int]$s.GetPlaybackInfo().PlaybackStatus } catch { }
    try {
        $props = Await ($s.TryGetMediaPropertiesAsync()) ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionMediaProperties])
        $title = [string]$props.Title
    } catch { }
    $playing = ($status -eq 4)
    $o = [ordered]@{ ok = [bool]$ok; playing = [bool]$playing; status = $status; title = $title; error = $err }
    Write-Output ($o | ConvertTo-Json -Compress)
} catch {
    Write-Output (@{ ok = $false; error = $_.Exception.Message } | ConvertTo-Json -Compress)
}

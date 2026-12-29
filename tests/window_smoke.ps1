param([Parameter(Mandatory=$true)][string]$Program)
$ErrorActionPreference = 'Stop'

Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ParticleWindow {
    [DllImport("user32.dll", SetLastError=true)]
    public static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    public static extern IntPtr FindWindow(IntPtr className, string windowName);
    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint owner);
}
'@

function Wait-ControlMarker([string]$Path, [string]$Marker) {
    $deadline = (Get-Date).AddSeconds(5)
    while ((Get-Date) -lt $deadline) {
        if (Select-String -LiteralPath $Path -SimpleMatch $Marker -Quiet) { return }
        Start-Sleep -Milliseconds 100
    }
    throw "Missing control marker: $Marker"
}
function Send-ControlKey([IntPtr]$Handle, [int]$Key) {
    if (-not [ParticleWindow]::PostMessage($Handle, 0x0100, [IntPtr]$Key, [IntPtr]1)) { throw "Key down failed" }
    if (-not [ParticleWindow]::PostMessage($Handle, 0x0101, [IntPtr]$Key, [IntPtr]0xC0000001)) { throw "Key up failed" }
}

$exe = (Resolve-Path -LiteralPath $Program).Path
foreach ($method in @('Escape', 'Close')) {
    $stdout = Join-Path $env:TEMP ("particles-" + [Guid]::NewGuid().ToString() + ".log")
    $stderr = "$stdout.err"
    $process = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -RedirectStandardOutput $stdout -RedirectStandardError $stderr -PassThru
    try {
        $handle = [IntPtr]::Zero
        $deadline = (Get-Date).AddSeconds(15)
        while ((Get-Date) -lt $deadline) {
            $process.Refresh()
            if ($process.HasExited) { throw "Program exited before a window appeared" }
            $handle = [ParticleWindow]::FindWindow([IntPtr]::Zero, 'Click for particles!')
            if ($handle -ne [IntPtr]::Zero) {
                [uint32]$owner = 0
                [void][ParticleWindow]::GetWindowThreadProcessId($handle, [ref]$owner)
                if ($owner -eq $process.Id -and (Select-String -LiteralPath $stdout -SimpleMatch 'Unit tests complete.  Starting engine' -Quiet)) { break }
            }
            $handle = [IntPtr]::Zero
            Start-Sleep -Milliseconds 100
        }
        if ($handle -eq [IntPtr]::Zero) { throw 'Verified particle window or startup marker did not appear' }
        Send-ControlKey $handle 32
        Wait-ControlMarker $stdout "Simulation paused"
        $position = [IntPtr](160 + (160 -shl 16))
        if (-not [ParticleWindow]::PostMessage($handle, 0x0201, [IntPtr]1, $position)) { throw 'Mouse down failed' }
        if (-not [ParticleWindow]::PostMessage($handle, 0x0202, [IntPtr]::Zero, $position)) { throw 'Mouse up failed' }
        Send-ControlKey $handle 67
        Wait-ControlMarker $stdout "Cleared 5 particles"
        Send-ControlKey $handle 32
        Wait-ControlMarker $stdout "Simulation resumed"
        if (-not [ParticleWindow]::PostMessage($handle, 0x0201, [IntPtr]1, $position)) { throw 'Mouse down failed' }
        if (-not [ParticleWindow]::PostMessage($handle, 0x0202, [IntPtr]::Zero, $position)) { throw 'Mouse up failed' }
        Start-Sleep -Milliseconds 300
        if ($method -eq 'Escape') {
            if (-not [ParticleWindow]::PostMessage($handle, 0x0100, [IntPtr]27, [IntPtr]0x00010001)) { throw 'Escape failed' }
        } else {
            if (-not [ParticleWindow]::PostMessage($handle, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)) { throw 'Close failed' }
        }
        if (-not $process.WaitForExit(8000)) { throw "Window did not exit on $method" }
        if ($process.ExitCode -ne 0) { throw "Program failed on $method with exit $($process.ExitCode)" }
        Write-Host "Window exited cleanly on $method"
    } finally {
        if (-not $process.HasExited) { Stop-Process -Id $process.Id -Force }
        Get-Content -LiteralPath $stdout -ErrorAction SilentlyContinue | Write-Host
        Get-Content -LiteralPath $stderr -ErrorAction SilentlyContinue | Write-Host
        Remove-Item -LiteralPath $stdout,$stderr -ErrorAction SilentlyContinue
        $process.Dispose()
    }
}

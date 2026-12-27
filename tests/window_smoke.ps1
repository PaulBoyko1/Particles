param([Parameter(Mandatory=$true)][string]$Program)
$ErrorActionPreference = 'Stop'

Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ParticleWindow {
    [DllImport("user32.dll", SetLastError=true)]
    public static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);
}
'@

$exe = (Resolve-Path -LiteralPath $Program).Path
foreach ($method in @('Escape', 'Close')) {
    $process = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -PassThru
    try {
        $handle = [IntPtr]::Zero
        $deadline = (Get-Date).AddSeconds(15)
        while ((Get-Date) -lt $deadline) {
            $process.Refresh()
            if ($process.HasExited) { throw "Program exited before a window appeared" }
            $handle = $process.MainWindowHandle
            if ($handle -ne [IntPtr]::Zero) { break }
            Start-Sleep -Milliseconds 100
        }
        if ($handle -eq [IntPtr]::Zero) { throw 'Window did not appear' }
        $position = [IntPtr](160 + (160 -shl 16))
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
        $process.Dispose()
    }
}

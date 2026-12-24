$ErrorActionPreference = 'Stop'
$listeners = Get-NetTCPConnection -LocalPort 47831 -State Listen -ErrorAction SilentlyContinue
if (-not $listeners) { exit 0 }

$processIds = $listeners | Select-Object -ExpandProperty OwningProcess -Unique
foreach ($processId in $processIds) {
    $process = Get-Process -Id $processId -ErrorAction SilentlyContinue
    if (-not $process) { continue }
    if ($process.ProcessName -ne 'node') {
        Write-Host "El puerto 47831 lo ocupa $($process.ProcessName) (PID $processId). No lo cerré."
        exit 1
    }
}

foreach ($processId in $processIds) {
    $process = Get-Process -Id $processId -ErrorAction SilentlyContinue
    if ($process -and $process.ProcessName -eq 'node') {
        Write-Host "Reiniciando el puente anterior para habilitar la Wi-Fi..."
        Stop-Process -Id $processId -Force
    }
}
Start-Sleep -Milliseconds 500


# Avisa si hay menos de 4 GB de RAM libre (el cuelgue de GPU tras viajar de mapa se asocia a poca RAM). No cierra nada.
$os = Get-CimInstance Win32_OperatingSystem
$libre = [math]::Round($os.FreePhysicalMemory / 1MB, 1)
$csv = Join-Path $PSScriptRoot '..\estudio_vivo\ram_pruebas.csv'
if (-not (Test-Path $csv)) { 'fecha,ram_libre_gb' | Out-File $csv -Encoding utf8 }
"$(Get-Date -Format 'yyyy-MM-dd HH:mm'),$libre" | Out-File $csv -Append -Encoding utf8
if ($libre -lt 4) { Write-Host "AVISO: solo $libre GB de RAM libre (recomendado >= 4). Cierra navegador, Claude y Epic Launcher." -ForegroundColor Yellow; exit 1 }
Write-Host "RAM libre: $libre GB (OK)" -ForegroundColor Green

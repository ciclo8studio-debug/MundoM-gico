# Pide la key de OpenRouter (oculta al escribir) y la guarda en .env.claude-gratis.
# La key nunca se muestra ni se sube a Git (el archivo esta en .gitignore).
$envFile = Join-Path (Split-Path $PSScriptRoot) '.env.claude-gratis'
if (-not (Test-Path $envFile)) { Copy-Item "$envFile.example" $envFile }

$sec = Read-Host 'Pega tu key de OpenRouter (sk-or-v1-...) y Enter' -AsSecureString
$key = [Runtime.InteropServices.Marshal]::PtrToStringAuto([Runtime.InteropServices.Marshal]::SecureStringToBSTR($sec)).Trim()
if ($key -notlike 'sk-or-*') { Write-Host 'Eso no parece una key de OpenRouter (debe partir con sk-or-). No se guardo nada.'; return }

$lines = Get-Content $envFile | Where-Object { $_ -notmatch '^\s*notepad ' } | ForEach-Object {
    if ($_ -match '^ANTHROPIC_AUTH_TOKEN=') { "ANTHROPIC_AUTH_TOKEN=$key" } else { $_ }
}
Set-Content $envFile $lines -Encoding UTF8
Write-Host 'Listo: key guardada. Ahora ejecuta: claude-nube-gratis'

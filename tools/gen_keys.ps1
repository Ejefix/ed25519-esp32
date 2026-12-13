# gen_keys.ps1 - создать пару ключей производителя (Ed25519) в certs/.
#
# Создаёт:
#   certs/mfr_sk.pem  - ЗАКРЫТЫЙ ключ (BEGIN PRIVATE KEY), никому не отдавать
#   certs/mfr_pk.pem  - ОТКРЫТЫЙ ключ (BEGIN PUBLIC KEY)
#
# Usage:
#   .\tools\gen_keys.ps1
#   .\tools\gen_keys.ps1 -Force     # перезаписать существующие ключи
#
# ВНИМАНИЕ: новые ключи делают недействительными все прежние подписи
# (device_signature.h), их придётся перегенерировать через sign_mac.ps1.

param(
    [switch]$Force
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$certsDir = Join-Path $projectRoot "certs"
$skPath = Join-Path $certsDir "mfr_sk.pem"
$pkPath = Join-Path $certsDir "mfr_pk.pem"
$openssl = "C:\Program Files\Git\usr\bin\openssl.exe"

if (-not (Test-Path $openssl)) {
    throw "Не найден openssl: $openssl"
}

New-Item -ItemType Directory -Force -Path $certsDir | Out-Null

if (((Test-Path $skPath) -or (Test-Path $pkPath)) -and -not $Force) {
    throw "Ключи уже есть в certs/. Пересоздать: -Force (старые будут перезаписаны)."
}

if ($Force) {
    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    if (Test-Path $skPath) { Copy-Item $skPath "$skPath.bak-$stamp" -Force }
    if (Test-Path $pkPath) { Copy-Item $pkPath "$pkPath.bak-$stamp" -Force }
    Write-Host "Старые ключи сохранены как *.bak-$stamp"
}

& $openssl genpkey -algorithm ED25519 -out $skPath
if ($LASTEXITCODE -ne 0) { throw "openssl genpkey failed: $LASTEXITCODE" }

& $openssl pkey -in $skPath -pubout -out $pkPath
if ($LASTEXITCODE -ne 0) { throw "openssl pkey failed: $LASTEXITCODE" }

Write-Host ""
Write-Host "Готово:"
Write-Host "  OPEN  : $pkPath"
Write-Host "  PRIVATE: $skPath  (не коммитить, не публиковать)"
Write-Host ""
Write-Host "Дальше подпишите плату:"
Write-Host "  .\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44"

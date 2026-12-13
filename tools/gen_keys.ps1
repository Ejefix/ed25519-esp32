# gen_keys.ps1 - create the manufacturer Ed25519 key pair in certs/.
#
# Creates:
#   certs/mfr_sk.pem  - PRIVATE key (BEGIN PRIVATE KEY), never share it
#   certs/mfr_pk.pem  - PUBLIC  key (BEGIN PUBLIC KEY)
#
# Usage:
#   .\tools\gen_keys.ps1
#   .\tools\gen_keys.ps1 -Force     # overwrite existing keys
#
# WARNING: new keys invalidate all previous signatures (device_signature.h);
# re-sign the boards with sign_mac.ps1.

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
    throw "openssl not found: $openssl"
}

New-Item -ItemType Directory -Force -Path $certsDir | Out-Null

if (((Test-Path $skPath) -or (Test-Path $pkPath)) -and -not $Force) {
    throw "Keys already exist in certs/. Use -Force to overwrite them."
}

if ($Force) {
    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    if (Test-Path $skPath) { Copy-Item $skPath "$skPath.bak-$stamp" -Force }
    if (Test-Path $pkPath) { Copy-Item $pkPath "$pkPath.bak-$stamp" -Force }
    Write-Host "Old keys backed up as *.bak-$stamp"
}

& $openssl genpkey -algorithm ED25519 -out $skPath
if ($LASTEXITCODE -ne 0) { throw "openssl genpkey failed: $LASTEXITCODE" }

& $openssl pkey -in $skPath -pubout -out $pkPath
if ($LASTEXITCODE -ne 0) { throw "openssl pkey failed: $LASTEXITCODE" }

Write-Host ""
Write-Host "Done:"
Write-Host "  PUBLIC : $pkPath"
Write-Host "  PRIVATE: $skPath  (do not commit, do not publish)"
Write-Host ""
Write-Host "Next, sign the board:"
Write-Host "  .\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44"

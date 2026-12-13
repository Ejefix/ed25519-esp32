# sign_mac.ps1 - подписать MAC платы ключом производителя.
#
# Читает certs/mfr_sk.pem (единственное место для закрытого ключа),
# подписывает deviceId (8 байт BE) и пишет:
#   components/ed25519/include/device_signature.h
#   certs/device_signature.bin
#
# Usage:
#   .\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
#   .\tools\sign_mac.ps1 -Mac 75392978027992

param(
    [Parameter(Mandatory = $true)]
    [string]$Mac
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$keyPath = Join-Path $projectRoot "certs\mfr_sk.pem"
$openssl = "C:\Program Files\Git\usr\bin\openssl.exe"
$header = Join-Path $projectRoot "components\ed25519\include\device_signature.h"
$sigBin = Join-Path $projectRoot "certs\device_signature.bin"

if (-not (Test-Path $keyPath)) {
    throw "Нет закрытого ключа: $keyPath. Положите mfr_sk.pem в certs/ (в git его нет)."
}
if (-not (Test-Path $openssl)) {
    throw "Не найден openssl: $openssl"
}

# MAC (colon) или deviceId (decimal) -> uint64 deviceId.
if ($Mac -match '^[0-9A-Fa-f]{2}(:[0-9A-Fa-f]{2}){5}$') {
    $macBytes = $Mac -split ':'
    [array]::Reverse($macBytes)
    $deviceId = [Convert]::ToUInt64(($macBytes -join ''), 16)
}
else {
    $deviceId = [uint64]$Mac
}

# Сообщение — 8 байт deviceId, старший байт первым (как в hello-кадре).
$bytes = [BitConverter]::GetBytes([uint64]$deviceId)
[Array]::Reverse($bytes)

$tmp = [System.IO.Path]::GetTempFileName()
try {
    [System.IO.File]::WriteAllBytes($tmp, $bytes)
    & $openssl pkeyutl -sign -inkey $keyPath -rawin -in $tmp -out $sigBin
    if ($LASTEXITCODE -ne 0) {
        throw "openssl failed with code $LASTEXITCODE"
    }
}
finally {
    Remove-Item $tmp -Force -ErrorAction SilentlyContinue
}

$sig = [System.IO.File]::ReadAllBytes($sigBin)
if ($sig.Length -ne 64) {
    throw "Подпись не 64 байта: $($sig.Length)"
}

# Заголовок для прошивки: 12 байт в строке.
$rows = @()
for ($i = 0; $i -lt $sig.Length; $i += 12) {
    $end = [Math]::Min($i + 11, $sig.Length - 1)
    $chunk = $sig[$i..$end] | ForEach-Object { "0x{0:x2}" -f $_ }
    $rows += "    " + ($chunk -join ", ") + ","
}

$headerText = @"
#pragma once

#include <cstdint>

/*
 * Подпись производителя для MAC $Mac (deviceId $deviceId).
 * Файл сгенерирован sign_mac.ps1 — вручную не редактировать.
 */
static const uint8_t kDeviceSignature[64] = {
$($rows -join "`r`n")
};
"@

$headerDir = Split-Path $header -Parent
if (-not (Test-Path $headerDir)) {
    New-Item -ItemType Directory -Force -Path $headerDir | Out-Null
}
[System.IO.File]::WriteAllText($header, $headerText, (New-Object System.Text.UTF8Encoding($false)))

Write-Host "MAC:       $Mac"
Write-Host "deviceId:  $deviceId"
Write-Host "signature: $sigBin"
Write-Host "header:    $header"

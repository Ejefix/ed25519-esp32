# generate_device_signature.ps1 - sign the connected board automatically.
#
# Finds the ESP32 connected over USB (reads its MAC with esptool), then calls
# sign_mac.ps1 to write device_signature.h into the component's certs/ folder.
#
# This is the convenient path; sign_mac.ps1 -Mac <MAC> stays available for an
# explicit, scriptable sign.
#
# Usage:
#   .\tools\generate_device_signature.ps1
#   .\tools\generate_device_signature.ps1 -Mac D8:85:AC:CB:22:04
#   .\tools\generate_device_signature.ps1 -Port COM13
#   .\tools\generate_device_signature.ps1 -OutDir D:\MIDCA_IDF\ESP_NOW_NODE\managed_components\ed25519\certs

param(
    [string]$Mac = "",
    [string]$Port = "",
    [string]$OutDir = "",
    [string]$Esptool = ""
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$certsDir = Join-Path $projectRoot "components\ed25519\certs"
$signScript = Join-Path $PSScriptRoot "sign_mac.ps1"

if (-not $Esptool) {
    $Esptool = $env:MIDCA_ESPTOOL
}
if (-not $Esptool) {
    $Esptool = "D:\Espressif\tools\python\v6.1\venv\Scripts\esptool.exe"
}

if (-not $OutDir) {
    $OutDir = $certsDir
}
$OutDir = [System.IO.Path]::GetFullPath($OutDir)

if (-not (Test-Path $Esptool)) {
    throw "esptool not found: $Esptool. Set -Esptool or MIDCA_ESPTOOL."
}
if (-not (Test-Path $signScript)) {
    throw "signer not found: $signScript"
}

$macColon = $Mac
if (-not $macColon) {
    $macColon = $env:MIDCA_MAC
}

if (-not $macColon) {
    $ports = @()
    if ($Port) {
        $ports = @($Port)
    }
    else {
        $ports = @([System.IO.Ports.SerialPort]::GetPortNames())
    }

    if ($ports.Count -eq 0) {
        Write-Warning "No COM ports found; the signature is not regenerated."
        Write-Warning "Pass -Mac <MAC> to sign a specific board."
        exit 0
    }

    $detected = @()
    foreach ($candidate in $ports) {
        Write-Host "Checking $candidate ..."
        $prev = $ErrorActionPreference
        try {
            $ErrorActionPreference = "Continue"
            $output = & $Esptool --port $candidate read-mac 2>&1
            $code = $LASTEXITCODE
        }
        finally {
            $ErrorActionPreference = $prev
        }

        $text = $output -join "`n"
        if ($code -eq 0 -and $text -match 'MAC:\s*([0-9A-Fa-f]{2}(?::[0-9A-Fa-f]{2}){5})') {
            $detected += [PSCustomObject]@{ Port = $candidate; MAC = $Matches[1] }
            Write-Host "ESP32 detected on $candidate"
        }
    }

    if ($detected.Count -eq 0) {
        Write-Warning "No ESP32 detected; the signature is not regenerated."
        exit 0
    }
    if ($detected.Count -gt 1) {
        Write-Warning "Several ESP32 detected; the signature is not regenerated."
        foreach ($d in $detected) { Write-Warning "  $($d.Port)  $($d.MAC)" }
        Write-Warning "Pass -Port COMx or -Mac <MAC>."
        exit 0
    }

    $macColon = $detected[0].MAC
}

if ($macColon -notmatch '^[0-9A-Fa-f]{2}(:[0-9A-Fa-f]{2}){5}$') {
    throw "Invalid MAC: $macColon"
}

# DeviceId = MAC as little-endian uint64; sign_mac.ps1 accepts either form.
$macBytes = $macColon -split ':'
[array]::Reverse($macBytes)
$deviceId = [Convert]::ToUInt64(($macBytes -join ''), 16)

& $signScript -Mac $deviceId -OutDir $OutDir

Write-Host "Signed $macColon (deviceId $deviceId) into $OutDir"

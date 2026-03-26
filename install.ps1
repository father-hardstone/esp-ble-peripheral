# Install everything needed to build this project without the PlatformIO VS Code extension:
# - Python 3 (if missing: instructions to install)
# - pip (upgrade if present)
# - PlatformIO Core (CLI)
# - ESP32 platform, toolchain, framework, and project libraries
#
# Run once. Requires: internet. After this, use build.ps1 / upload.ps1 / monitor.ps1.

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

# ---- Find Python 3 ----
$py = $null
foreach ($cmd in @("py -3", "python3", "python")) {
    try {
        $version = Invoke-Expression "$cmd --version 2>&1"
        if ($version -match "Python 3\.\d+") {
            $py = $cmd
            Write-Host "Using: $py -> $version" -ForegroundColor Cyan
            break
        }
    } catch {}
}
if (-not $py) {
    Write-Host "Python 3 not found." -ForegroundColor Red
    Write-Host "Install it with: winget install Python.Python.3.12" -ForegroundColor Yellow
    Write-Host "Or download from https://www.python.org/downloads/ (check 'Add Python to PATH')." -ForegroundColor Yellow
    exit 1
}

# ---- Upgrade pip ----
Write-Host "`nUpgrading pip..." -ForegroundColor Cyan
Invoke-Expression "$py -m pip install --upgrade pip"
if ($LASTEXITCODE -ne 0) { Write-Error "pip upgrade failed"; exit 1 }

# ---- Install PlatformIO Core ----
Write-Host "`nInstalling PlatformIO Core (this may take a minute)..." -ForegroundColor Cyan
Invoke-Expression "$py -m pip install --upgrade platformio"
if ($LASTEXITCODE -ne 0) { Write-Error "PlatformIO install failed"; exit 1 }

# ---- Install project dependencies: ESP32 platform, toolchain, framework, libraries ----
Write-Host "`nInstalling project dependencies (ESP32 platform + toolchain + libraries)..." -ForegroundColor Cyan
Write-Host "First run can take several minutes (downloads toolchain and SDK)..." -ForegroundColor Gray
Invoke-Expression "$py -m platformio pkg install"
if ($LASTEXITCODE -ne 0) { Write-Error "pkg install failed"; exit 1 }

# ---- First build to ensure toolchain is fully ready ----
Write-Host "`nRunning first build to finalize toolchain..." -ForegroundColor Cyan
Invoke-Expression "$py -m platformio run"
if ($LASTEXITCODE -ne 0) { Write-Error "First build failed"; exit 1 }

Write-Host "`nDone. You can use:" -ForegroundColor Green
Write-Host "  .\build.ps1   - build" -ForegroundColor White
Write-Host "  .\upload.ps1  - build and upload to device" -ForegroundColor White
Write-Host "  .\monitor.ps1 - serial monitor" -ForegroundColor White
exit 0

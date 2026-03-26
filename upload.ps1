# Upload firmware to ESP32. Plug in board first. Uses Python's platformio when pio isn't on PATH.
# Optional: pass COM port, e.g. .\upload.ps1 COM5
Set-Location $PSScriptRoot
if ($args[0]) { python -m platformio run --target upload --upload-port $args[0] }
else          { python -m platformio run --target upload }
exit $LASTEXITCODE

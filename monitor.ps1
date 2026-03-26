# Open Serial Monitor at 115200 baud. Uses Python's platformio when pio isn't on PATH.
Set-Location $PSScriptRoot
python -m platformio device monitor -b 115200
exit $LASTEXITCODE

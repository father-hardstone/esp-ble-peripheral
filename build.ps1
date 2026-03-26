# Build the project (no upload). Uses Python's platformio when pio isn't on PATH.
Set-Location $PSScriptRoot
python -m platformio run
exit $LASTEXITCODE

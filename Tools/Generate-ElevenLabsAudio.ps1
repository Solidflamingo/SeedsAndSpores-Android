$ErrorActionPreference = 'Stop'

$systemPython = Get-Command 'python' -ErrorAction Stop
$environmentPath = Join-Path $PSScriptRoot '.venv'
$pythonPath = Join-Path $environmentPath 'Scripts\python.exe'

if (-not (Test-Path $pythonPath)) {
    & $systemPython.Source -m venv $environmentPath
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

& $pythonPath -c 'import dotenv, elevenlabs' 2>$null
if ($LASTEXITCODE -ne 0) {
    & $pythonPath -m pip install --disable-pip-version-check -r (Join-Path $PSScriptRoot 'requirements.txt')
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

& $pythonPath (Join-Path $PSScriptRoot 'generate_elevenlabs_audio.py')
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

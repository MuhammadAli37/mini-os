$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$backend = Join-Path $projectRoot 'build-web\backend\MiniOSWeb.exe'
$frontend = Join-Path $projectRoot 'frontend'

if (-not (Test-Path -LiteralPath $backend)) {
    Write-Host 'Building the C++ web backend...' -ForegroundColor Cyan
    & (Join-Path $projectRoot 'scripts\build-web-msvc.cmd')
    if ($LASTEXITCODE -ne 0) { throw "Backend build failed with exit code $LASTEXITCODE." }
}

if (-not (Test-Path -LiteralPath (Join-Path $frontend 'node_modules'))) {
    Write-Host 'Installing frontend dependencies...' -ForegroundColor Cyan
    Push-Location $frontend
    try { & npm.cmd install; if ($LASTEXITCODE -ne 0) { throw "npm install failed with exit code $LASTEXITCODE." } }
    finally { Pop-Location }
}

$backendProcess = Start-Process -FilePath $backend -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru
$frontendProcess = Start-Process -FilePath 'npm.cmd' -ArgumentList 'run','dev' -WorkingDirectory $frontend -WindowStyle Hidden -PassThru

$runtime = @{ backendPid = $backendProcess.Id; frontendPid = $frontendProcess.Id; startedAt = (Get-Date).ToString('o') }
$runtime | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $projectRoot '.minios-runtime.json')

$ready = $false
for ($attempt = 0; $attempt -lt 30; $attempt++) {
    try {
        $health = Invoke-RestMethod -Uri 'http://127.0.0.1:8080/api/health' -TimeoutSec 1
        if ($health.status -eq 'ok') { $ready = $true; break }
    } catch { Start-Sleep -Milliseconds 300 }
}

if (-not $ready) {
    Stop-Process -Id $backendProcess.Id,$frontendProcess.Id -ErrorAction SilentlyContinue
    throw 'The backend did not become ready on port 8080.'
}

$frontendReady = $false
for ($attempt = 0; $attempt -lt 40; $attempt++) {
    try {
        $page = Invoke-WebRequest -Uri 'http://localhost:5173' -TimeoutSec 1 -UseBasicParsing
        if ($page.StatusCode -eq 200) { $frontendReady = $true; break }
    } catch { Start-Sleep -Milliseconds 300 }
}
if (-not $frontendReady) {
    Stop-Process -Id $backendProcess.Id,$frontendProcess.Id -ErrorAction SilentlyContinue
    throw 'The frontend did not become ready on port 5173.'
}
Write-Host ''
Write-Host 'MiniOS is running.' -ForegroundColor Green
Write-Host 'Frontend: http://localhost:5173' -ForegroundColor Cyan
Write-Host 'Backend:  http://127.0.0.1:8080' -ForegroundColor DarkCyan
Write-Host "Process IDs: backend $($backendProcess.Id), frontend $($frontendProcess.Id)"

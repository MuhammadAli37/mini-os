param([string]$BaseUrl = 'http://127.0.0.1:8080')

$ErrorActionPreference = 'Stop'
$passes = [System.Collections.Generic.List[string]]::new()

function Invoke-JsonPost([string]$Path, [hashtable]$Body) {
    Invoke-RestMethod -Uri ($BaseUrl + $Path) -Method Post -ContentType 'application/json' -Body ($Body | ConvertTo-Json -Depth 12 -Compress)
}
function Invoke-JsonPut([string]$Path, [hashtable]$Body) {
    Invoke-RestMethod -Uri ($BaseUrl + $Path) -Method Put -ContentType 'application/json' -Body ($Body | ConvertTo-Json -Depth 12 -Compress)
}
function Confirm([bool]$Condition, [string]$Name) {
    if (-not $Condition) { throw "Check failed: $Name" }
    $passes.Add($Name)
}

$suffix = Get-Random -Minimum 1000 -Maximum 9999
$health = Invoke-RestMethod "$BaseUrl/api/health"
Confirm ($health.status -eq 'ok') 'health'

$first = Invoke-JsonPost '/api/processes' @{ name = "api-a-$suffix"; burstTime = 6; priority = 2; arrivalTime = 0 }
$second = Invoke-JsonPost '/api/processes' @{ name = "api-b-$suffix"; burstTime = 3; priority = 1; arrivalTime = 1 }
Confirm ($first.pid -gt 0 -and $second.pid -gt $first.pid) 'process creation'
$null = Invoke-JsonPost "/api/processes/$($second.pid)/suspend" @{}
$resumed = Invoke-JsonPost "/api/processes/$($second.pid)/resume" @{}
Confirm ($resumed.state -eq 'Ready') 'process suspend/resume'

foreach ($algorithm in 'fcfs', 'sjf', 'rr', 'priority') {
    $result = Invoke-JsonPost '/api/scheduling/run' @{ algorithm = $algorithm; quantum = 2 }
    Confirm ($result.metrics.Count -ge 2) "schedule $algorithm"
}

$memory = Invoke-JsonPost '/api/memory/allocate' @{ pid = $first.pid; bytes = 96; strategy = 'best' }
Confirm ($memory.used -ge 96) 'memory allocation'
$memory = Invoke-JsonPost '/api/memory/deallocate' @{ pid = $first.pid }
Confirm ($null -ne $memory.blocks) 'memory deallocation'

$directory = "/api-$suffix"
$file = "$directory/notes.txt"
$null = Invoke-JsonPost '/api/files' @{ path = $directory; type = 'directory' }
$null = Invoke-JsonPost '/api/files' @{ path = $file; type = 'file' }
$null = Invoke-JsonPut '/api/files' @{ action = 'write'; path = $file; content = 'MiniOS web API'; append = $false }
$read = Invoke-JsonPut '/api/files' @{ action = 'read'; path = $file }
Confirm ($read.content -eq 'MiniOS web API') 'virtual file round trip'

$safe = Invoke-JsonPost '/api/deadlock/demo' @{ state = 'safe' }
$unsafe = Invoke-JsonPost '/api/deadlock/demo' @{ state = 'unsafe' }
Confirm ($safe.safe -and -not $unsafe.safe) 'safe and unsafe deadlock states'

$terminal = Invoke-JsonPost '/api/terminal/execute' @{ command = 'ps' }
Confirm ($terminal.output -match [regex]::Escape($first.name)) 'terminal shares API state'

try {
    $null = Invoke-JsonPost '/api/processes' @{ name = 'invalid'; burstTime = 0; priority = 1 }
    throw 'Invalid process was accepted.'
} catch {
    Confirm ([int]$_.Exception.Response.StatusCode -eq 400) 'invalid input returns HTTP 400'
}
try {
    $null = Invoke-WebRequest "$BaseUrl/api/health" -Headers @{ Origin = 'http://invalid.example' }
    throw 'Invalid CORS origin was accepted.'
} catch {
    Confirm ([int]$_.Exception.Response.StatusCode -eq 403) 'invalid origin returns HTTP 403'
}

$null = Invoke-RestMethod -Uri ($BaseUrl + '/api/files?path=' + [uri]::EscapeDataString($file)) -Method Delete
$null = Invoke-RestMethod -Uri ($BaseUrl + '/api/files?path=' + [uri]::EscapeDataString($directory)) -Method Delete
$null = Invoke-RestMethod -Uri "$BaseUrl/api/processes/$($first.pid)" -Method Delete
$null = Invoke-RestMethod -Uri "$BaseUrl/api/processes/$($second.pid)" -Method Delete

Write-Host "Executed $($passes.Count) web API checks; 0 failed."
$passes | ForEach-Object { Write-Host "PASS $_" }

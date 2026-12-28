$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$frontend = Join-Path $root 'frontend'
$index = Join-Path $frontend 'dist\index.html'

Push-Location $frontend
try {
    npm install
    npm run build
} finally {
    Pop-Location
}

if (-not (Test-Path -LiteralPath $index)) {
    throw "frontend build did not create dist\index.html"
}

Write-Host "Frontend build complete: $index"

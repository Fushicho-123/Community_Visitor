$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
$frontend = Join-Path $root 'frontend'
$dist = Join-Path $frontend 'dist'
$www = Join-Path $root 'www'

Push-Location $frontend
npm install
npm run build
Pop-Location

if (-not (Test-Path -LiteralPath $dist)) {
    throw "frontend build did not create dist"
}

if (Test-Path -LiteralPath $www) {
    Remove-Item -LiteralPath $www -Recurse -Force
}
Copy-Item -LiteralPath $dist -Destination $www -Recurse

Write-Host "Frontend copied to $www"

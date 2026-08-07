#!/usr/bin/env pwsh
# Build the three shared RAK3401 deployment profiles and copy artifacts to dist/
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)

$profiles = @(
  "everett-companion-rak12500",
  "david-companion-rak12501",
  "david-repeater-rak12501"
)

$commit = (git rev-parse HEAD).Trim()
$date = Get-Date -Format "yyyy-MM-dd HH:mm:ss K"
Write-Host "Building profiles at commit $commit"

foreach ($envName in $profiles) {
  Write-Host "`n=== Building $envName ===" -ForegroundColor Cyan
  & pio run -e $envName
  if ($LASTEXITCODE -ne 0) {
    throw "Build failed for $envName (exit $LASTEXITCODE)"
  }

  $src = Join-Path ".pio/build" $envName
  $dst = Join-Path "dist" $envName
  New-Item -ItemType Directory -Force -Path $dst | Out-Null

  $patterns = @("firmware.hex", "firmware.bin", "firmware.elf", "firmware.zip", "firmware.uf2")
  foreach ($pat in $patterns) {
    $files = Get-ChildItem -Path $src -Filter $pat -ErrorAction SilentlyContinue
    foreach ($f in $files) {
      Copy-Item $f.FullName -Destination (Join-Path $dst $f.Name) -Force
    }
  }

  @"
profile: $envName
git_commit: $commit
built_at: $date
pio_command: pio run -e $envName
"@ | Set-Content -Path (Join-Path $dst "BUILD_INFO.txt") -Encoding utf8

  Write-Host "Artifacts -> $dst"
}

Write-Host "`nAll profiles built." -ForegroundColor Green
Get-ChildItem dist -Recurse -File | Select-Object FullName, Length

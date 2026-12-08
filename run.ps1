$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'build.ps1')
if (-not $?) { throw 'Build did not complete.' }
& (Join-Path $PSScriptRoot 'build\Release\half_screen_demo.exe')
if ($LASTEXITCODE -ne 0) { throw 'The demo exited with an error.' }

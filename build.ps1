param([switch]$SkipTests, [switch]$NoRun)

$ErrorActionPreference = 'Stop'
$taskCmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue
$taskCmake = if ($taskCmakeCommand) { $taskCmakeCommand.Source } else { $null }
if (-not $taskCmake) {
    $taskVswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $taskVswhere) {
        $taskVsRoot = & $taskVswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($taskVsRoot) {
            $taskCandidate = Join-Path $taskVsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
            if (Test-Path -LiteralPath $taskCandidate) { $taskCmake = $taskCandidate }
        }
    }
}
if (-not $taskCmake) { throw 'CMake was not found. Install Visual Studio 2022 C++ Build Tools with CMake support.' }

Push-Location $PSScriptRoot
try {
    & $taskCmake --preset windows
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed.' }
    & $taskCmake --build --preset release --parallel 1 -- /nodeReuse:false
    if ($LASTEXITCODE -ne 0) { throw 'C++ build failed.' }
    if (-not $SkipTests) {
        $taskCtest = Join-Path (Split-Path -Parent $taskCmake) 'ctest.exe'
        & $taskCtest --preset release
        if ($LASTEXITCODE -ne 0) { throw 'Battle tests failed.' }
    }
    if (-not $NoRun) {
        $taskExecutable = Join-Path $PSScriptRoot 'build\Release\half_screen_demo.exe'
        & $taskExecutable
        if ($LASTEXITCODE -ne 0) { throw 'The demo exited with an error.' }
    }
} finally {
    Pop-Location
}

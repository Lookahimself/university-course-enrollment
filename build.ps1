# Builds build/enroll.exe and build/ds_tests.exe with g++ (C++17).
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    $winlibs = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages" -Directory -Filter 'BrechtSanders.WinLibs*' -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($winlibs) { $env:PATH = "$($winlibs.FullName)\mingw64\bin;$env:PATH" }
}
if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) { throw 'g++ not found. Install: winget install BrechtSanders.WinLibs.POSIX.UCRT' }

New-Item -ItemType Directory -Force "$root\build" | Out-Null
$flags = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-pedantic', "-I$root\engine\include")
$src = Get-ChildItem "$root\engine\src\*.cpp" | ForEach-Object FullName

& g++ @flags @src -o "$root\build\enroll.exe"
if ($LASTEXITCODE -ne 0) { throw 'engine build failed' }
& g++ @flags "$root\tests\ds_tests.cpp" -o "$root\build\ds_tests.exe"
if ($LASTEXITCODE -ne 0) { throw 'ds_tests build failed' }
Write-Host 'Built build\enroll.exe and build\ds_tests.exe'

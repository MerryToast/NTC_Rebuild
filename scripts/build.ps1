<#
.SYNOPSIS
  Builds the NTC monitor with the verified Qt 5.14.1 MinGW 7.3 64-bit kit,
  runs the offline core tests, and optionally deploys to dist\NtcMonitor.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\build.ps1
  powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Deploy
#>
param(
    [switch]$SkipTests,
    [switch]$Deploy,
    [switch]$Clean,
    [int]$Jobs = 4
)

$ErrorActionPreference = 'Stop'

# The default qmake/g++ on PATH belong to other kits; always use this pair.
$QtDir = 'C:\Qt\Qt5.14.1\5.14.1\mingw73_64'
$MinGW = 'C:\Qt\Qt5.14.1\Tools\mingw730_64'
foreach ($p in @("$QtDir\bin\qmake.exe", "$MinGW\bin\mingw32-make.exe")) {
    if (-not (Test-Path $p)) { throw "Missing toolchain component: $p" }
}
$env:PATH = "$QtDir\bin;$MinGW\bin;" + $env:PATH

$Root = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root 'build'
if ($Clean -and (Test-Path $Build)) { Remove-Item -Recurse -Force $Build }
New-Item -ItemType Directory -Force $Build | Out-Null

Push-Location $Build
try {
    & "$QtDir\bin\qmake.exe" (Join-Path $Root 'NtcMonitor.pro') -r 'CONFIG+=release' 'CONFIG-=debug_and_release' 'CONFIG-=debug_and_release_target'
    if ($LASTEXITCODE -ne 0) { throw "qmake failed ($LASTEXITCODE)" }

    & "$MinGW\bin\mingw32-make.exe" "-j$Jobs"
    if ($LASTEXITCODE -ne 0) { throw "make failed ($LASTEXITCODE)" }

    $exe = Join-Path $Build 'src\app\NtcMonitor.exe'
    $tst = Join-Path $Build 'tests\tst_core.exe'

    if (-not $SkipTests) {
        & $tst
        if ($LASTEXITCODE -ne 0) { throw "core tests failed ($LASTEXITCODE)" }

        $prevPlatform = $env:QT_QPA_PLATFORM
        $env:QT_QPA_PLATFORM = 'offscreen'
        try {
            $smoke = Start-Process -FilePath $exe -ArgumentList '--smoke-test' -Wait -PassThru -NoNewWindow
            if ($smoke.ExitCode -ne 0) { throw "GUI smoke test failed ($($smoke.ExitCode))" }
        }
        finally {
            if ($null -eq $prevPlatform) { Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue }
            else { $env:QT_QPA_PLATFORM = $prevPlatform }
        }
    }

    if ($Deploy) {
        $Dist = Join-Path $Root 'dist\NtcMonitor'
        if (Test-Path $Dist) { Remove-Item -Recurse -Force $Dist }
        New-Item -ItemType Directory -Force $Dist | Out-Null
        Copy-Item $exe $Dist
        & "$QtDir\bin\windeployqt.exe" --no-translations --no-system-d3d-compiler --no-opengl-sw --no-angle (Join-Path $Dist 'NtcMonitor.exe')
        if ($LASTEXITCODE -ne 0) { throw "windeployqt failed ($LASTEXITCODE)" }
        Write-Host "Deployed to $Dist"
    }
    Write-Host "Build OK: $exe"
}
finally {
    Pop-Location
}

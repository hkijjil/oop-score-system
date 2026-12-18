$ErrorActionPreference = 'Stop'
$env:PATH = 'C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:PATH
$env:QT_QPA_PLATFORM = 'windows'
Push-Location $PSScriptRoot
try {
    & C:\Qt\6.8.3\mingw_64\bin\qmake.exe smoke.pro 'CONFIG+=release' 'CONFIG-=debug'
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    & C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe -j4
    if ($LASTEXITCODE -ne 0) { throw 'Test build failed' }
    & ..\..\bin\qt\gui_smoke.exe (Join-Path (Split-Path $PSScriptRoot) 'screenshots')
    if ($LASTEXITCODE -ne 0) { throw 'GUI checks failed' }
} finally { Pop-Location }

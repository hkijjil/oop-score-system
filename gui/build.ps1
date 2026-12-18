$ErrorActionPreference = 'Stop'
$qtBin = 'C:\Qt\6.8.3\mingw_64\bin'
$compilerBin = 'C:\Qt\Tools\mingw1310_64\bin'
$env:PATH = "$qtBin;$compilerBin;$env:PATH"
Push-Location $PSScriptRoot
try {
    & "$qtBin\qmake.exe" score_gui.pro 'CONFIG+=release' 'CONFIG-=debug'
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    & "$compilerBin\mingw32-make.exe" -j4
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    & "$qtBin\windeployqt.exe" --release --no-translations --no-opengl-sw --compiler-runtime ..\bin\qt\score_gui.exe
    if ($LASTEXITCODE -ne 0) { throw 'Deployment failed' }
} finally { Pop-Location }

param([string]$VcpkgRoot=$env:VCPKG_ROOT)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if (!$VcpkgRoot -or !(Test-Path "$VcpkgRoot/scripts/buildsystems/vcpkg.cmake")) {
    throw 'Pass -VcpkgRoot with the path to a bootstrapped vcpkg.'
}
function Invoke-BuildStep([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE) {throw "$Program exited with code $LASTEXITCODE"}
}
Invoke-BuildStep 'cmake' @('--preset','windows','-B','build/server',
    "-DCMAKE_TOOLCHAIN_FILE=$VcpkgRoot/scripts/buildsystems/vcpkg.cmake",
    "-DVCPKG_MANIFEST_DIR=$PWD/src/service",'-DVCPKG_MANIFEST_MODE=ON','-DFLIGHT_BUILD_SERVER=ON')
Invoke-BuildStep 'cmake' @('--build','build/server','--config','Release','--parallel','4')
Invoke-BuildStep 'ctest' @('--test-dir','build/server','-C','Release','--output-on-failure','--no-tests=error')
Invoke-BuildStep 'npm.cmd' @('--prefix','web','ci','--no-fund','--no-audit')
Invoke-BuildStep 'npm.cmd' @('--prefix','web','run','build')
$dest=Join-Path $PWD 'out/Windows'
New-Item -ItemType Directory -Force -Path "$dest/www/data" | Out-Null
Invoke-BuildStep 'python' @('tools/build_db.py',"$dest/www/data/flight.sqlite")
Copy-Item -Path 'build/server/src/service/Release/*.dll','build/server/src/service/Release/flight_server.exe','build/server/Release/flight.exe','deploy/*.cmd','examples/hefei.txt' -Destination $dest
Copy-Item -Path 'web/dist/*' -Recurse -Destination "$dest/www" -Force
Copy-Item -LiteralPath 'data/world/SOURCES.md' -Destination "$dest/www/data"
Copy-Item -Path 'deploy/*.md' -Destination $dest
Invoke-BuildStep 'python' @('tools/notices.py',$dest)
Write-Host "Start $dest/Start-Web.cmd"

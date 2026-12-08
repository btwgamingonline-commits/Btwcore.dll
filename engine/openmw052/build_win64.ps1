[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Work,
    [Parameter(Mandatory)][string]$Sdk,
    [Parameter(Mandatory)][string]$CrabNet,
    [Parameter(Mandatory)][string]$Core,
    [Parameter(Mandatory)][string]$GuiResources,
    [string]$PythonRuntime
)

$ErrorActionPreference = 'Stop'
if (!$IsWindows -or !(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    throw 'Run this in an x64 Visual Studio developer PowerShell on Windows'
}
$sdkRoot = (Resolve-Path -LiteralPath $Sdk).Path
$rakNet = (Resolve-Path -LiteralPath $CrabNet).Path
$coreDll = (Resolve-Path -LiteralPath $Core).Path
$guiZip = (Resolve-Path -LiteralPath $GuiResources).Path
$toolchain = Join-Path $sdkRoot 'scripts/buildsystems/vcpkg.cmake'
$dependencies = Join-Path $sdkRoot 'installed/x64-windows'
if (!(Test-Path -LiteralPath $toolchain -PathType Leaf)) {
    throw 'Sdk must be the extracted OpenMW Win64 dependency archive'
}

$workspace = (New-Item -ItemType Directory -Path $Work).FullName
$source = Join-Path $workspace 'brutal052'
$build = Join-Path $workspace 'build'
$distribution = Join-Path $workspace 'distribution'
$coreSource = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../source')).Path
$probe = Join-Path $workspace 'core_abi_win64.exe'
$probeObject = Join-Path $workspace 'core_abi_win64.obj'
cl.exe /nologo /std:c11 /utf-8 "/I$coreSource" "/Fo:$probeObject" "/Fe:$probe" `
    (Join-Path $PSScriptRoot 'tests/core_abi_win64.c')
if ($LASTEXITCODE) { throw 'Could not compile the BTWCore ABI check' }
& $probe $coreDll
if ($LASTEXITCODE) { throw 'BTWCore.dll is incompatible with the OpenMW 0.52 host' }

python (Join-Path $PSScriptRoot 'prepare_brutal052.py') $source
if ($LASTEXITCODE) { throw 'Could not prepare the pinned OpenMW and Brutal sources' }

if (!$PythonRuntime) {
    $PythonRuntime = Join-Path $workspace 'dm-python'
    python (Join-Path $source 'tools/dm-import/package_python.py') $PythonRuntime
    if ($LASTEXITCODE) { throw 'Could not prepare the Dark Messiah importer runtime' }
}
$PythonRuntime = (Resolve-Path -LiteralPath $PythonRuntime).Path
if (!(Test-Path -LiteralPath (Join-Path $PythonRuntime 'python.exe') -PathType Leaf)) {
    throw 'The Dark Messiah importer needs a Windows Python runtime'
}

$containerSdk = Join-Path $PSScriptRoot 'container-sdk'
$containerOptions = @()
$containerTests = @()
if (Test-Path -LiteralPath (Join-Path $containerSdk 'include/btw_container.h') -PathType Leaf) {
    $containerOptions = @("-DBTW_CONTAINER_SDK_DIR=$containerSdk")
    $containerTests = @('btw052_container_probe')
}

cmake -S $source -B $build -G Ninja `
    "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DVCPKG_TARGET_TRIPLET=x64-windows `
    -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=/O1 /Ob1 /DNDEBUG' `
    "-DBTW052_ONLINE_ROOT=$PSScriptRoot" "-DBTW_CRABNET_ROOT=$rakNet" `
    "-DLuaJit_INCLUDE_DIR=$dependencies/include/luajit" "-DLuaJit_LIBRARY=$dependencies/lib/lua51.lib" `
    -DBUILD_DM_IMPORT=ON "-DBRUTAL_PYTHON_RUNTIME=$PythonRuntime" `
    -DBUILD_LAUNCHER=OFF -DBUILD_OPENCS=OFF -DBUILD_WIZARD=OFF -DBUILD_MWINIIMPORTER=OFF -DBUILD_ESSIMPORTER=OFF `
    -DBUILD_BSATOOL=OFF -DBUILD_ESMTOOL=OFF -DBUILD_NIFTEST=OFF -DBUILD_NAVMESHTOOL=OFF -DBUILD_BULLETOBJECTTOOL=OFF `
    -DOPENMW_USE_SYSTEM_BULLET=OFF -DOPENMW_USE_SYSTEM_SQLITE3=OFF -DOPENMW_USE_SYSTEM_YAML_CPP=OFF `
    -DPRECOMPILE_HEADERS_WITH_MSVC=OFF -DOPENMW_LTO_BUILD=OFF -DBUILD_TESTING=ON @containerOptions
if ($LASTEXITCODE) { throw 'Could not configure the Windows client' }

cmake --build $build --parallel 4 --target openmw brutalmorrowind-import btw052_session_probe btw052_wire_probe `
    btw052_native_pairs231 btw052_remote_motion_probe btw052_portable_config_probe btw052_morrowind_data_probe @containerTests
if ($LASTEXITCODE) { throw 'Could not build the Windows client' }
ctest --test-dir (Join-Path $build 'btw052-online') --output-on-failure
if ($LASTEXITCODE) { throw 'The Windows client failed a protocol or startup test' }
if ($containerTests) {
    ctest --test-dir $build --output-on-failure -R '^btw052_container_probe$'
    if ($LASTEXITCODE) { throw 'The Windows BTW container failed its authentication test' }
}

& (Join-Path $PSScriptRoot 'stage_win64.ps1') -Build $build -Source $source -Sdk $dependencies -Core $coreDll `
    -Output $distribution -GuiResources $guiZip
$importer = Join-Path $distribution 'update/brutalmorrowind-import.exe'
$recipe = & $importer --recipe
if ($LASTEXITCODE -or $recipe -ne '45') { throw 'The packaged Dark Messiah importer failed its recipe check' }

$archive = Join-Path $workspace 'BTW-Win64.zip'
[System.IO.Compression.ZipFile]::CreateFromDirectory($distribution, $archive)
Write-Output $archive

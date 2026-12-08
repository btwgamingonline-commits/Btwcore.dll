[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Build,
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Sdk,
    [Parameter(Mandatory)][string]$Core,
    [Parameter(Mandatory)][string]$Output,
    [string]$GuiResources
)

$ErrorActionPreference = 'Stop'
$build = (Resolve-Path -LiteralPath $Build).Path
$source = (Resolve-Path -LiteralPath $Source).Path
$sdk = (Resolve-Path -LiteralPath $Sdk).Path
$core = (Resolve-Path -LiteralPath $Core).Path
if (Test-Path -LiteralPath $Output) {
    throw "Expected a new staging directory: $Output"
}
$output = (New-Item -ItemType Directory -Path $Output).FullName
$update = Join-Path $output 'update'

# The locked source merge leaves these packaging inputs unmerged for review.
# Use the documentation from the pinned Brutal release in this package.
git -C $source restore --source=brutal-044 --worktree -- README.md CHANGELOG.md
if ($LASTEXITCODE) { throw 'Could not stage the pinned Brutal release documentation' }

# CMake resolves the actual runtime dependency closure and OSG plugins.
# In the pinned SDK MyGUI's release binary has its own bin directory.
Copy-Item -Path "$sdk/bin/*.dll" -Destination $build
Copy-Item -LiteralPath "$sdk/bin/Release/MyGUIEngine.dll" -Destination $build
foreach ($directory in 'iconengines', 'imageformats', 'platforms', 'styles') {
    # The engine-only build has no Qt executables, but OpenMW's install list
    # still names these optional plugin directories.
    New-Item -ItemType Directory -Force -Path (Join-Path $build $directory) | Out-Null
}
cmake --install $build --config Release --prefix $update
if ($LASTEXITCODE) { throw 'Could not install the Win64 engine and runtime dependencies' }

# Keep bundled defaults apart from the user's configuration inside the portable directory.
$config = (New-Item -ItemType Directory -Path (Join-Path $update 'config') -Force).FullName
Move-Item -LiteralPath (Join-Path $update 'openmw.cfg') -Destination (Join-Path $config 'openmw-default.cfg')
Move-Item -LiteralPath (Join-Path $update 'defaults.bin') -Destination $config
if (Test-Path -LiteralPath (Join-Path $update 'gamecontrollerdb.txt') -PathType Leaf) {
    Move-Item -LiteralPath (Join-Path $update 'gamecontrollerdb.txt') -Destination $config
}
Copy-Item -LiteralPath $core -Destination (Join-Path $update 'BTWCore.dll')

# Installed BTW containers use resources/version as the legacy TES3MP profile.
# OpenMW checks its own resource revision using the dedicated filename.
Move-Item -LiteralPath (Join-Path $update 'resources/version') -Destination (Join-Path $update 'resources/openmw-version')

if ($GuiResources) {
    $archive = (Resolve-Path -LiteralPath $GuiResources).Path
    python (Join-Path $PSScriptRoot 'tools/stage_btw_gui.py') $archive `
        (Join-Path $update 'resources/btw-assets') --profile-dir $config
    if ($LASTEXITCODE) { throw 'Could not stage the BTW GUI and server defaults' }
}

$exe = Join-Path $update 'BTWmp-ClassicGrid.exe'
foreach ($name in 'BTWmp-ClassicGrid.exe', 'BTWCore.dll', 'config/defaults.bin', 'config/openmw-default.cfg', 'resources/openmw-version',
    'resources/vfs-mw/builtin.omwscripts', 'resources/vfs-mw/scripts/omw/esmfallbacks.lua',
    'resources/vfs/mygui/btw052_settings_window.layout') {
    if (!(Test-Path -LiteralPath (Join-Path $update $name) -PathType Leaf)) {
        throw "Missing required Windows update file: $name"
    }
}
$morrowindScripts = Join-Path $update 'resources/vfs-mw/builtin.omwscripts'
if (!(Select-String -LiteralPath $morrowindScripts -Quiet -SimpleMatch 'LOAD: scripts/omw/esmfallbacks.lua')) {
    throw 'The packaged Morrowind script list is missing the attribute loader'
}
$settingsLayout = Join-Path $update 'resources/vfs/mygui/btw052_settings_window.layout'
$layout = [xml](Get-Content -LiteralPath $settingsLayout -Raw)
foreach ($control in 'WindowModeList', 'VSyncModeList', 'ScriptBox', 'ScriptAdapter') {
    if (!$layout.SelectSingleNode("//Widget[@name='$control']")) {
        throw "The packaged OpenMW 0.52 settings layout is missing $control"
    }
}

$stdout = Join-Path $output 'engine-version.txt'
$stderr = Join-Path $output 'engine-version-error.txt'
$process = Start-Process $exe --version -WorkingDirectory $update -NoNewWindow -PassThru -Wait `
    -RedirectStandardOutput $stdout -RedirectStandardError $stderr
Get-Content $stdout, $stderr
if ($process.ExitCode -ne 0 -or -not (Select-String -LiteralPath $stdout -Quiet -SimpleMatch 'Brutal Morrowind 0.4.4 (OpenMW 0.52.0)')) {
    throw 'The staged OpenMW 0.52 executable did not pass its version check'
}

Get-ChildItem -LiteralPath $update -File -Recurse | Sort-Object FullName | ForEach-Object {
    $hash = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $relative = [System.IO.Path]::GetRelativePath($update, $_.FullName).Replace('\', '/')
    "$hash  $relative"
} | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding utf8NoBOM

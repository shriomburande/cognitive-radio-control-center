# Creates a portable Release folder from an already-built application.
# Run from a regular PowerShell. No administrator rights are required.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)]
    [string]$ExePath,
    [string]$QtBin = 'C:\Qt\6.12.1\mingw_64\bin',
    [string]$CompilerBin = 'C:\Qt\Tools\mingw1510_64\bin',
    [string]$OutputDir = "$env:USERPROFILE\Documents\CognitiveRadio_Release"
)
$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $ExePath -PathType Leaf)) {
    throw "EXE not found. Build your project in Release and specify its actual full path."
}
$exe = (Resolve-Path -LiteralPath $ExePath).Path
if ([IO.Path]::GetExtension($exe) -ine '.exe') { throw "ExePath must point to a Windows executable." }
if (-not (Test-Path -LiteralPath $QtBin -PathType Container)) {
    throw "QtBin not found: $QtBin. Use your selected Qt MinGW kit's bin folder."
}
if (-not (Test-Path -LiteralPath $CompilerBin -PathType Container)) {
    throw "CompilerBin not found: $CompilerBin. Use the actual MinGW compiler bin folder."
}
if (-not (Test-Path -LiteralPath (Join-Path $CompilerBin 'g++.exe') -PathType Leaf)) {
    throw "CompilerBin does not contain g++.exe."
}
$deploy = Join-Path $QtBin 'windeployqt.exe'
if (-not (Test-Path -LiteralPath $deploy -PathType Leaf)) {
    throw "windeployqt.exe not found: $deploy"
}
$out = [IO.Path]::GetFullPath($OutputDir)
if (Test-Path -LiteralPath $out) {
    if (-not (Test-Path -LiteralPath $out -PathType Container)) { throw "Output path is a file." }
    if (@(Get-ChildItem -LiteralPath $out -Force).Count -gt 0) {
        throw "Output folder is not empty; choose a NEW folder. No existing files will be overwritten."
    }
} else {
    New-Item -ItemType Directory -Path $out | Out-Null
}
$target = Join-Path $out ([IO.Path]::GetFileName($exe))
Copy-Item -LiteralPath $exe -Destination $target

$oldPath = $env:PATH
$oldQtDir = $env:QTDIR
try {
    $env:PATH = "$QtBin;$CompilerBin;$oldPath"
    $env:QTDIR = Split-Path -Parent $QtBin
    # Use release Qt DLLs and compiler runtime matching the built kit.
    & $deploy --release --compiler-runtime --dir $out $target
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed ($LASTEXITCODE); inspect its output."
    }
} finally {
    $env:PATH = $oldPath
    $env:QTDIR = $oldQtDir
}

# The deployed project depends on Widgets, Charts, SQL, SerialPort, Windows
# platform plugin and SQLite driver. windeployqt uses the executable imports
# to copy dependencies. Verify mandatory paths explicitly.
$required = @(
    'Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll','Qt6Charts.dll',
    'Qt6Sql.dll','Qt6SerialPort.dll','platforms\qwindows.dll',
    'sqldrivers\qsqlite.dll','libstdc++-6.dll','libwinpthread-1.dll'
)
$missing = @($required | Where-Object {
    -not (Test-Path -LiteralPath (Join-Path $out $_) -PathType Leaf)
})
# MinGW x64 GCC SEH runtime is normally copied by windeployqt.
$gccRuntime = @(Get-ChildItem -LiteralPath $out -Filter 'libgcc_s_*.dll' -File)
if ($gccRuntime.Count -eq 0) { $missing += 'libgcc_s_*.dll' }
if ($missing.Count -gt 0) {
    throw "Deployment incomplete. Missing: $($missing -join ', '). Do not distribute this folder yet."
}
@'
Cognitive Radio Control Center - Release package
Run the EXE in this folder. Keep all DLLs and plugin subfolders beside it.
No physical ESP32 is required for simulation. Hardware mode needs two compatible
Step 9 firmware boards and their working USB serial drivers.
Reports use a local writable application-data path, not this release folder.
Hardware mode uses fixed channel 1 and is not physical adaptive hopping.
Validate this package on a clean Windows machine without Qt installed.
No user database or chat history has been copied by this script.
'@ | Set-Content -LiteralPath (Join-Path $out 'README_RUN.txt') -Encoding UTF8

Write-Host "Deployment files verified: $out" -ForegroundColor Green
Write-Host "Launch: $target"
Write-Host "Still required: launch test on clean Windows and functional regression checks."

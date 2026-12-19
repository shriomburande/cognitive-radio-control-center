# Copies the completed Qt source files from your original laptop project into
# this separate repository folder. It never copies builds, DLLs, DBs or logs.
[CmdletBinding()]
param(
    [string]$SourceDir = "$env:USERPROFILE\Documents\cognativeRadio"
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $SourceDir -PathType Container)) {
    throw "Source folder not found: $SourceDir. Supply -SourceDir with the actual Qt source folder."
}
$source = (Resolve-Path -LiteralPath $SourceDir).Path
$destination = (Resolve-Path -LiteralPath (Split-Path -Parent $PSScriptRoot)).Path
if ($source -ieq $destination) {
    throw "Use a separate repository folder, not your original Qt project."
}
$manifest = Join-Path $PSScriptRoot 'desktop-source-files.txt'
$files = @(Get-Content -LiteralPath $manifest | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$missing = @($files | Where-Object { -not (Test-Path -LiteralPath (Join-Path $source $_) -PathType Leaf) })
if ($missing.Count -gt 0) {
    throw "Missing required desktop source files: $($missing -join ', '). Check your working project before importing."
}
# Preflight all conflicts before writing anything. Preserve local changes.
foreach ($name in $files) {
    if ([IO.Path]::GetFileName($name) -cne $name) { throw "Invalid manifest filename: $name" }
    $from = Join-Path $source $name
    $to = Join-Path $destination $name
    if (Test-Path -LiteralPath $to) {
        if (-not (Test-Path -LiteralPath $to -PathType Leaf)) { throw "Destination is not a file: $to" }
        if ((Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -ne
            (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash) {
            throw "A different local file already exists: $to. Back up and resolve the conflict manually."
        }
    }
}
$cmake = Get-Content -LiteralPath (Join-Path $source 'CMakeLists.txt') -Raw
if ($cmake -match '(?m)^\s*validationmetrics_test\.cpp\b') {
    throw "Standalone validationmetrics_test.cpp appears in your GUI CMake target. Remove that entry as in Step 10."
}
foreach ($name in $files) {
    $from = Join-Path $source $name
    $to = Join-Path $destination $name
    if (-not (Test-Path -LiteralPath $to)) { Copy-Item -LiteralPath $from -Destination $to }
    if ((Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash) {
        throw "Copy verification failed: $name"
    }
}
# Extra root sources are deliberately not copied; review custom changes.
$extra = @(Get-ChildItem -LiteralPath $source -File | Where-Object {
    $_.Extension -in '.cpp','.cc','.cxx','.h','.hpp','.ui','.qrc','.rc' -and
    $_.Name -notin $files
})
if ($extra.Count -gt 0) {
    Write-Warning "Additional root source files were NOT copied. Review whether CMake needs them:"
    $extra | ForEach-Object { Write-Host ("  " + $_.Name) }
}
Write-Host "Imported/verified $($files.Count) source files from $source" -ForegroundColor Green
Write-Host "Repository folder: $destination"
Write-Host "Next: build this copied project, review its source and add any custom resources before committing."

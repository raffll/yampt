$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$outDir = Join-Path $repoRoot "x64\Release"
$version = & "$PSScriptRoot\get_version.ps1"
$buildDir = Join-Path $repoRoot "build"
$packDir = Join-Path $buildDir "yampt_$version"
$zipName = Join-Path $buildDir "yampt_$version.7z"
$sevenZip = Join-Path $repoRoot "external\7za.exe"

if (!(Test-Path $sevenZip)) {
    Write-Error "7za.exe not found at: $sevenZip"
    exit 1
}

# Qt plugin folders loaded at runtime: platforms (windows platform), tls (HTTPS backend for web translation)
$qtPlugins = @("platforms", "tls")
foreach ($plugin in $qtPlugins) {
    $pluginSrc = Join-Path $outDir $plugin
    if (!(Test-Path (Join-Path $pluginSrc "*.dll"))) {
        Write-Error "Required Qt plugin folder '$plugin' (with DLLs) not found in: $outDir"
        exit 1
    }
}
& "$PSScriptRoot\stamp_version.ps1"

if (!(Test-Path $buildDir)) { New-Item -ItemType Directory -Force $buildDir | Out-Null }
if (Test-Path $packDir) { Remove-Item -Recurse -Force $packDir }
if (Test-Path $zipName) { Remove-Item -Force $zipName }

New-Item -ItemType Directory -Force $packDir | Out-Null

Copy-Item (Join-Path $outDir "yampt.exe") $packDir
Copy-Item (Join-Path $outDir "yTranslator.exe") $packDir
Copy-Item (Join-Path $outDir "yEditor.exe") $packDir
Copy-Item (Join-Path $outDir "*.dll") $packDir
Copy-Item $sevenZip $packDir

$dictSrc = Join-Path $outDir "dictionaries"
if (Test-Path $dictSrc) {
    Copy-Item -Recurse $dictSrc (Join-Path $packDir "dictionaries")
}

foreach ($plugin in $qtPlugins) {
    $pluginDst = Join-Path $packDir $plugin
    New-Item -ItemType Directory -Force $pluginDst | Out-Null
    Copy-Item (Join-Path (Join-Path $outDir $plugin) "*.dll") $pluginDst
}

$provSrc = Join-Path $outDir "providers"
if (Test-Path $provSrc) {
    Copy-Item -Recurse $provSrc (Join-Path $packDir "providers")
}

$langSrc = Join-Path $outDir "languages.json"
if (Test-Path $langSrc) {
    Copy-Item $langSrc $packDir
}

$docsDst = Join-Path $packDir "docs"
New-Item -ItemType Directory -Force $docsDst | Out-Null
Copy-Item (Join-Path $repoRoot "README.md") $docsDst
Copy-Item (Join-Path $repoRoot "CHANGELOG.md") $docsDst
$docsSrc = Join-Path $repoRoot "docs\user"
if (Test-Path $docsSrc) {
    Get-ChildItem (Join-Path $docsSrc "*") -File -Exclude "AUDIT.md" | Copy-Item -Destination $docsDst
}

Push-Location $buildDir
& $sevenZip a -t7z -mx=9 $zipName "yampt_$version"
Pop-Location

Write-Host "Created $zipName (version $version)"

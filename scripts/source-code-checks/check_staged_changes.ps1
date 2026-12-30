# Pre-commit check on the staged diff, plus a check of doc links.
# Usage: powershell -File check_staged_changes.ps1 [-RepoRoot <folder>]
# Exit 0: nothing found. Exit 1: problems printed, one per line.
# Override (set by the user only, never by an agent): YAMPT_ALLOW_DELETIONS=1
# skips the staged-diff rules. The doc link check and the absolute path rule always run.
param([string]$RepoRoot = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent))
$ErrorActionPreference = "Stop"
$lossExtensions = @(".md", ".py", ".ps1", ".hpp", ".cpp")
$lossMinLines = 40
# Paths that docs name but that are not tracked: planned, created at run time, or outside this repo.
$plannedPaths = @(
    "scripts/local_paths.json",
    ".kiro/audits",
    "scripts/R3CoreLua/data.lua",
    "scripts/translation-model/finetune_tmp"
)
$problems = @()

function Invoke-Git {
    $out = & git -C $RepoRoot @args
    if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') failed in $RepoRoot" }
    return $out
}

# True when git knows the object (for example ":path" in the index, "HEAD:path" in the last commit).
function Test-GitObject([string]$spec) {
    $saved = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & git -C $RepoRoot cat-file -e $spec 2>$null
    $found = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $saved
    return $found
}

function Get-StagedChanges {
    # numstat -z: "added<TAB>deleted<TAB>path<NUL>", a rename is "added<TAB>deleted<TAB><NUL>old<NUL>new<NUL>"
    $raw = (& git -C $RepoRoot diff --cached --numstat -M -z) -join ""
    if ($LASTEXITCODE -ne 0) { throw "git diff --cached failed in $RepoRoot" }
    $parts = $raw -split "`0"
    $i = 0
    while ($i -lt $parts.Count) {
        if ($parts[$i] -eq "") { $i++; continue }
        $f = $parts[$i] -split "`t", 3
        $item = [pscustomobject]@{
            Added = $f[0]; Deleted = $f[1]; Path = $f[2]; OldPath = $null; Renamed = $false
        }
        if ($f[2] -eq "") {
            $item.OldPath = $parts[$i + 1]
            $item.Path = $parts[$i + 2]
            $item.Renamed = $true
            $i += 3
        } else {
            $i++
        }
        $item
    }
}

if ($env:YAMPT_ALLOW_DELETIONS -eq "1") {
    Write-Host "YAMPT_ALLOW_DELETIONS=1: staged-diff rules skipped."
} else {
    foreach ($c in @(Get-StagedChanges)) {
        $path = $c.Path
        $binary = ($c.Added -eq "-")
        $added = if ($binary) { 0 } else { [int]$c.Added }
        $deleted = if ($binary) { 0 } else { [int]$c.Deleted }
        if (Test-GitObject ":$path") {
            $size = [int64](Invoke-Git cat-file -s ":$path")
            if ($size -eq 0) {
                $before = if ($c.Renamed) { $c.OldPath } else { $path }
                if (Test-GitObject "HEAD:$before") {
                    $problems += "${path}: tracked file shrinks to 0 bytes"
                } else {
                    $problems += "${path}: added as an empty file"
                }
                continue
            }
        }
        if (-not $binary -and $lossExtensions -contains [IO.Path]::GetExtension($path).ToLower() `
                -and $deleted -gt $lossMinLines -and $deleted -gt 2 * $added) {
            $problems += "${path}: loses $deleted lines and adds only $added"
        }
        if ($c.Renamed -and ($added -gt 0 -or $deleted -gt 0)) {
            $problems += "$($c.OldPath) => ${path}: rename changes content (+$added -$deleted); commit the rename separately"
        }
    }
}

# Absolute path rule (not covered by YAMPT_ALLOW_DELETIONS): no staged added line may hold a drive-letter
# path or an MSYS-style drive path, and a staged .md file under .kiro/ or docs/ or in the repo root may hold none.
# Existing lines are not flagged, only added ones.
$absolutePathPattern = '(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?<![\w.\-/])/[A-Za-z]/(?=[\w.\-])'
$docScopePattern = '^(\.kiro/|docs/|[^/]+\.md$)'
$stagedFiles = @(Invoke-Git diff --cached --name-only --diff-filter=ACMR)
$docFiles = @($stagedFiles | Where-Object { $_ -match '\.md$' -and $_ -match $docScopePattern })
foreach ($md in $docFiles) {
    $content = (& git -C $RepoRoot show ":$md") -join "`n"
    if ($content -match $absolutePathPattern) {
        $problems += "${md}: holds an absolute path; docs and steering must be free of them (use a relative path or a placeholder)"
    }
}
$currentFile = $null
foreach ($line in @(Invoke-Git diff --cached -U0 -M --no-color --diff-filter=ACMR)) {
    if ($line -like '+++ *') {
        $currentFile = ($line.Substring(4) -replace '^b/', '').Trim('"')
    } elseif ($line.StartsWith('+') -and $currentFile -and $docFiles -notcontains $currentFile -and $line -match $absolutePathPattern) {
        $problems += "${currentFile}: adds an absolute path (new absolute paths are not allowed)"
    }
}# Test name check: runs when test sources are staged (not covered by YAMPT_ALLOW_DELETIONS).
$stagedTests = @(Invoke-Git diff --cached --name-only | Where-Object { $_ -match '^(yampt\.tests|yampt\.gui\.tests)/source/.+\.cpp$' })
if ($stagedTests.Count -gt 0) {
    $savedPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $nameReport = @(& py (Join-Path $RepoRoot "scripts/source-code-checks/check_test_names.py") 2>&1 | ForEach-Object { "$_" })
    $nameExit = $LASTEXITCODE
    $ErrorActionPreference = $savedPreference
    if ($nameExit -ne 0) {
        $problems += "test names: " + $nameReport[0]
        $problems += @($nameReport | Where-Object { $_ -match '<-' } | Select-Object -First 15 | ForEach-Object { "test name: $_" })
    }
}
# Source checks: each runs when a file it reads is staged (not covered by YAMPT_ALLOW_DELETIONS).
function Invoke-SourceCheck([string]$scriptName, [string]$stagedPattern, [string[]]$scriptArguments = @()) {
    $staged = @(Invoke-Git diff --cached --name-only | Where-Object { $_ -match $stagedPattern })
    if ($staged.Count -eq 0) { return }
    $savedPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $report = @(& py (Join-Path $RepoRoot "scripts/source-code-checks/$scriptName") @scriptArguments 2>&1 | ForEach-Object { "$_" })
    $exitCode = $LASTEXITCODE
    $ErrorActionPreference = $savedPreference
    if ($exitCode -eq 0) { return }
    $script:problems += @($report | Where-Object { $_ -match '\S' } | Select-Object -First 15 | ForEach-Object { "${scriptName}: $_" })
}
Invoke-SourceCheck "check_changelog_format.py" '^CHANGELOG\.md$'
Invoke-SourceCheck "check_test_sources_listed.py" '^yampt\.tests/(source/.+\.cpp|yampt\.tests\.vcxproj)$'
Invoke-SourceCheck "check_vcxproj_filters.py" '^yampt\.[^/]+/.+\.(vcxproj|vcxproj\.filters|cpp|hpp)$'
# Code-style limits (code-style.md): new and changed lines of staged C++ files only.
foreach ($limitCheck in "check_file_length.py", "check_function_length.py", "check_nesting_depth.py", "check_argument_count.py", "check_name_length.py") {
    Invoke-SourceCheck $limitCheck '\.(cpp|hpp|h|cc|cxx|hh)$' @("--repo-root", $RepoRoot)
}
# Doc link check: every .kiro/, docs/, scripts/ path named in a tracked .md file exists.
$linkPattern = '(?<![\w/.\-])(?:\.kiro|docs|scripts)/[A-Za-z0-9_./\-*<>\[\]]*'
foreach ($md in @(Invoke-Git ls-files "*.md")) {
    $file = Join-Path $RepoRoot $md
    if (-not (Test-Path -LiteralPath $file)) { continue }
    $text = (Get-Content -LiteralPath $file -Raw) -replace "\\", "/"
    if (-not $text) { continue }
    foreach ($m in [regex]::Matches($text, $linkPattern)) {
        if ($m.Value -match '[*<>\[\]]') { continue }   # a pattern or placeholder, not a path
        $target = $m.Value.TrimEnd("/", ".", "-")
        if ($plannedPaths -contains $target) { continue }
        if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot $target))) {
            $problems += "${md}: names '$target', which does not exist"
        }
    }
}

if ($problems.Count -gt 0) {
    $problems | Sort-Object -Unique | ForEach-Object { Write-Host "[error] $_" }
    Write-Host "check_staged_changes: $($problems.Count) problem(s). Fix them, or ask the user to set YAMPT_ALLOW_DELETIONS=1 for the staged-diff rules."
    exit 1
}
Write-Host "check_staged_changes: ok"
exit 0

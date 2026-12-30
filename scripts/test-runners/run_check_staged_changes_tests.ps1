# Tests for scripts/source-code-checks/check_staged_changes.ps1.
# Usage: powershell -File run_check_staged_changes_tests.ps1
# Builds a throwaway git repo under .agents/tmp (git-ignored), stages one change per case,
# runs the check against it and compares exit code and message. Needs only git and PowerShell.
# Exit 0: all cases pass. Exit 1: a case failed.
$ErrorActionPreference = "Stop"
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$check = Join-Path $repoRoot "scripts\source-code-checks\check_staged_changes.ps1"
$tempRoot = Join-Path $repoRoot ".agents\tmp"
$work = Join-Path $tempRoot "check-staged-changes-tests-$PID"

& git -C $repoRoot check-ignore -q ".agents/tmp/x"
if ($LASTEXITCODE -ne 0) {
    Write-Host "[error] .agents/tmp is not git-ignored; refusing to create a test repo there" -ForegroundColor Red
    exit 1
}
# A git hook or caller may point git at another repository.
foreach ($name in "GIT_DIR", "GIT_INDEX_FILE", "GIT_WORK_TREE") { Remove-Item "Env:$name" -ErrorAction SilentlyContinue }
$savedOverride = $env:YAMPT_ALLOW_DELETIONS
$env:YAMPT_ALLOW_DELETIONS = $null

function Write-Lines([string]$relative, [int]$count) {
    $full = Join-Path $work $relative
    New-Item -ItemType Directory -Force -Path (Split-Path $full -Parent) | Out-Null
    $text = if ($count -gt 0) { ((1..$count | ForEach-Object { "line $_" }) -join "`n") + "`n" } else { "" }
    [IO.File]::WriteAllText($full, $text, (New-Object Text.UTF8Encoding $false))
}

function Invoke-WorkGit {
    $ErrorActionPreference = "Continue"
    & git -C $work @args 2>&1 | Out-Null
    $ErrorActionPreference = "Stop"
    if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') failed in the test repo" }
}

$failures = 0
function Test-Case([string]$name, [scriptblock]$arrange, [int]$expectExit, [string]$expectText, [string]$override = $null) {
    Invoke-WorkGit reset --hard -q base
    Invoke-WorkGit clean -fdq
    & $arrange
    Invoke-WorkGit add -A
    $env:YAMPT_ALLOW_DELETIONS = $override
    $ErrorActionPreference = "Continue"
    $out = (& powershell -NoProfile -File $check -RepoRoot $work 2>&1 | Out-String)
    $exit = $LASTEXITCODE
    $ErrorActionPreference = "Stop"
    $env:YAMPT_ALLOW_DELETIONS = $null
    $ok = ($exit -eq $expectExit) -and ($out -match [regex]::Escape($expectText))
    if ($ok) {
        Write-Host "PASS  $name"
    } else {
        $script:failures++
        Write-Host "FAIL  $name (exit $exit, expected $expectExit, wanted text '$expectText')" -ForegroundColor Red
        Write-Host $out
    }
}

try {
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    Invoke-WorkGit init -q
    Invoke-WorkGit config user.name "check tests"
    Invoke-WorkGit config user.email "check-tests@example.invalid"
    Invoke-WorkGit config core.autocrlf false
    Invoke-WorkGit config commit.gpgsign false
    Write-Lines "big.md" 100
    Write-Lines "big.txt" 100
    Write-Lines "tracked.md" 3
    Write-Lines "keep.py" 5
    Write-Lines "old_name.md" 20
    Write-Lines "docs/exists.md" 2
    # Absolute paths are built at run time so that this script holds no literal one.
    $absPath = ([string][char]67) + ":" + [char]92 + "Some" + [char]92 + "folder"
    [IO.File]::WriteAllText((Join-Path $work "old.cpp"), "int a;`n// $absPath`nint b;`n")
    Invoke-WorkGit add -A
    Invoke-WorkGit commit -q -m base
    Invoke-WorkGit tag base

    Test-Case "nothing staged passes" { } 0 "ok"
    Test-Case "normal change passes" { Write-Lines "keep.py" 9 } 0 "ok"
    Test-Case "new empty file fails" { Write-Lines "empty.txt" 0 } 1 "empty.txt: added as an empty file"
    Test-Case "tracked file shrinking to 0 fails" { Write-Lines "tracked.md" 0 } 1 "tracked.md: tracked file shrinks to 0"
    Test-Case "md losing 70 lines fails" { Write-Lines "big.md" 30 } 1 "big.md: loses 70 lines and adds only"
    Test-Case "deleting a 100-line md fails" { Remove-Item (Join-Path $work "big.md") } 1 "big.md: loses 100 lines"
    Test-Case "txt losing lines passes (extension not covered)" { Write-Lines "big.txt" 30 } 0 "ok"
    Test-Case "rewrite with as many additions as deletions passes" {
        [IO.File]::WriteAllText((Join-Path $work "big.md"), ((1..100 | ForEach-Object { "new $_" }) -join "`n") + "`n")
    } 0 "ok"
    Test-Case "pure rename passes" { Invoke-WorkGit mv old_name.md new_name.md } 0 "ok"
    Test-Case "rename with changed content fails" {
        Invoke-WorkGit mv old_name.md new_name.md
        Write-Lines "new_name.md" 22
    } 1 "rename changes content"
    Test-Case "override lets a large loss pass" { Write-Lines "big.md" 30 } 0 "skipped" "1"
    Test-Case "override does not skip the link check" {
        [IO.File]::WriteAllText((Join-Path $work "note.md"), "see docs/missing.md`n")
    } 1 "names 'docs/missing.md'" "1"
    Test-Case "doc link to a missing path fails" {
        [IO.File]::WriteAllText((Join-Path $work "note.md"), "see docs/missing.md`n")
    } 1 "note.md: names 'docs/missing.md'"
    Test-Case "doc link to an existing path passes" {
        [IO.File]::WriteAllText((Join-Path $work "note.md"), "see docs/exists.md`n")
    } 0 "ok"
    Test-Case "added absolute path in a cpp fails" {
        [IO.File]::WriteAllText((Join-Path $work "new.cpp"), "const char* p = `"$absPath`";`n")
    } 1 "new.cpp: adds an absolute path"
    Test-Case "added absolute path in a cpp fails despite the override" {
        [IO.File]::WriteAllText((Join-Path $work "new.cpp"), "const char* p = `"$absPath`";`n")
    } 1 "new.cpp: adds an absolute path" "1"
    Test-Case "unchanged existing absolute path in a cpp passes" {
        [IO.File]::WriteAllText((Join-Path $work "old.cpp"), "int a;`n// $absPath`nint c;`n")
    } 0 "ok"
    Test-Case "absolute path in a md fails" {
        [IO.File]::WriteAllText((Join-Path $work "docs/exists.md"), "run in $absPath`n")
    } 1 "docs/exists.md: holds an absolute path"
    Test-Case "relative path passes" {
        [IO.File]::WriteAllText((Join-Path $work "new.cpp"), "const char* p = `"..\\folder\\x`";`n")
        [IO.File]::WriteAllText((Join-Path $work "note.md"), "see docs/exists.md and ..\..\vcpkg_installed`n")
    } 0 "ok"} finally {
    $env:YAMPT_ALLOW_DELETIONS = $savedOverride
    $resolvedWork = [IO.Path]::GetFullPath($work)
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot) + "\"
    if ((Test-Path -LiteralPath $work) -and $resolvedWork.StartsWith($resolvedTemp, [StringComparison]::OrdinalIgnoreCase)) {
        Remove-Item -LiteralPath $work -Recurse -Force
    }
}
if ($failures -gt 0) {
    Write-Host "$failures case(s) failed" -ForegroundColor Red
    exit 1
}
Write-Host "all cases passed"
exit 0

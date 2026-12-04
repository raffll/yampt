"""Find .clang-format option values that leave the committed sources unchanged.

Formats the HEAD version of every tracked .cpp/.hpp with candidate option
overrides (on top of the committed .clang-format) and counts the files and
lines clang-format would change. Writes %TEMP%/clang_format_probe.txt.

Usage:
  py scripts/build/clang_format_probe.py [sample size]
"""
import difflib
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLANG = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang-format.exe"
CANDIDATES = {
    "committed (ShortBlocks Always)": {},
    "ShortBlocks Never": {"AllowShortBlocksOnASingleLine": "Never"},
    "Never + lambdas None": {"AllowShortBlocksOnASingleLine": "Never", "AllowShortLambdasOnASingleLine": "None"},
    "Never + lambdas Inline": {"AllowShortBlocksOnASingleLine": "Never", "AllowShortLambdasOnASingleLine": "Inline"},
    "Never + lambdas Empty": {"AllowShortBlocksOnASingleLine": "Never", "AllowShortLambdasOnASingleLine": "Empty"},
    "Always + lambdas None": {"AllowShortLambdasOnASingleLine": "None"},
    "Always + lambdas Inline": {"AllowShortLambdasOnASingleLine": "Inline"},
    "Never + LambdaBodyIndentation Signature": {"AllowShortBlocksOnASingleLine": "Never",
                                                "LambdaBodyIndentation": "Signature"},
}


def git(*args):
    return subprocess.run(["git", "-C", ROOT, *args], capture_output=True).stdout


def main():
    files = [f for f in git("ls-files", "*.cpp", "*.hpp").decode().split()
             if not f.startswith(("external/", "vcpkg_installed/"))]
    if len(sys.argv) > 1:
        files = files[:int(sys.argv[1])]
    base = git("show", "HEAD:.clang-format").decode("utf-8")
    originals = {f: git("show", f"HEAD:{f}").replace(b"\r\n", b"\n") for f in files}
    lines = []
    for name, overrides in CANDIDATES.items():
        cfg = base
        for key, value in overrides.items():
            cfg, n = re.subn(rf"(?m)^{key}: .*$", f"{key}: {value}", cfg)
            if n != 1:
                raise SystemExit(f"{key} not found in .clang-format")
        changed_files, changed_lines = 0, 0
        with tempfile.TemporaryDirectory() as tmp:
            with open(os.path.join(tmp, ".clang-format"), "w", encoding="utf-8") as handle:
                handle.write(cfg)
            for f in files:
                src = os.path.join(tmp, os.path.basename(f))
                with open(src, "wb") as handle:
                    handle.write(originals[f])
                out = subprocess.run([CLANG, "-style=file", src], capture_output=True, cwd=tmp).stdout
                out = out.replace(b"\r\n", b"\n")
                os.remove(src)
                if out != originals[f]:
                    changed_files += 1
                    diff = difflib.unified_diff(originals[f].decode("utf-8", "replace").split("\n"),
                                                out.decode("utf-8", "replace").split("\n"), lineterm="", n=0)
                    changed_lines += sum(1 for d in diff if d[:1] in "+-" and d[:3] not in ("+++", "---"))
        lines.append(f"{name}: {changed_files} files, {changed_lines} changed lines")
    report = os.path.join(tempfile.gettempdir(), "clang_format_probe.txt")
    with open(report, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    print(report)


if __name__ == "__main__":
    main()

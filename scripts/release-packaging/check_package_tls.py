"""Check that a packed release can load the Qt TLS plugin and make an HTTPS request.

Compiles scripts/release-packaging/tls_probe/tls_probe.cpp against the repo's Qt
(Release, vcpkg_installed), copies the probe into the package folder next to the
packaged Qt DLLs, and runs it there. Then repeats with the tls folder hidden to
prove the check fails without the plugin.

Usage:
  py scripts/release-packaging/check_package_tls.py PACKAGE_DIR [--url URL] [--backend schannel|openssl]

Exit code 0 when the packaged tls folder is present, a backend is available, the
HTTPS request gets an HTTP response (any status; TLS handshake done) and the run without the tls folder reports no backend.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
vcvars_path = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
qt_root = os.path.join(repo_root, "vcpkg_installed", "x64-windows", "x64-windows")
probe_source = os.path.join(repo_root, "scripts", "release-packaging", "tls_probe", "tls_probe.cpp")


def compile_probe(work_dir):
    includes = [os.path.join(qt_root, "include", "Qt6", name) for name in ("", "QtCore", "QtNetwork")]
    include_flags = " ".join('/I"%s"' % path.rstrip("\\") for path in includes)
    probe_exe = os.path.join(work_dir, "tls_probe.exe")
    command = ('call "%s" >nul && cl /nologo /std:c++20 /EHsc /MD /Zc:__cplusplus %s /Fo"%s\\\\" /Fe"%s" "%s" '
               '/link /LIBPATH:"%s" Qt6Core.lib Qt6Network.lib') % (
        vcvars_path, include_flags, work_dir, probe_exe, probe_source, os.path.join(qt_root, "lib"))
    result = subprocess.run(command, shell=True, capture_output=True, text=True)
    if result.returncode != 0 or not os.path.exists(probe_exe):
        print(result.stdout + result.stderr)
        sys.exit("probe compile failed")
    return probe_exe


def run_probe(package_dir, probe_exe, url, backend=None):
    target = os.path.join(package_dir, "tls_probe.exe")
    shutil.copy2(probe_exe, target)
    try:
        result = subprocess.run([target, url] + ([backend] if backend else []), cwd=package_dir, capture_output=True, text=True, timeout=60)
    finally:
        os.remove(target)
    print(result.stdout + result.stderr)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("package_dir")
    parser.add_argument("--url", default="https://translate.googleapis.com/translate_a/single?client=gtx&sl=en&tl=de&dt=t&q=hello")
    parser.add_argument("--backend", default=None)
    arguments = parser.parse_args()
    package_dir = os.path.abspath(arguments.package_dir)
    tls_dir = os.path.join(package_dir, "tls")
    if not any(name.lower().endswith(".dll") for name in os.listdir(tls_dir)):
        sys.exit("tls folder missing or empty in package")
    with tempfile.TemporaryDirectory() as work_dir:
        probe_exe = compile_probe(work_dir)
        print("with tls folder:")
        with_tls = run_probe(package_dir, probe_exe, arguments.url, arguments.backend)
        hidden_dir = tls_dir + "_hidden"
        os.rename(tls_dir, hidden_dir)
        try:
            print("without tls folder:")
            without_tls = run_probe(package_dir, probe_exe, arguments.url, arguments.backend)
        finally:
            os.rename(hidden_dir, tls_dir)
    with_ok = "supports_ssl=yes" in with_tls.stdout and not re.search(r"http_status=0\b", with_tls.stdout) and "http_status=" in with_tls.stdout
    without_ok = "supports_ssl=no" in without_tls.stdout and without_tls.returncode != 0
    print("with_tls_ok=%s without_tls_fails=%s" % (with_ok, without_ok))
    sys.exit(0 if with_ok and without_ok else 1)


if __name__ == "__main__":
    main()

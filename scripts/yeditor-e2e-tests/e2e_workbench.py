"""Temporary work folder for one end-to-end script: a snapshot of the build, a temporary test ini, clean up.
Library, imported by the end-to-end scripts. Nothing is written outside the work folder (and the app's own
%TEMP%\\yEditor.log). The apps read their ini from the exe folder, so the snapshot's own ini is the test ini and the
user's yEditor.ini / yTranslator.ini are never read or written.
Usage (in a script):
  with workbench_t("Release", keep=False) as bench:
      bench.write_ini("yEditor.ini", "[Editor]\\nDisplayCodepage=1252\\n")
      exe_path = bench.exe_path("yEditor.exe")
"""
import os
import shutil
import subprocess
import sys
import tempfile
script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, script_dir)
import snapshot_build_output  # noqa: E402
work_prefix = "yampt_e2e_"
app_process_names = ("yEditor", "yTranslator")


class foreign_instance_error_t(Exception):
    pass


def running_app_paths(process_names):
    """Executable paths of every running process with one of the given names."""
    names = ",".join(process_names)
    script = (f"Get-Process {names} -ErrorAction SilentlyContinue | "
              "Where-Object { $_.Path } | ForEach-Object { $_.Path }")
    done = subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True, text=True)
    return [line.strip() for line in done.stdout.splitlines() if line.strip()]


def is_inside(path, folder):
    return os.path.normcase(os.path.abspath(path)).startswith(os.path.normcase(os.path.abspath(folder)) + os.sep)


def foreign_instances(allowed_folder=None):
    """Running yEditor / yTranslator processes that do not run from allowed_folder."""
    paths = running_app_paths(app_process_names)
    if allowed_folder is None:
        return paths
    return [path for path in paths if not is_inside(path, allowed_folder)]


def refuse_foreign_instances(allowed_folder=None):
    foreign = foreign_instances(allowed_folder)
    if foreign:
        raise foreign_instance_error_t("close these running instances first (they could be driven by mistake): "
                                       + "; ".join(foreign))


def stop_instances(process_name, folder):
    """Stop the processes of one app that run from folder only; never touch other instances."""
    escaped = folder.replace("'", "''")
    script = (f"Get-Process {process_name} -ErrorAction SilentlyContinue | "
              f"Where-Object {{ $_.Path -like '{escaped}\\*' }} | Stop-Process -Force")
    subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True)


class workbench_t:
    def __init__(self, config="Release", keep=False):
        self.config = config
        self.keep = keep
        self.requested_dir = None
        self.work_dir = None

    @property
    def app_dir(self):
        return os.path.join(self.work_dir, "app")

    def __enter__(self):
        build_dir = os.path.join(repo_root, "x64", self.config)
        if not os.path.isdir(build_dir):
            raise FileNotFoundError(f"build output not found: {build_dir}")
        refuse_foreign_instances()
        self.work_dir = self.create_work_dir()
        snapshot_build_output.snapshot(build_dir, self.app_dir)
        for ini_name in ("yEditor.ini", "yTranslator.ini"):
            ini_path = os.path.join(self.app_dir, ini_name)
            if os.path.exists(ini_path):
                os.remove(ini_path)
        return self

    def create_work_dir(self):
        if not self.requested_dir:
            return tempfile.mkdtemp(prefix=work_prefix)
        os.makedirs(self.requested_dir, exist_ok=True)
        return os.path.abspath(self.requested_dir)

    def __exit__(self, exc_type, exc_value, traceback):
        self.cleanup()
        return False

    def exe_path(self, exe_name):
        return os.path.join(self.app_dir, exe_name)

    def work_path(self, *parts):
        path = os.path.join(self.work_dir, *parts)
        if not is_inside(path, self.work_dir):
            raise ValueError(f"path outside the work folder: {path}")
        return path

    def write_ini(self, ini_name, text):
        ini_path = self.work_path("app", ini_name)
        if not text:
            raise ValueError("refusing to write an empty ini")
        with open(ini_path, "w", encoding="utf-8") as handle:
            handle.write(text)
        return ini_path

    def stop_instances(self):
        for process_name in app_process_names:
            stop_instances(process_name, self.app_dir)

    def cleanup(self):
        if not self.work_dir:
            return
        self.stop_instances()
        if self.keep or self.requested_dir:
            print(f"work folder kept: {self.work_dir}", flush=True)
            return
        shutil.rmtree(self.work_dir, ignore_errors=True)

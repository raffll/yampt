"""Build a merged patch from an MO2 profile with one yEditor build and save a copy.
Exploration tool: needs the real corpus; not part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py).

Run it once per build (for example a baseline commit and the current one), then
compare the copies with scripts/plugin-inspection/compare_merged_patches.py. Each build should run
from its own folder with its own yEditor.ini, so both use the same settings.

Usage:
  py scripts/yeditor-e2e-tests/make_merged_patch_per_build.py <yEditor.exe> <mo2_profile_dir> <merged_patch_path> <copy_to>
      [--plugins N]

<merged_patch_path> is where yEditor writes the merged patch for that profile (for MO2 the
overwrite folder). --plugins is the plugin count shown in the status bar once the profile
has loaded (default: wait for any "N plugins," status).
"""
import argparse
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import yeditor_actions  # noqa: E402
from yeditor_actions import act, main_window, yeditor_app_t  # noqa: E402


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("exe")
    parser.add_argument("profile")
    parser.add_argument("patch")
    parser.add_argument("copy_to")
    parser.add_argument("--plugins", type=int)
    arguments = parser.parse_args()

    app = yeditor_app_t(arguments.exe, os.path.dirname(os.path.abspath(arguments.copy_to)))
    app.launch()
    act("menu", main_window, "File->Open MO2 Profile...")
    act("dialog_path", "Select MO2 Profile Folder", arguments.profile)
    status = rf"^{arguments.plugins} plugins, " if arguments.plugins else r"^\d+ plugins, "
    app.wait_status(status, timeout_seconds=600)
    time.sleep(5)
    app.create_merged_patch(arguments.patch)
    shutil.copy2(arguments.patch, arguments.copy_to)
    print(f"status: {app.status_text()}")
    print(f"saved copy: {arguments.copy_to} ({os.path.getsize(arguments.copy_to)} bytes)")
    app.close()


if __name__ == "__main__":
    main()

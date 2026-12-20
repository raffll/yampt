"""Check that every .cpp file under yampt.tests/source is compiled by yampt.tests.vcxproj.
A test file that the project does not list never runs, and its tests silently go missing.
Usage:
  py scripts/source-code-checks/check_test_sources_listed.py [--self-check]
Exit 0: no problems. Exit 1: problems printed, one per line.
"""
import os
import re
import sys

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
project_name = "yampt.tests"
source_prefix = "source/"
compile_pattern = re.compile(r'<ClCompile\s+Include="([^"]+)"')


def normalize_path(path):
    return path.replace("\\", "/").lower()


def listed_sources(vcxproj_text):
    return {normalize_path(path) for path in compile_pattern.findall(vcxproj_text)}


def unlisted_sources(disk_sources, vcxproj_text):
    listed = listed_sources(vcxproj_text)
    return sorted(path for path in disk_sources if normalize_path(path) not in listed)


def missing_on_disk(disk_sources, vcxproj_text):
    on_disk = {normalize_path(path) for path in disk_sources}
    return sorted(path for path in listed_sources(vcxproj_text) if path.startswith(source_prefix) and path not in on_disk)


def find_disk_sources(source_folder, prefix):
    found = []
    for folder, _, files in os.walk(source_folder):
        for file_name in files:
            if file_name.endswith(".cpp"):
                found.append(os.path.join(prefix, os.path.relpath(os.path.join(folder, file_name), source_folder)))
    return found


def self_check():
    project_text = '<ClCompile Include="source\\a_test.cpp" />\n<ClCompile Include="Source\\Sub\\b_test.cpp" />'
    failures = []
    if unlisted_sources(["source\\a_test.cpp", "source\\sub\\b_test.cpp"], project_text):
        failures.append("listed files reported as unlisted")
    if unlisted_sources(["source\\a_test.cpp", "source\\c_test.cpp"], project_text) != ["source\\c_test.cpp"]:
        failures.append("unlisted file not reported")
    if missing_on_disk(["source\\a_test.cpp"], project_text) != ["source/sub/b_test.cpp"]:
        failures.append("listed file missing on disk not reported")
    return failures


def main():
    if "--self-check" in sys.argv[1:]:
        failures = self_check()
        for failure in failures:
            print(f"[error] self-check: {failure}")
        print("check_test_sources_listed self-check: " + ("failed" if failures else "ok"))
        return 1 if failures else 0

    project_folder = os.path.join(repo_root, project_name)
    with open(os.path.join(project_folder, project_name + ".vcxproj"), encoding="utf-8") as handle:
        project_text = handle.read()
    disk_sources = find_disk_sources(os.path.join(project_folder, "source"), "source")
    problems = [f"{path}: not listed in {project_name}.vcxproj" for path in unlisted_sources(disk_sources, project_text)]
    problems += [f"{path}: listed in {project_name}.vcxproj but missing on disk" for path in missing_on_disk(disk_sources, project_text)]
    for problem in problems:
        print(problem)
    print(f"check_test_sources_listed: files={len(disk_sources)}, problems={len(problems)}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())

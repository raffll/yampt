"""Check that each project's .vcxproj.filters lists the same files as its .vcxproj.
Compared item types: ClCompile, ClInclude and None. A CustomBuild header (a file run through
moc) is a ClInclude item in the filters file. Generated $(IntDir) moc sources and resource
scripts are not compared. Paths compare case-insensitively.
Usage:
  py scripts/source-code-checks/check_vcxproj_filters.py [--self-check]
Exit 0: no problems. Exit 1: problems printed, one per line.
"""
import glob
import os
import re
import sys

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
item_pattern = re.compile(r'<(ClCompile|ClInclude|None|CustomBuild)\s+Include="([^"]+)"')
generated_prefix = "$(intdir)"


def read_items(text):
    items = set()
    for item_type, path in item_pattern.findall(text):
        normalized = path.replace("\\", "/").lower()
        if normalized.startswith(generated_prefix):
            continue

        items.add(("ClInclude" if item_type == "CustomBuild" else item_type, normalized))
    return items


def compare_project(project_text, filters_text):
    project_items = read_items(project_text)
    filters_items = read_items(filters_text)
    problems = [f"{path}: {item_type} item missing in .vcxproj.filters" for item_type, path in sorted(project_items - filters_items)]
    problems += [f"{path}: {item_type} item only in .vcxproj.filters" for item_type, path in sorted(filters_items - project_items)]
    return problems


def self_check():
    project_text = '<ClCompile Include="a.cpp" />\n<CustomBuild Include="b.hpp">\n<ClInclude Include="c.hpp" />'
    in_sync = '<ClCompile Include="A.cpp" />\n<ClInclude Include="b.hpp" />\n<ClInclude Include="c.hpp" />'
    failures = []
    if compare_project(project_text, in_sync):
        failures.append("matching files reported as different")
    if len(compare_project(project_text, in_sync.replace('<ClInclude Include="c.hpp" />', ""))) != 1:
        failures.append("file missing in filters not reported")
    if len(compare_project(project_text, in_sync + '\n<ClCompile Include="d.cpp" />')) != 1:
        failures.append("file only in filters not reported")
    if len(compare_project(project_text, in_sync.replace("ClCompile", "ClInclude"))) != 2:
        failures.append("item type mismatch not reported")
    return failures


def main():
    if "--self-check" in sys.argv[1:]:
        failures = self_check()
        for failure in failures:
            print(f"[error] self-check: {failure}")
        print("check_vcxproj_filters self-check: " + ("failed" if failures else "ok"))
        return 1 if failures else 0

    problem_count = 0
    project_paths = sorted(glob.glob(os.path.join(repo_root, "yampt.*", "*.vcxproj")))
    for project_path in project_paths:
        with open(project_path, encoding="utf-8") as handle:
            project_text = handle.read()
        with open(project_path + ".filters", encoding="utf-8") as handle:
            filters_text = handle.read()
        for problem in compare_project(project_text, filters_text):
            print(f"{os.path.basename(project_path)}: {problem}")
            problem_count += 1
    print(f"check_vcxproj_filters: projects={len(project_paths)}, problems={problem_count}")
    return 1 if problem_count else 0


if __name__ == "__main__":
    sys.exit(main())

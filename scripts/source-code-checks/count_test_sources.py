"""Explain the gap between test names in the sources and test cases the runner reports.

Counts TEST_CASE names per test project, the names in files the project's vcxproj does not
compile, and the hidden ([.] tagged) names Catch2 skips by default.

Usage:
  py scripts/source-code-checks/count_test_sources.py
"""
import os
import re

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
test_projects = ("yampt.tests", "yampt.gui.tests")
test_case_pattern = re.compile(r'\b(?:TEST_CASE|TEST_CASE_METHOD|SCENARIO)\s*\(\s*"(?:[^"\\]|\\.)*"\s*(?:,\s*"((?:[^"\\]|\\.)*)")?')
compile_pattern = re.compile(r'<ClCompile\s+Include="([^"]+)"')


def compiled_files(project):
    with open(os.path.join(repo_root, project, project + ".vcxproj"), encoding="utf-8") as handle:
        return {os.path.basename(path).lower() for path in compile_pattern.findall(handle.read())}


def count_project(project):
    compiled = compiled_files(project)
    total, uncompiled, hidden = 0, {}, 0
    for folder, _, files in os.walk(os.path.join(repo_root, project)):
        for file_name in files:
            if not file_name.endswith(".cpp"):
                continue

            with open(os.path.join(folder, file_name), encoding="utf-8", errors="replace") as handle:
                tag_lists = [match.group(1) or "" for match in test_case_pattern.finditer(handle.read())]
            total += len(tag_lists)
            if file_name.lower() not in compiled and tag_lists:
                uncompiled[file_name] = len(tag_lists)
                continue

            hidden += sum(1 for tags in tag_lists if "[." in tags)
    return total, uncompiled, hidden


def main():
    for project in test_projects:
        total, uncompiled, hidden = count_project(project)
        not_built = sum(uncompiled.values())
        print(f"{project}: names={total}, uncompiled={not_built}, hidden={hidden}, run={total - not_built - hidden}")
        for file_name, count in sorted(uncompiled.items()):
            print(f"  not in vcxproj: {file_name} ({count})")


if __name__ == "__main__":
    main()

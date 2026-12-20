r"""Record the resolved vcpkg paths of yampt.editor.vcxproj for one configuration.

Usage: py scripts\source-code-checks\record_vcpkg_paths.py --config Debug|Release --out <file>
       [--property name=value ...]

Writes the same record as the vcpkg-property baseline (properties, ExternalIncludePath,
LibraryPath, IncludePath, ClCompile AdditionalIncludeDirectories, Link text from /pp).
"""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
msbuild_path = r"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
project_path = os.path.join(repo_root, "yampt.editor", "yampt.editor.vcxproj")
property_names = ["SolutionDir", "ProjectDir", "VcpkgRoot", "VcpkgTriplet", "VcpkgEnableManifest",
                  "VcpkgManifestRoot", "VcpkgConfiguration", "VcpkgInstalledDir", "_ZVcpkgInstalledDir",
                  "_ZVcpkgCurrentInstalledDir", "_ZVcpkgManifestRoot", "_ZVcpkgConfigSubdir", "QtToolsPath",
                  "VcpkgRuntimeRoot", "VcpkgOtherRuntimeRoot", "OutDir", "IntDir"]
list_names = ["ExternalIncludePath", "LibraryPath", "IncludePath"]
link_pattern = re.compile(r"<(AdditionalLibraryDirectories|AdditionalDependencies)>(.*?)</\1>")


def run_msbuild(arguments):
    command = [msbuild_path, project_path, "-nologo"] + arguments
    return subprocess.run(command, capture_output=True, text=True, check=True).stdout


def evaluate(config, extra_properties):
    solution_dir = repo_root + "\\"
    base = [f"-p:Configuration={config}", "-p:Platform=x64", f"-p:SolutionDir={solution_dir}"]
    base += [f"-p:{item}" for item in extra_properties]
    requested = ",".join(property_names + list_names)
    values = json.loads(run_msbuild(base + [f"-getProperty:{requested}"]))["Properties"]
    items = json.loads(run_msbuild(base + ["-getItem:ClCompile"]))["Items"]["ClCompile"]
    pre_path = os.path.join(tempfile.gettempdir(), f"vcpkg_paths_{config}.xml")
    run_msbuild(base + [f"-pp:{pre_path}"])
    with open(pre_path, encoding="utf-8") as stream:
        link_lines = [match.group(0) for match in map(link_pattern.search, stream) if match]
    return values, items, link_lines


def split_list(text):
    return [part for part in text.split(";") if part]


def unique_link_text(link_lines, tag):
    texts = [re.sub(r"<[^>]+>", "", line) for line in link_lines if f"<{tag}" in line and "DelayImplib" not in line and "VcpkgAutoLink" not in line]
    return list(dict.fromkeys(texts))


def write_record(path, config, values, items, link_lines):
    main_item = next(item for item in items if item["Identity"] == r"source\main.cpp")
    lines = [f"# yampt.editor.vcxproj {config}|x64, SolutionDir={repo_root}\\ (as the solution passes it)"]
    lines += ["", "## properties"]
    lines += [f"{name} = {values[name]}" for name in property_names]
    for name in list_names:
        lines += ["", f"## {name}"]
        lines += split_list(values[name])
    lines += ["", f"## ClCompile AdditionalIncludeDirectories (item {main_item['Identity']}; {len(items)} ClCompile items)"]
    lines += split_list(main_item["AdditionalIncludeDirectories"])
    lines += ["", "## Link AdditionalLibraryDirectories / AdditionalDependencies (unresolved text from /pp, all conditions; resolve $(SolutionDir) as above)"]
    lines += unique_link_text(link_lines, "AdditionalLibraryDirectories") + unique_link_text(link_lines, "AdditionalDependencies")
    with open(path, "w", encoding="utf-8", newline="\n") as stream:
        stream.write("\n".join(lines) + "\n")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", required=True, choices=["Debug", "Release"])
    parser.add_argument("--out", required=True)
    parser.add_argument("--property", action="append", default=[])
    arguments = parser.parse_args()
    values, items, link_lines = evaluate(arguments.config, arguments.property)
    write_record(arguments.out, arguments.config, values, items, link_lines)
    return 0


if __name__ == "__main__":
    sys.exit(main())

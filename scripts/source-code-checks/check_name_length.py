"""Check the name length in the staged C++ diff: no name shorter than 5 characters.
Names read: variables and fields declared at the start of a statement, function names, parameters of function
definitions and lambdas, variables declared in for/if/while/switch/catch heads, structured bindings,
class/struct/union/enum/namespace names, using aliases and template parameters.
Not read (a name there is not checked): a second name in one declaration ("int a, b;"), enumerators,
declarations without a body that are not at the start of a line, macro-generated names.
Not flagged: main, an all-capitals macro name, a forward declaration of a type ("class QUrl;"), a line holding
override, final or virtual, and the Qt virtual functions named in qt_mandated_names.
New and changed code only (.kiro/steering/code-style.md, File Organization): a short name is reported when its
declaration is on a changed line and the file holds more declarations of that name than before.
Usage:
  py scripts/source-code-checks/check_name_length.py [--repo-root DIR] [--self-check]
Exit 0: nothing found. Exit 1: problems printed, one per line as "<path>:<line>: <problem>".
"""
import os
import re
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_source_scan

name_length_minimum = 5
qt_mandated_names = {"data", "done", "exec", "size", "sort", "span", "type"}
not_a_type = {
    "return", "throw", "delete", "new", "else", "case", "goto", "using", "typedef", "namespace", "class", "struct",
    "enum", "union", "template", "public", "private", "protected", "co_return", "co_yield", "co_await", "sizeof",
    "typeid", "emit", "do", "if", "while", "for", "switch", "break", "continue", "default", "not", "and", "or",
    "catch", "try", "static_assert", "operator", "typename", "const", "void", "int", "char", "bool", "long",
    "short", "double", "float", "unsigned", "signed", "auto",
}
builtin_words = {"const", "int", "char", "bool", "long", "short", "double", "float", "unsigned", "signed", "auto", "void", "volatile"}
qualifier = r"(?:(?:static|const|constexpr|constinit|inline|thread_local|extern|mutable|volatile|virtual|explicit|friend|typename)\s+)*"
type_token = (
    r"(?:(?:unsigned|signed|long|short)\s+)*[A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)*"
    r"(?:\s*<[^;=(){}]*>)?(?:\s*::\s*[A-Za-z_]\w*)*"
)
declarator = r"(?P<type>" + type_token + r")(?:\s*(?:const\b)?\s*[&*]+\s*(?:const\b)?\s*|\s+)(?P<name>[A-Za-z_]\w*)\s*"
statement_declaration = re.compile(r"^\s*" + qualifier + declarator + r"(?:=(?!=)|;|\{|\[|\(|,|:(?!:)|$)")
head_declaration = re.compile(r"^\s*" + qualifier + declarator + r"(?:=(?!=)|;|\)|,|:(?!:))")
head_pattern = re.compile(r"^\s*(?:\}\s*)?(?:else\s+)?(?:if|for|while|switch|catch)\s*(?:constexpr\s*)?\((?P<rest>.*)$")
type_name_pattern = re.compile(
    r"^\s*(?:template\s*<.*>\s*)?(?:class|struct|union|enum\s+class|enum\s+struct|enum|namespace)\s+"
    r"(?:\[\[[^\]]*\]\]\s*)?(?:[A-Z_][A-Z0-9_]*\s+)?(?P<name>[A-Za-z_]\w*)")
forward_declaration = re.compile(r"^\s*(?:class|struct)\s+\w+\s*;")
alias_pattern = re.compile(r"^\s*using\s+(?P<name>[A-Za-z_]\w*)\s*=")
binding_pattern = re.compile(r"\bauto\s*[&*]*\s*\[(?P<names>[^\]]*)\]")
anchor_pattern = re.compile(r"(?:[;{}:)]|\]\]|^[A-Z_][A-Z0-9_]*(?:\(.*\))?)$")


def parameter_name(text):
    equals = cpp_source_scan.top_level_positions(text, "=")
    piece = (text[:equals[0]] if equals else text).strip()
    piece = re.sub(r"\[[^\]]*\]$", "", piece).strip()
    match = re.search(r"(?<=[\s&*>])([A-Za-z_]\w*)$", piece)
    if not match or match.group(1) in builtin_words or "(" in piece:
        return None
    return match.group(1) if piece[:match.start()].strip() else None


def function_names(function):
    base = function.name.split("::")[-1].lstrip("~")
    names = []
    if not (cpp_source_scan.is_override(function) or cpp_source_scan.is_macro_name(function) or base == "main"
            or base in qt_mandated_names or base.startswith("operator")):
        names.append((base, function.first_line))
    if not cpp_source_scan.is_macro_name(function):
        for param in function.params:
            name = parameter_name(param.text)
            if name:
                names.append((name, param.line))
    return names


def lambda_names(scan):
    names = []
    for match in re.finditer(r"\]\s*\(", scan.masked):
        open_paren = match.end() - 1
        close = cpp_source_scan.matching_paren(scan.masked, open_paren)
        if close < 0:
            continue
        for text, offset in cpp_source_scan.split_params(scan.masked[open_paren + 1:close], open_paren + 1):
            name = parameter_name(text)
            if name:
                names.append((name, cpp_source_scan.line_of(scan.line_starts, offset)))
    return names


def line_names(line):
    found = []
    if forward_declaration.match(line) or re.search(r"\b(?:override|final|virtual)\b", line):
        return found
    heads = head_pattern.match(line)
    declaration = head_declaration.match(heads.group("rest")) if heads else None
    for pattern in (type_name_pattern, alias_pattern):
        match = pattern.match(line)
        if match:
            found.append(match.group("name"))
    for match in re.finditer(r"\b(?:typename|class)\s+(\w+)\s*[,>=]", line) if re.match(r"\s*template\s*<", line) else []:
        found.append(match.group(1))
    for match in binding_pattern.finditer(line):
        found.extend(re.findall(r"[A-Za-z_]\w*", match.group("names")))
    return found, declaration


def statement_name(line, previous_code):
    if previous_code and not anchor_pattern.search(previous_code):
        return None
    match = statement_declaration.match(line)
    if not match:
        return None
    first = re.match(r"[A-Za-z_]\w*", match.group("type")).group(0)
    return None if first in not_a_type - builtin_words else match.group("name")


def declared_names(scan):
    names = set()
    for function in scan.functions:
        names.update(function_names(function))
    names.update(lambda_names(scan))
    previous_code = ""
    for number, line in enumerate(scan.masked.split("\n"), 1):
        if not line.strip():
            continue
        simple = line_names(line)
        if isinstance(simple, tuple):
            for name in simple[0]:
                names.add((name, number))
            if simple[1] and simple[1].group("name") and simple[1].group("type").split()[0] not in not_a_type - builtin_words:
                names.add((simple[1].group("name"), number))
            name = statement_name(line, previous_code)
            if name and not simple[1]:
                names.add((name, number))
        previous_code = line.strip()
    return {(name, number) for name, number in names if len(name) < name_length_minimum and name != "main"}


def find_problems(old_text, new_text, added_lines):
    new_names = sorted(declared_names(cpp_source_scan.analyze(new_text)), key=lambda pair: pair[1])
    old_counts = Counter(name for name, _ in declared_names(cpp_source_scan.analyze(old_text)))
    new_counts = Counter(name for name, _ in new_names)
    problems = []
    for name, count in new_counts.items():
        excess = count - old_counts[name]
        if excess <= 0:
            continue
        lines = [number for found, number in new_names if found == name and number in added_lines]
        for number in lines[:excess]:
            problems.append((number, f"name '{name}' has {len(name)} characters (minimum {name_length_minimum})"))
    return problems


def self_check():
    inside = lambda text: "void run_task()\n{\n    " + text + "\n}\n"
    return cpp_source_scan.check_samples(find_problems, [
        ("short local", "", inside("int x = 0;"), 1),
        ("five characters", "", inside("int count = 0;"), 0),
        ("four characters", "", inside("int size = 0;"), 1),
        ("short loop variable", "", inside("for (int i = 0; i < 5; ++i) {\n    call_it();\n}"), 1),
        ("return and expression are not declarations", "", inside("return a * b;"), 0),
        ("short parameter", "", "void run_task(int a)\n{\n    call_it();\n}\n", 1),
        ("short function name", "", "void go()\n{\n    call_it();\n}\n", 1),
        ("unchanged short name", inside("int x = 0;"), inside("int x = 0;") + "int total_count = 1;\n", 0),
        ("main is allowed", "", "int main()\n{\n    return 0;\n}\n", 0),
        ("string literal text is not read", "", inside('log("int x = 0;");'), 0),
    ])


if __name__ == "__main__":
    sys.exit(cpp_source_scan.run_checker("check_name_length", find_problems, self_check, sys.argv[1:]))
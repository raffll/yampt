"""Shared scanning code for the code-style limit checkers (check_file_length.py, check_function_length.py,
check_nesting_depth.py, check_argument_count.py, check_name_length.py).
It is a library, not a checker. It has no C++ parser: it masks comments, strings and preprocessor lines,
matches braces, and recognizes function definitions by their shape. Limits of the approach:
  - only function definitions with a body are found (declarations in headers are not);
  - template argument lists that contain a parenthesis or an unbalanced angle bracket can confuse it;
  - a brace-less single statement after if/for/while does not count as a nesting level.
The checkers read only the staged diff and judge only new and changed code: code over a limit that
the change does not grow is grandfathered (.kiro/steering/code-style.md, File Organization).
"""
import argparse
import bisect
import difflib
import os
import re
import subprocess
import sys
from collections import namedtuple

repo_root_default = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
cpp_extensions = (".cpp", ".hpp", ".h", ".cc", ".cxx", ".hh")
Function = namedtuple(
    "Function", "name key first_line open_line end_line params body_open body_close")
Param = namedtuple("Param", "text line")
Scan = namedtuple("Scan", "masked line_starts functions")
Change = namedtuple("Change", "path old_text new_text added_lines")
excluded_call_names = {
    "noexcept", "alignas", "decltype", "requires", "__declspec", "if", "for", "while", "switch", "catch",
    "sizeof", "return", "else", "static_assert",
}
container_words = {"namespace", "class", "struct", "union"}
trailer_pattern = re.compile(
    r"^\s*(?:(?:const|volatile|noexcept(?:\s*\([^()]*\))?|override|final|mutable|constexpr|&&?"
    r"|Q_DECL_\w+(?:\([^()]*\))?|\[\[[^\]]*\]\])\s*)*(?:->[^;]*?)?\s*(?::(?!:)[^;]*)?$",
    re.S)
access_label_pattern = re.compile(
    r"\b(?:public|private|protected|signals|slots|Q_SIGNALS|Q_SLOTS)\b(?:\s+slots)?\s*:(?!:)")
operator_pattern = re.compile(
    r"\boperator\s*(?:\(\s*\)|\[\s*\]|(?:new|delete)\s*\[\s*\]|[^\s\w()]+|\s[\w:<>&*\s]+?(?=\())")


def mask_source(text):
    """Return text with comments, string and character literals and preprocessor lines blanked.
    Newlines and offsets stay the same, so a line number in the result is a line number in the input."""
    chars = list(text)
    length = len(text)

    def blank(start, end):
        for position in range(start, min(end, length)):
            if chars[position] != "\n":
                chars[position] = " "

    index = 0
    while index < length:
        pair = text[index:index + 2]
        if pair == "//":
            end = text.find("\n", index)
            end = length if end < 0 else end
            blank(index, end)
            index = end
        elif pair == "/*":
            end = text.find("*/", index + 2)
            end = length if end < 0 else end + 2
            blank(index, end)
            index = end
        elif text[index] == '"':
            index = mask_string(text, index, blank)
        elif text[index] == "'":
            index = mask_character(text, index, blank)
        else:
            index += 1
    return mask_preprocessor("".join(chars))


def mask_string(text, index, blank):
    length = len(text)
    if index > 0 and text[index - 1] == "R":
        raw = re.compile(r'"([^()\\\s]{0,16})\(').match(text, index)
        if raw:
            terminator = ")" + raw.group(1) + '"'
            end = text.find(terminator, raw.end())
            end = length if end < 0 else end + len(terminator)
            blank(index + 1, end - 1)
            return end
    position = index + 1
    while position < length and text[position] not in '"\n':
        position += 2 if text[position] == "\\" else 1
    blank(index + 1, position)
    return position + 1


def mask_character(text, index, blank):
    if re.search(r"(?<![\w.])\d[\w']*$", text[max(0, index - 40):index]):
        return index + 1
    length = len(text)
    position = index + 1
    while position < length and text[position] not in "'\n":
        position += 2 if text[position] == "\\" else 1
    blank(index + 1, position)
    return position + 1


def mask_preprocessor(masked):
    result = []
    continuing = False
    for line in masked.split("\n"):
        if continuing or line.lstrip().startswith("#"):
            continuing = line.rstrip().endswith("\\")
            result.append(" " * len(line))
        else:
            result.append(line)
    return "\n".join(result)


def compute_line_starts(text):
    starts = [0]
    for match in re.finditer("\n", text):
        starts.append(match.end())
    return starts


def line_of(line_starts, offset):
    return bisect.bisect_right(line_starts, offset)


def matching_brace(masked, open_index):
    depth = 0
    for index in range(open_index, len(masked)):
        if masked[index] == "{":
            depth += 1
        elif masked[index] == "}":
            depth -= 1
            if depth == 0:
                return index
    return len(masked) - 1


def matching_paren(text, open_index):
    depth = 0
    for index in range(open_index, len(text)):
        if text[index] == "(":
            depth += 1
        elif text[index] == ")":
            depth -= 1
            if depth == 0:
                return index
    return -1


def top_level_positions(text, wanted):
    """Offsets of the characters in wanted that are outside (), [], {} and template angle brackets."""
    depth = 0
    angle = 0
    positions = []
    for index, char in enumerate(text):
        if char in "([{":
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif char == "<" and text[index + 1:index + 2] != "<" and text[index - 1:index] != "<":
            angle += 1
        elif char == ">" and angle > 0 and text[index - 1:index] != "-":
            angle -= 1
        if depth == 0 and angle == 0 and char in wanted:
            positions.append(index)
    return positions


def split_params(text, base_offset):
    """Split a parameter list into (text, offset) pairs on top-level commas."""
    if not text.strip() or text.strip() == "void":
        return []
    cuts = [-1] + top_level_positions(text, ",") + [len(text)]
    params = []
    for before, after in zip(cuts, cuts[1:]):
        piece = text[before + 1:after]
        if piece.strip():
            params.append((piece, base_offset + before + 1))
    return params


def blank_operator_names(header):
    return operator_pattern.sub(lambda match: "operator" + "_" * (len(match.group(0)) - 8), header)


def strip_template_prefix(header):
    result = header
    while True:
        match = re.match(r"\s*template\s*<", result)
        if not match:
            return result
        depth = 0
        end = match.end() - 1
        for index in range(match.end() - 1, len(result)):
            depth += (result[index] == "<") - (result[index] == ">")
            if depth == 0:
                end = index
                break
        result = result[end + 1:]


def first_word(header):
    stripped = strip_template_prefix(header)
    stripped = re.sub(r"\[\[[^\]]*\]\]", " ", stripped)
    stripped = re.sub(r"\b(?:typedef|friend|inline|static|export|constexpr|Q_DECL_EXPORT)\b", " ", stripped)
    match = re.match(r"\s*([A-Za-z_]\w*)", stripped)
    return match.group(1) if match else ""


def parse_function_header(header):
    """Return (name, name_start, params_start, params_end, close_paren) or None. header is masked text."""
    cleaned = blank_operator_names(access_label_pattern.sub(lambda match: " " * len(match.group(0)), header))
    depth = 0
    for index, char in enumerate(cleaned):
        if char in "([{":
            if char == "(" and depth == 0:
                candidate = parse_candidate(cleaned, index)
                if candidate:
                    return candidate
                if not re.search(r"[\w>]\s*$", cleaned[:index]):
                    return None
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif char == "=" and depth == 0 and cleaned[index + 1:index + 2] != "=":
            return None
    return None


def parse_candidate(cleaned, open_paren):
    name_match = re.search(r"((?:[A-Za-z_]\w*\s*::\s*)*~?[A-Za-z_]\w*)\s*$", cleaned[:open_paren])
    if not name_match:
        return None
    name = re.sub(r"\s+", "", name_match.group(1))
    if name.split("::")[-1] in excluded_call_names:
        return None
    close = matching_paren(cleaned, open_paren)
    if close < 0:
        return None
    if not trailer_pattern.match(cleaned[close + 1:]):
        return None
    return name, name_match.start(1), open_paren + 1, close, close


def classify_header(header):
    """Return ("container", None), ("function", parsed) or ("other", None) for the text before a brace."""
    word = first_word(header)
    if word in container_words:
        return "container", None
    if word == "extern" and "(" not in header:
        return "container", None
    if word == "enum":
        return "other", None
    parsed = parse_function_header(header)
    if parsed is None:
        return "other", None
    after = blank_operator_names(header)[parsed[4] + 1:]
    if re.search(r"(?<!:):(?!:)", after) and re.search(r"[\w>]\s*$", header):
        return "other", None
    return "function", parsed


def find_functions(masked, line_starts):
    functions = []
    statement_start = 0
    index = 0
    length = len(masked)
    while index < length:
        char = masked[index]
        if char == ";":
            statement_start = index + 1
        elif char == "}":
            statement_start = index + 1
        elif char == "{":
            header = masked[statement_start:index]
            kind, parsed = classify_header(header)
            if kind == "container":
                statement_start = index + 1
            elif kind == "function":
                end = matching_brace(masked, index)
                functions.append(build_function(masked, line_starts, header, statement_start, parsed, index, end))
                index = end
                statement_start = end + 1
            else:
                index = matching_brace(masked, index)
        index += 1
    return functions


def build_function(masked, line_starts, header, header_offset, parsed, body_open, body_close):
    name, name_start, params_start, params_end, _ = parsed
    cleaned = blank_operator_names(header)
    params = [
        Param(piece, line_of(line_starts, header_offset + offset))
        for piece, offset in split_params(cleaned[params_start:params_end], params_start)
    ]
    normalized = re.sub(r"\s+", " ", cleaned[params_start:params_end]).strip()
    trailer = re.sub(r"\s+", " ", cleaned[params_end + 1:]).strip()
    key = (name, normalized, "override" in trailer.split())
    return Function(
        name, key, line_of(line_starts, header_offset + name_start), line_of(line_starts, body_open),
        line_of(line_starts, body_close), params, body_open, body_close)


def analyze(text):
    normalized = text.replace("\r\n", "\n").replace("\r", "\n")
    masked = mask_source(normalized)
    starts = compute_line_starts(masked)
    return Scan(masked, starts, find_functions(masked, starts))


def is_override(function):
    return function.key[2]


def is_macro_name(function):
    return re.fullmatch(r"[A-Z][A-Z0-9_]*", function.name.split("::")[-1]) is not None


def pair_functions(old_scan, new_scan):
    """Pair each new function with the old function of the same signature, then of the same name, or None."""
    old_functions = list(old_scan.functions)
    taken = set()
    pairs = {}

    def take(new_index, predicate):
        for old_index, old in enumerate(old_functions):
            if old_index not in taken and predicate(old):
                taken.add(old_index)
                pairs[new_index] = old
                return

    for new_index, new in enumerate(new_scan.functions):
        take(new_index, lambda old, new=new: old.key == new.key)
    for new_index, new in enumerate(new_scan.functions):
        if new_index not in pairs:
            take(new_index, lambda old, new=new: old.name == new.name)
    return [(new, pairs.get(new_index)) for new_index, new in enumerate(new_scan.functions)]


def touches(function, added_lines):
    return any(function.first_line <= line <= function.end_line for line in added_lines)


def lines_added(old_text, new_text):
    """Line numbers (1-based) in new_text that differ from old_text; the staged diff gives these in real use."""
    old_lines = old_text.replace("\r\n", "\n").split("\n")
    new_lines = new_text.replace("\r\n", "\n").split("\n")
    added = set()
    for tag, _, _, new_start, new_end in difflib.SequenceMatcher(None, old_lines, new_lines, autojunk=False).get_opcodes():
        if tag in ("replace", "insert"):
            added.update(range(new_start + 1, new_end + 1))
    return added


def run_git(repo_root, arguments):
    result = subprocess.run(
        ["git", "-c", "core.quotepath=off", "-C", repo_root] + arguments, capture_output=True, check=False)
    if result.returncode != 0:
        return None
    return result.stdout.decode("utf-8", errors="replace")


def read_blob(repo_root, spec):
    text = run_git(repo_root, ["show", spec])
    return "" if text is None else text


def staged_changes(repo_root):
    """Changes of staged C++ files: path, old text (HEAD), new text (index) and the added line numbers."""
    diff = run_git(repo_root, ["diff", "--cached", "-U0", "-M", "--no-color", "--diff-filter=ACMR"])
    if diff is None:
        raise RuntimeError(f"git diff --cached failed in {repo_root}")
    entries = []
    current = None
    for line in diff.split("\n"):
        if line.startswith("diff --git "):
            current = {"old": None, "new": None, "added": set()}
            entries.append(current)
        elif current is None:
            continue
        elif line.startswith("--- "):
            current["old"] = None if line[4:] == "/dev/null" else re.sub(r'^"?a/', "", line[4:]).rstrip('"')
        elif line.startswith("+++ "):
            current["new"] = re.sub(r'^"?b/', "", line[4:]).rstrip('"')
        elif line.startswith("@@"):
            match = re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))? @@", line)
            count = 1 if match.group(2) is None else int(match.group(2))
            current["added"].update(range(int(match.group(1)), int(match.group(1)) + count))
    changes = []
    for entry in entries:
        path = entry["new"]
        if path is None or not path.lower().endswith(cpp_extensions) or not entry["added"]:
            continue
        old_text = "" if entry["old"] is None else read_blob(repo_root, "HEAD:" + entry["old"])
        changes.append(Change(path, old_text, read_blob(repo_root, ":" + path), entry["added"]))
    return changes


def run_checker(checker_name, find_problems, self_check, argv):
    """find_problems(old_text, new_text, added_lines) returns a list of (line, message)."""
    parser = argparse.ArgumentParser(description=f"{checker_name}: check the staged C++ diff (new and changed code only).")
    parser.add_argument("--self-check", action="store_true", help="test the checker on built-in samples")
    parser.add_argument("--repo-root", default=repo_root_default, help="repository whose staged diff is checked")
    options = parser.parse_args(argv)
    sys.stdout.reconfigure(errors="replace")
    if options.self_check:
        failures = self_check()
        for failure in failures:
            print(f"[error] self-check: {failure}")
        print(f"{checker_name} self-check: " + ("failed" if failures else "ok"))
        return 1 if failures else 0
    problems = 0
    for change in staged_changes(options.repo_root):
        for line, message in sorted(find_problems(change.old_text, change.new_text, change.added_lines)):
            print(f"{change.path}:{line}: {message}")
            problems += 1
    print(f"{checker_name}: problems={problems}")
    return 1 if problems else 0


def check_samples(find_problems, samples):
    """samples: (label, old_text, new_text, expected_count). Returns the failures as strings."""
    failures = []
    for label, old_text, new_text, expected in samples:
        found = find_problems(old_text, new_text, lines_added(old_text, new_text))
        if len(found) != expected:
            failures.append(f"{label}: expected {expected} problem(s), got {len(found)}: {found}")
    return failures

control_pattern = re.compile(r"(?:else\s+if|if|else|for|while|switch|do|try|catch)\b")


def is_lambda_introducer(prefix):
    text = re.sub(r"->\s*[\w:<>&*\s,]+$", "", prefix.rstrip())
    text = re.sub(r"(?:\b(?:mutable|constexpr|consteval|noexcept)\b\s*)+$", "", text.rstrip()).rstrip()
    if text.endswith(")"):
        depth = 0
        for index in range(len(text) - 1, -1, -1):
            depth += (text[index] == ")") - (text[index] == "(")
            if depth == 0:
                text = text[:index].rstrip()
                break
    if not text.endswith("]"):
        return False
    depth = 0
    for index in range(len(text) - 1, -1, -1):
        depth += (text[index] == "]") - (text[index] == "[")
        if depth == 0:
            return not re.search(r"[\w\])]\s*$", text[:index])
    return False


def is_control_prefix(prefix):
    stripped = prefix.strip()
    return control_pattern.match(stripped) is not None or is_lambda_introducer(stripped)


def line_depths(scan, function):
    """Map line number to the number of open control blocks (if, else, for, while, do, switch, try, catch,
    lambda) at the first character of that line, for the lines of the function body."""
    masked = scan.masked
    stack = []
    prefix_start = function.body_open + 1
    parens = 0
    depths = {}
    seen_lines = set()
    for index in range(function.body_open + 1, function.body_close):
        char = masked[index]
        line = line_of(scan.line_starts, index)
        if not char.isspace() and line not in seen_lines:
            seen_lines.add(line)
            closing = char == "}" and stack and stack[-1][0]
            depths[line] = sum(1 for entry in stack if entry[0]) - (1 if closing else 0)
        if char == "(":
            parens += 1
        elif char == ")":
            parens = max(0, parens - 1)
        elif char == ";" and parens == 0:
            prefix_start = index + 1
        elif char == ":" and masked[index - 1:index] != ":" and masked[index + 1:index + 2] != ":":
            if re.fullmatch(r"(?:case\b.*|default)", masked[prefix_start:index].strip(), re.S):
                prefix_start = index + 1
        elif char == "{":
            control = is_control_prefix(masked[prefix_start:index])
            stack.append((control, prefix_start, parens))
            if control:
                depths[line] = max(depths.get(line, 0), sum(1 for entry in stack if entry[0]))
            prefix_start = index + 1
            parens = 0
        elif char == "}" and stack:
            _, outer_start, outer_parens = stack.pop()
            parens = outer_parens
            prefix_start = outer_start if outer_parens > 0 else index + 1
    return depths


def deep_lines(scan, function, limit):
    """Lines of the function body that sit deeper than limit control blocks (a line holding only a closing brace is skipped)."""
    result = set()
    for line, depth in line_depths(scan, function).items():
        if depth <= limit:
            continue
        text = scan.masked[scan.line_starts[line - 1]:scan.line_starts[line] if line < len(scan.line_starts) else None]
        if text.strip() not in ("}", "};", "});"):
            result.add(line)
    return result

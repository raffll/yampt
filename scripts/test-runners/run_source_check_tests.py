"""Tests for the code-style limit checkers in scripts/source-code-checks/ (check_file_length.py,
check_function_length.py, check_argument_count.py, check_nesting_depth.py, check_name_length.py) and their
shared scanner cpp_source_scan.py. Cases use synthetic C++ text. The last group stages a change in a throwaway
git repository under .agents/tmp (git-ignored) and runs each checker and check_staged_changes.ps1 against it.
Usage:
  py scripts/test-runners/run_source_check_tests.py
Needs only Python, git and PowerShell. Exit 0: all cases pass. Exit 1: a case failed.
"""
import os
import shutil
import subprocess
import sys
import unittest

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
checks_folder = os.path.join(repo_root, "scripts", "source-code-checks")
sys.path.insert(0, checks_folder)
import check_argument_count
import check_file_length
import check_function_length
import check_name_length
import check_nesting_depth
import cpp_source_scan

checker_names = (
    "check_file_length", "check_function_length", "check_argument_count", "check_nesting_depth", "check_name_length")


def problems(module, old_text, new_text):
    return module.find_problems(old_text, new_text, cpp_source_scan.lines_added(old_text, new_text))


def function_text(name, inner_lines, indent="    "):
    return f"void {name}()\n{{\n" + "".join(f"{indent}call_{index}();\n" for index in range(inner_lines)) + "}\n"


def nested_text(levels, inner="work();"):
    text = ""
    for level in range(levels):
        text += "    " * (level + 1) + f"if (check_{level}()) {{\n"
    text += "    " * (levels + 1) + inner + "\n"
    for level in reversed(range(levels)):
        text += "    " * (level + 1) + "}\n"
    return "void run_task()\n{\n" + text + "}\n"


class ScannerTests(unittest.TestCase):
    def names(self, text):
        return [function.name for function in cpp_source_scan.analyze(text).functions]

    def test_mask_hides_comments_strings_and_preprocessor(self):
        text = '// { a\n/* } b */ int x = 1; const char * s = "{ )";\n#define M(a) { a }\nchar c = \'{\';\n'
        masked = cpp_source_scan.mask_source(text)
        self.assertNotIn("{", masked)
        self.assertNotIn("}", masked)
        self.assertEqual(text.count("\n"), masked.count("\n"))
        self.assertEqual(len(text), len(masked))

    def test_mask_handles_raw_string_and_digit_separator(self):
        text = 'auto raw = R"x( } { )" )x"; int big = 1\'000\'000; char c = \'a\';\n'
        masked = cpp_source_scan.mask_source(text)
        self.assertNotIn("{", masked)
        self.assertIn("1'000'000", masked)

    def test_finds_free_member_and_namespaced_functions(self):
        text = (
            "namespace util {\nint add_values(int first_value, int second_value)\n{\n    return first_value;\n}\n}\n"
            "void owner_t::run_task() const\n{\n}\n"
            "class owner_t {\npublic:\n    int inline_getter() const { return 1; }\n};\n")
        self.assertEqual(["add_values", "owner_t::run_task", "inline_getter"], self.names(text))

    def test_constructor_with_initializer_list_is_one_function(self):
        text = "owner_t::owner_t(int count)\n    : m_count{count}, m_other(2), m_list{1, 2}\n{\n    call_it();\n}\n"
        scan = cpp_source_scan.analyze(text)
        self.assertEqual(["owner_t::owner_t"], [function.name for function in scan.functions])
        self.assertEqual(1, len(scan.functions[0].params))
        self.assertEqual(3, scan.functions[0].open_line)

    def test_operators_templates_and_trailing_return(self):
        text = (
            "bool owner_t::operator==(const owner_t & other) const\n{\n    return true;\n}\n"
            "template <typename value_t>\nvalue_t pick_value(value_t first_value)\n{\n    return first_value;\n}\n"
            "auto compute_total(int count) -> std::vector<int>\n{\n    return {};\n}\n"
            "void noexcept_task() noexcept\n{\n}\n")
        self.assertEqual(["owner_t::operator__", "pick_value", "compute_total", "noexcept_task"], self.names(text))

    def test_declarations_and_defaulted_members_are_not_functions(self):
        text = (
            "class owner_t {\n    owner_t() = default;\n    void run_task(int first_value);\n"
            "    int m_count{5};\n    std::function<void()> m_callback = [] { call_it(); };\n};\n"
            "enum class kind_t { first, second };\nstruct point_t { int left; int right; };\n")
        self.assertEqual([], self.names(text))

    def test_macro_style_test_case_is_a_function(self):
        text = 'TEST_CASE("owner_t::run_task, does it", "[u]")\n{\n    REQUIRE(true);\n}\n'
        functions = cpp_source_scan.analyze(text).functions
        self.assertEqual(["TEST_CASE"], [function.name for function in functions])
        self.assertEqual(2, len(functions[0].params))

    def test_braces_in_strings_and_comments_do_not_split_a_function(self):
        text = 'void run_task()\n{\n    log("}");\n    // }\n    call_it();\n}\nvoid other_task()\n{\n}\n'
        self.assertEqual(["run_task", "other_task"], self.names(text))

    def test_template_arguments_and_default_values_stay_one_argument(self):
        text = "void run_task(std::map<int, std::pair<int, int>> pairs, int count = compute(1, 2))\n{\n}\n"
        self.assertEqual(2, len(cpp_source_scan.analyze(text).functions[0].params))

    def test_function_pairing_follows_signature_then_name(self):
        old = cpp_source_scan.analyze("void run_task(int first_value)\n{\n}\nvoid other_task()\n{\n}\n")
        new = cpp_source_scan.analyze("void run_task(int first_value, int second_value)\n{\n}\nvoid other_task()\n{\n}\n")
        pairs = cpp_source_scan.pair_functions(old, new)
        self.assertEqual(["run_task", "other_task"], [old_function.name for _, old_function in pairs])

    def test_lines_added_reports_inserted_and_replaced_lines(self):
        self.assertEqual({2, 3}, cpp_source_scan.lines_added("a\nb\nc\n", "a\nx\ny\nb\nc\n"))
        self.assertEqual({2}, cpp_source_scan.lines_added("a\nb\nc\n", "a\nz\nc\n"))
        self.assertEqual(set(), cpp_source_scan.lines_added("a\nb\n", "a\n"))


class FileLengthTests(unittest.TestCase):
    def lines(self, count):
        return "int value;\n" * count

    def test_values_up_to_the_limit_pass(self):
        for count in (1, 500, 999, 1000):
            self.assertEqual([], problems(check_file_length, "", self.lines(count)), count)

    def test_values_over_the_limit_are_reported_for_a_new_file(self):
        for count in (1001, 1002, 5000):
            self.assertEqual(1, len(problems(check_file_length, "", self.lines(count))), count)

    def test_existing_long_file_may_not_grow(self):
        for grown in (1301, 1302, 1400):
            self.assertEqual(1, len(problems(check_file_length, self.lines(1300), self.lines(grown))), grown)

    def test_existing_long_file_may_stay_or_shrink(self):
        for same in (1300, 1299, 1100):
            self.assertEqual([], problems(check_file_length, self.lines(1300), self.lines(same)), same)

    def test_file_crossing_the_limit_is_reported(self):
        self.assertEqual(1, len(problems(check_file_length, self.lines(990), self.lines(1001))))


class FunctionLengthTests(unittest.TestCase):
    def test_lengths_up_to_the_limit_pass(self):
        for inner in (0, 1, 10, 47, 48):
            self.assertEqual([], problems(check_function_length, "", function_text("run_task", inner)), inner)

    def test_lengths_over_the_limit_are_reported(self):
        for inner in (49, 50, 51, 200):
            self.assertEqual(1, len(problems(check_function_length, "", function_text("run_task", inner))), inner)

    def test_report_names_the_function_and_length(self):
        message = problems(check_function_length, "", function_text("run_task", 60))[0][1]
        self.assertIn("run_task has 62 lines (limit 50", message)

    def test_existing_long_function_may_not_grow(self):
        for grown in (61, 62, 90):
            self.assertEqual(1, len(problems(check_function_length, function_text("run_task", 60), function_text("run_task", grown))), grown)

    def test_existing_long_function_may_change_in_place_or_shrink(self):
        edited = function_text("run_task", 60).replace("call_5", "call_x")
        self.assertEqual([], problems(check_function_length, function_text("run_task", 60), edited))
        for smaller in (59, 55, 52):
            self.assertEqual([], problems(check_function_length, function_text("run_task", 60), function_text("run_task", smaller)), smaller)

    def test_untouched_long_function_is_not_reported(self):
        old = function_text("run_task", 70) + "int one;\n"
        new = function_text("run_task", 70) + "int two;\n"
        self.assertEqual([], problems(check_function_length, old, new))

    def test_body_text_with_braces_in_strings_counts_by_lines(self):
        text = 'void run_task()\n{\n' + '    log("}");\n' * 49 + "}\n"
        self.assertEqual(1, len(problems(check_function_length, "", text)))


class ArgumentCountTests(unittest.TestCase):
    def function(self, count, name="run_task", tail=""):
        params = ", ".join(f"int value_{index}" for index in range(count))
        return f"void {name}({params}){tail}\n{{\n    call_it();\n}}\n"

    def test_up_to_two_arguments_pass(self):
        for count in (0, 1, 2):
            self.assertEqual([], problems(check_argument_count, "", self.function(count)), count)

    def test_three_or_more_arguments_are_reported(self):
        for count in (3, 4, 7):
            self.assertEqual(1, len(problems(check_argument_count, "", self.function(count))), count)

    def test_override_and_macro_are_skipped(self):
        self.assertEqual([], problems(check_argument_count, "", self.function(4, "view_t::paintEvent", " override")))
        self.assertEqual([], problems(check_argument_count, "", 'TEMPLATE_TEST_CASE("a", "[u]", int, long)\n{\n}\n'))

    def test_existing_function_may_keep_or_reduce_its_arguments(self):
        old = self.function(5)
        self.assertEqual([], problems(check_argument_count, old, old.replace("call_it", "call_other")))
        self.assertEqual([], problems(check_argument_count, old, self.function(4)))
        self.assertEqual([], problems(check_argument_count, old, self.function(3)))

    def test_existing_function_may_not_gain_arguments(self):
        self.assertEqual(1, len(problems(check_argument_count, self.function(2), self.function(3))))
        self.assertEqual(1, len(problems(check_argument_count, self.function(4), self.function(5))))

    def test_constructor_with_initializer_list_is_counted(self):
        text = "owner_t::owner_t(int a_value, int b_value, int c_value)\n    : m_first(a_value)\n{\n}\n"
        self.assertEqual(1, len(problems(check_argument_count, "", text)))

    def test_unchanged_three_argument_function_elsewhere_in_file_is_ignored(self):
        old = self.function(3, "other_task") + "int one;\n"
        self.assertEqual([], problems(check_argument_count, old, old.replace("one", "two")))


class NestingDepthTests(unittest.TestCase):
    def test_depths_up_to_the_limit_pass(self):
        for levels in (0, 1, 2, 3):
            self.assertEqual([], problems(check_nesting_depth, "", nested_text(levels)), levels)

    def test_deeper_blocks_are_reported(self):
        for levels in (4, 5, 6):
            self.assertEqual(levels - 2, len(problems(check_nesting_depth, "", nested_text(levels))), levels)

    def test_else_if_chain_does_not_nest(self):
        text = "void run_task(int value)\n{\n    if (value == 1) {\n        a();\n    } else if (value == 2) {\n        b();\n    } else if (value == 3) {\n        c();\n    } else {\n        d();\n    }\n}\n"
        self.assertEqual([], problems(check_nesting_depth, "", text))

    def test_loops_switch_try_and_lambda_count(self):
        text = (
            "void run_task()\n{\n    for (;;) {\n        while (x1()) {\n            switch (x2()) {\n"
            "            case 1: {\n                call_it();\n                break;\n            }\n            }\n        }\n    }\n}\n")
        self.assertEqual(0, len(problems(check_nesting_depth, "", text)))
        deeper = text.replace("call_it();", "try { call_it(); } catch (...) { }").replace("try {", "try\n{")
        self.assertGreaterEqual(len(problems(check_nesting_depth, "", deeper)), 1)

    def test_lambda_in_loops_counts_as_a_level(self):
        text = "void run_task()\n{\n    for (a1 : b1) {\n        if (c1) {\n            run([&] {\n                for (d1 : e1) {\n                    f1();\n                }\n            });\n        }\n    }\n}\n"
        self.assertEqual(2, len(problems(check_nesting_depth, "", text)))

    def test_plain_scope_and_brace_initializer_do_not_count(self):
        text = "void run_task()\n{\n    if (a1()) {\n        if (b1()) {\n            if (c1()) {\n                {\n                    std::vector<int> list{1, 2};\n                }\n            }\n        }\n    }\n}\n"
        self.assertEqual([], problems(check_nesting_depth, "", text))

    def test_existing_deep_code_may_be_edited_but_not_deepened(self):
        self.assertEqual([], problems(check_nesting_depth, nested_text(5), nested_text(5, "other();")))
        self.assertEqual(2, len(problems(check_nesting_depth, nested_text(3), nested_text(4))))

    def test_braces_in_strings_and_comments_do_not_count(self):
        text = 'void run_task()\n{\n    if (a1()) {\n        if (b1()) {\n            if (c1()) {\n                log("{ { {"); // { {\n            }\n        }\n    }\n}\n'
        self.assertEqual([], problems(check_nesting_depth, "", text))


class NameLengthTests(unittest.TestCase):
    def local(self, name):
        return f"void run_task()\n{{\n    int {name} = 0;\n}}\n"

    def test_names_shorter_than_five_are_reported(self):
        for name in ("x", "ab", "abc", "abcd", "m_a"):
            self.assertEqual(1, len(problems(check_name_length, "", self.local(name))), name)

    def test_names_of_five_or_more_pass(self):
        for name in ("abcde", "abcdef", "total_count_of_rows"):
            self.assertEqual([], problems(check_name_length, "", self.local(name)), name)

    def test_parameters_functions_and_loop_variables(self):
        self.assertEqual(1, len(problems(check_name_length, "", "void run_task(int val)\n{\n}\n")))
        self.assertEqual(1, len(problems(check_name_length, "", "void run()\n{\n}\n")))
        self.assertEqual(1, len(problems(check_name_length, "", "void run_task()\n{\n    for (const auto & row : rows_list) {\n        call_it();\n    }\n}\n")))
        self.assertEqual(1, len(problems(check_name_length, "", "void run_task()\n{\n    auto handle = [](int val) {\n        return val;\n    };\n}\n")))
        self.assertEqual(2, len(problems(check_name_length, "", "struct point_t {\n    int left;\n    int top;\n    int width_value;\n};\n")))

    def test_expressions_are_not_declarations(self):
        for statement in ("return a * b;", "total_count = left * right;", "call_it(a, b);", "throw err;", "delete ptr;", "x++;"):
            text = f"void run_task()\n{{\n    {statement}\n}}\n"
            self.assertEqual([], problems(check_name_length, "", text), statement)

    def test_allowed_names(self):
        self.assertEqual([], problems(check_name_length, "", "int main()\n{\n    return 0;\n}\n"))
        self.assertEqual([], problems(check_name_length, "", "class QUrl;\n"))
        self.assertEqual([], problems(check_name_length, "", "class view_t {\n    QVariant data(int role_value) const override;\n};\n"))
        self.assertEqual([], problems(check_name_length, "", "QVariant model_t::data(int role_value) const\n{\n    return {};\n}\n"))
        self.assertEqual([], problems(check_name_length, "", 'TEST_CASE("a", "[u]")\n{\n    REQUIRE(true);\n}\n'))

    def test_type_and_alias_names(self):
        self.assertEqual(1, len(problems(check_name_length, "", "struct pt\n{\n    int left_value;\n};\n")))
        self.assertEqual(1, len(problems(check_name_length, "", "using id = int;\n")))

    def test_existing_short_name_is_grandfathered_but_a_new_one_is_not(self):
        old = self.local("x")
        self.assertEqual([], problems(check_name_length, old, old.replace("0", "1")))
        self.assertEqual([], problems(check_name_length, old, old + "int total_count = 1;\n"))
        self.assertEqual(1, len(problems(check_name_length, old, old.replace("    int x = 0;\n", "    int x = 0;\n    int y = 1;\n"))))

    def test_moved_line_with_same_short_name_is_not_new(self):
        old = "void run_task()\n{\n    int x = 0;\n    call_it();\n}\n"
        new = "void run_task()\n{\n    call_it();\n    int x = 0;\n}\n"
        self.assertEqual([], problems(check_name_length, old, new))


class StagedRepoTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        ignored = subprocess.run(["git", "-C", repo_root, "check-ignore", "-q", ".agents/tmp/x"], check=False)
        if ignored.returncode != 0:
            raise RuntimeError(".agents/tmp is not git-ignored; refusing to create a test repo there")
        for name in ("GIT_DIR", "GIT_INDEX_FILE", "GIT_WORK_TREE"):
            os.environ.pop(name, None)
        os.environ.pop("YAMPT_ALLOW_DELETIONS", None)
        cls.work = os.path.join(repo_root, ".agents", "tmp", f"source-check-tests-{os.getpid()}")
        shutil.rmtree(cls.work, ignore_errors=True)
        os.makedirs(os.path.join(cls.work, "scripts", "source-code-checks"))
        for name in os.listdir(checks_folder):
            if name.endswith((".py", ".ps1")):
                shutil.copyfile(os.path.join(checks_folder, name), os.path.join(cls.work, "scripts", "source-code-checks", name))
        cls.git("init", "-q")
        cls.write("source/base.cpp", function_text("existing_task", 60))
        cls.git("add", "-A")
        cls.git("-c", "user.name=test", "-c", "user.email=test@example.invalid", "commit", "-q", "-m", "base")

    @classmethod
    def tearDownClass(cls):
        expected = os.path.join(repo_root, ".agents", "tmp") + os.sep
        if cls.work.startswith(expected) and os.path.basename(cls.work).startswith("source-check-tests-"):
            shutil.rmtree(cls.work, ignore_errors=True)

    @classmethod
    def git(cls, *arguments):
        result = subprocess.run(["git", "-C", cls.work] + list(arguments), capture_output=True, text=True, check=False)
        if result.returncode != 0:
            raise RuntimeError(f"git {' '.join(arguments)} failed: {result.stderr}")
        return result.stdout

    @classmethod
    def write(cls, relative, text):
        full = os.path.join(cls.work, relative)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)

    def setUp(self):
        self.git("reset", "-q", "--hard", "HEAD")
        self.git("clean", "-fdq", "--", "source")

    def run_checker(self, name):
        result = subprocess.run(
            [sys.executable, os.path.join(checks_folder, name + ".py"), "--repo-root", self.work],
            capture_output=True, text=True, check=False)
        return result.returncode, result.stdout

    def stage(self, relative, text):
        self.write(relative, text)
        self.git("add", relative)

    def test_clean_change_passes_every_checker(self):
        self.stage("source/new_file.cpp", function_text("fresh_task", 10))
        for name in checker_names:
            code, output = self.run_checker(name)
            self.assertEqual(0, code, f"{name}: {output}")
            self.assertIn(f"{name}: problems=0", output)

    def test_each_checker_reports_path_and_line_of_a_violation(self):
        cases = {
            "check_file_length": "int value;\n" * 1001,
            "check_function_length": function_text("long_task", 60),
            "check_argument_count": "void many(int first_value, int second_value, int third_value)\n{\n}\n",
            "check_nesting_depth": nested_text(4),
            "check_name_length": "void run_task()\n{\n    int x = 0;\n}\n",
        }
        for name, text in cases.items():
            self.stage("source/bad_file.cpp", text)
            code, output = self.run_checker(name)
            self.assertEqual(1, code, f"{name}: {output}")
            self.assertRegex(output, r"source/bad_file\.cpp:\d+: ")
            self.git("reset", "-q", "--", "source/bad_file.cpp")

    def test_editing_an_existing_long_function_in_place_passes(self):
        self.stage("source/base.cpp", function_text("existing_task", 60).replace("call_7", "call_x"))
        for name in checker_names:
            code, output = self.run_checker(name)
            self.assertEqual(0, code, f"{name}: {output}")

    def test_growing_an_existing_long_function_is_reported(self):
        self.stage("source/base.cpp", function_text("existing_task", 61))
        code, output = self.run_checker("check_function_length")
        self.assertEqual(1, code, output)

    def test_non_cpp_files_are_ignored(self):
        self.stage("notes.md", "int x = 0;\n" * 1500)
        for name in checker_names:
            self.assertEqual(0, self.run_checker(name)[0], name)

    def test_check_staged_changes_runs_the_limit_checkers(self):
        script = os.path.join(self.work, "scripts", "source-code-checks", "check_staged_changes.ps1")
        self.stage("source/bad_file.cpp", "void many(int first_value, int second_value, int third_value)\n{\n}\n")
        result = subprocess.run(
            ["powershell", "-NoProfile", "-File", script, "-RepoRoot", self.work], capture_output=True, text=True, check=False)
        self.assertEqual(1, result.returncode, result.stdout + result.stderr)
        self.assertIn("check_argument_count.py", result.stdout)
        self.git("reset", "-q", "--", "source/bad_file.cpp")
        self.stage("source/good_file.cpp", function_text("fresh_task", 5))
        result = subprocess.run(
            ["powershell", "-NoProfile", "-File", script, "-RepoRoot", self.work], capture_output=True, text=True, check=False)
        self.assertEqual(0, result.returncode, result.stdout + result.stderr)


class SelfCheckTests(unittest.TestCase):
    def test_every_checker_self_check_passes(self):
        for name in checker_names:
            result = subprocess.run(
                [sys.executable, os.path.join(checks_folder, name + ".py"), "--self-check"], capture_output=True, text=True, check=False)
            self.assertEqual(0, result.returncode, f"{name}: {result.stdout}{result.stderr}")
            self.assertIn(f"{name} self-check: ok", result.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=1)

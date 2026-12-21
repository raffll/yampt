#pragma once

#include "../editor/row_filter.hpp"
#include "../highlighter/highlight_coordinator.hpp"
#include <utility/domain_types.hpp>
#include <utility/status_types.hpp>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// Headless dump of the yTranslator panels for automated checks:
//   yTranslator --dump-state out.json --steps steps.json [--settings yTranslator.ini]
// Runs the real window logic without showing it: every step of the steps file drives the same code path as the user's
// action, and every dump step records the state of the panels. A working copy of the settings file is used, so nothing
// is written to the given settings file, and no dictionary is saved.
namespace translator_state_dump {

inline constexpr int exit_ok = 0;
inline constexpr int exit_failed = 1;
inline constexpr int exit_bad_options = 2;

struct options_t
{
	std::string output_path;
	std::string settings_path;
	std::string steps_path;
};

struct parse_result_t
{
	bool requested = false;
	std::optional<options_t> options;
	std::string error;
};

// Arguments as passed to main, the program path first. requested is false when --dump-state is absent.
parse_result_t parse(const std::vector<std::string> & arguments);

enum class step_kind_t
{
	open,
	select,
	type,
	commit,
	copy_original,
	set_status,
	set_untranslated,
	type_filter,
	status_filter,
	search,
	dump
};

struct step_t
{
	step_kind_t step_kind = step_kind_t::dump;
	std::string file_path;
	rec_type_t row_type = rec_type_t::unknown;
	std::string row_key;
	std::optional<std::string> text_value;
	status_t status = status_t::untranslated;
	std::string label;
	std::string dump_name;
	std::optional<bool> case_sensitive;
	std::optional<bool> regex;
	std::optional<bool> all_dicts;
	std::optional<std::set<search_column_t>> columns;
};

struct steps_result_t
{
	std::vector<step_t> steps;
	std::string error;
};

steps_result_t parse_steps(const std::string & json_text);

std::string_view step_name(step_kind_t step_kind);

std::string_view highlight_kind_name(highlight_kind_t highlight_kind);

// Returns the process exit code: 0 when every step ran and the file was written, 1 when the settings file is missing,
// a step failed or the file could not be written, 2 when the steps file is invalid.
int run(const options_t & options);

} // namespace translator_state_dump

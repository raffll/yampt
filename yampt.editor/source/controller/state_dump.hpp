#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <QJsonObject>

class view_tree_model_t;

// Headless dump of the record view for automated checks:
//   yEditor --dump-state out.json [--settings yEditor.ini] [--merge] --record TYPE:ID [--record TYPE:ID ...]
//           (--folder <path> | --restore-session | <plugin> [<plugin> ...])
// Runs the real yEditor workspace without showing it: the settings file the app reads (or --settings), Open Folder
// (or the given plugins in order), Create Merged Patch when --merge is given, and the record view of every
// requested record, read through the same model the window shows. --restore-session restores the plugins saved in the
// settings file the way the window does at start and saves the session back to that file. Without it nothing is
// written to disk except out.json.
namespace state_dump {

struct options_t
{
	std::string output_path;
	std::string settings_path;
	std::string folder;
	bool merge = false;
	bool session = false;
	std::vector<std::pair<std::string, std::string>> records;
	std::vector<std::string> plugins;
};

struct parse_result_t
{
	bool requested = false;
	std::optional<options_t> options;
	std::string error;
};

// Arguments as passed to main, the program path first. requested is false when --dump-state is absent.
parse_result_t parse(const std::vector<std::string> & arguments);

// The record view as the window shows it: the column headers and every visible row with its children, read through
// the model's item API, plus the conflict status the row colors come from.
QJsonObject record_view_to_json(const view_tree_model_t & model);

// Returns the process exit code: 0 when every step ran and every record was found, 1 when settings or a plugin could
// not be read, the merge failed, a record was not found or the file could not be written.
int run(const options_t & options);

} // namespace state_dump

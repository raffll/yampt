#pragma once

#include "app_process.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace translator_dump {

using json = nlohmann::json;

struct entry_spec_t
{
	std::string key_text;
	std::string old_text;
	std::string new_text;
	std::string status;
};

struct dump_result_t
{
	app_process::run_result_t process;
	json output;
};

class scenario_t
{
public:
	explicit scenario_t(const std::string & case_name);
	~scenario_t();

	scenario_t(const scenario_t &) = delete;
	scenario_t & operator=(const scenario_t &) = delete;

	std::string write_dictionary(const std::string & file_name, const json & chapters) const;
	std::string settings_path() const;
	std::string steps_path() const;
	std::string output_path() const;

	dump_result_t run(const json & steps) const;
	dump_result_t run_arguments(const std::vector<std::string> & arguments) const;

private:
	std::map<std::string, std::string> read_protected_files() const;

	std::filesystem::path m_folder;
};

json dictionary_entry(const entry_spec_t & spec);

json snapshot_of(const json & output, const std::string & dump_name);

} // namespace translator_dump

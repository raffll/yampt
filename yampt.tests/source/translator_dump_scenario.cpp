#include "translator_dump_scenario.hpp"

#include "test_temp.hpp"

#include <catch2/catch_all.hpp>

#include <fstream>
#include <iterator>
#include <sstream>

namespace translator_dump {

namespace {

constexpr const char * settings_file_name = "yTranslator.ini";
constexpr const char * dictionary_folder_name = "dictionaries";
constexpr const char * work_folder_name = "work";
constexpr const char * steps_file_name = "steps.json";
constexpr const char * output_file_name = "out.json";

std::string read_bytes(const std::filesystem::path & path)
{
	std::ifstream stream(path, std::ios::binary);
	return { std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>() };
}

void write_bytes(const std::filesystem::path & path, const std::string & content)
{
	std::ofstream stream(path, std::ios::binary);
	stream << content;
}

} // namespace

scenario_t::scenario_t(const std::string & case_name)
    : m_folder(test_temp::dir() / ("translator_dump_" + case_name))
{
	std::filesystem::remove_all(m_folder);
	std::filesystem::create_directories(m_folder / dictionary_folder_name);
	std::filesystem::create_directories(m_folder / work_folder_name);
	write_bytes(settings_path(), "[Language]\nNativeLanguage=pl\nForeignLanguage=en\n");
}

scenario_t::~scenario_t()
{
	std::error_code error_code;
	std::filesystem::remove_all(m_folder, error_code);
}

std::string scenario_t::write_dictionary(const std::string & file_name, const json & chapters) const
{
	const auto path = m_folder / dictionary_folder_name / file_name;
	write_bytes(path, chapters.dump(2));
	return path.generic_string();
}

std::string scenario_t::settings_path() const
{
	return (m_folder / work_folder_name / settings_file_name).string();
}

std::string scenario_t::steps_path() const
{
	return (m_folder / work_folder_name / steps_file_name).string();
}

std::string scenario_t::output_path() const
{
	return (m_folder / work_folder_name / output_file_name).string();
}

std::map<std::string, std::string> scenario_t::read_protected_files() const
{
	std::map<std::string, std::string> files;
	files[settings_file_name] = read_bytes(settings_path());
	for (const auto & entry : std::filesystem::directory_iterator(m_folder / dictionary_folder_name))
		files[entry.path().filename().string()] = read_bytes(entry.path());

	return files;
}

dump_result_t scenario_t::run_arguments(const std::vector<std::string> & arguments) const
{
	const auto before = read_protected_files();
	dump_result_t result;
	result.process = app_process::run("yTranslator", arguments);
	INFO(result.process.output);
	CHECK(result.process.finished);
	CHECK(read_protected_files() == before);
	if (std::filesystem::exists(output_path()))
		result.output = json::parse(read_bytes(output_path()));

	return result;
}

dump_result_t scenario_t::run(const json & steps) const
{
	write_bytes(steps_path(), json { { "steps", steps } }.dump(2));
	return run_arguments({ "--dump-state", output_path(), "--steps", steps_path(), "--settings", settings_path() });
}

json dictionary_entry(const entry_spec_t & spec)
{
	return { { "key", spec.key_text }, { "old", spec.old_text }, { "new", spec.new_text }, { "status", spec.status } };
}

json snapshot_of(const json & output, const std::string & dump_name)
{
	for (const auto & step : output.at("steps"))
	{
		if (step.value("name", "") == dump_name)
			return step.at("snapshot");
	}

	FAIL("no dump step named " << dump_name);
	return {};
}

} // namespace translator_dump

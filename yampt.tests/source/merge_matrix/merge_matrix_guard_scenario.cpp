#include "merge_matrix/merge_matrix_guard_scenario.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "test_temp.hpp"
#include <scanner/auto_merge.hpp>
#include <scanner/plugin_scan.hpp>
#include <filesystem>
#include <fstream>
namespace merge_matrix_guard_scenario {
namespace {
const char * const guard_filename = "guard_matrix_guard.esm";
const char * const merged_filename = "Merged Patch.esp";
constexpr size_t header_payload_size = 300;
constexpr size_t master_data_size = 8;
std::string plugin_filename(const scenario_t & scenario, size_t version)
{
	if (version == scenario.guard_index)
		return guard_filename;
	return "guard_matrix_" + std::to_string(version) + ".esm";
}
bool plugin_has_record(const scenario_t & scenario, size_t version)
{
	return version != scenario.guard_index || scenario.guard_defines_record;
}
void write_file(const std::filesystem::path & path, const std::string & bytes)
{
	std::ofstream file(path, std::ios::binary);
	file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}
std::vector<std::string> write_plugins(const scenario_t & scenario)
{
	const auto temp_dir = test_temp::dir();
	std::vector<std::string> filenames;
	for (size_t version = 0; version < scenario.contents.size(); ++version)
	{
		const auto record_bytes = plugin_has_record(scenario, version) ? scenario.contents[version] : std::string();
		const auto filename = plugin_filename(scenario, version);
		write_file(temp_dir / filename, make_plugin_bytes(filenames, record_bytes));
		filenames.push_back(filename);
	}
	return filenames;
}
std::string effective_after_merge(const scenario_t & scenario, const std::string * written)
{
	if (written != nullptr)
		return *written;
	for (size_t version = scenario.contents.size(); version > 0; --version)
	{
		if (plugin_has_record(scenario, version - 1))
			return scenario.contents[version - 1];
	}
	return {};
}
} // namespace
std::string make_plugin_bytes(const std::vector<std::string> & masters, const std::string & record_bytes)
{
	using merge_matrix_list_support::make_record;
	using merge_matrix_list_support::make_sub;
	auto body = make_sub("HEDR", std::string(header_payload_size, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", merge_matrix_list_support::make_text(master)) +
		        make_sub("DATA", std::string(master_data_size, '\0'));
	return make_record("TES3", body) + record_bytes;
}
scenario_result_t run_scenario(const scenario_t & scenario)
{
	const auto temp_dir = test_temp::dir();
	const auto filenames = write_plugins(scenario);
	plugin_scan_t scan;
	for (const auto & filename : filenames)
		scan.load_plugin((temp_dir / filename).string());
	scan.set_active_plugin(merged_filename);
	scan.rebuild_conflicts();
	auto_merge_t merge(scan);
	merge_config_t config;
	config.patch_plugins = { guard_filename };
	merge.set_config(config);
	merge.execute();
	scenario_result_t result;
	const auto * written = scan.find_active_content(scenario.record_type, scenario.record_id);
	if (written != nullptr)
		result.written_content = *written;
	result.effective_content = effective_after_merge(scenario, written);
	for (const auto & filename : filenames)
		std::filesystem::remove(temp_dir / filename);
	return result;
}
} // namespace merge_matrix_guard_scenario

#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/save_routing.hpp>
#include <decoder/sub_record_iter.hpp>
#include <scanner/auto_merge.hpp>
#include <scanner/merge_exclusions.hpp>
#include <scanner/plugin_scan.hpp>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

// End-to-end checks of every merge exclusion mode: each rule is tested on and off, and the merged patch is checked
// for the excluded data and for the excluded plugin in its master list. Synthetic plugins only.

static std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	uint32_t size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

static std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header;
	header += rec_type;
	uint32_t body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	uint32_t header1 = 0;
	header.append(reinterpret_cast<const char *>(&header1), 4);
	uint32_t flags = 0;
	header.append(reinterpret_cast<const char *>(&flags), 4);
	return header + subs;
}

static std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

static std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

static std::string make_header(const std::vector<std::string> & masters)
{
	auto body = make_sub("HEDR", std::string(300, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", make_string(master)) + make_sub("DATA", std::string(8, '\0'));
	return make_record("TES3", body);
}

static std::string make_npc(const std::string & npc_id, const std::string & name, uint32_t flag_value)
{
	return make_record(
	    "NPC_",
	    make_sub("NAME", make_string(npc_id)) + make_sub("FNAM", make_string(name)) +
	        make_sub("FLAG", make_uint32(flag_value)));
}

static std::string make_cell_data(uint32_t cell_flags, int32_t grid_x, int32_t grid_y)
{
	std::string result(12, '\0');
	std::memcpy(result.data(), &cell_flags, 4);
	std::memcpy(result.data() + 4, &grid_x, 4);
	std::memcpy(result.data() + 8, &grid_y, 4);
	return result;
}

static std::string make_exterior_cell(const std::string & region, const std::string & refs)
{
	return make_record(
	    "CELL",
	    make_sub("NAME", make_string("")) + make_sub("DATA", make_cell_data(0x00, 1, 1)) +
	        make_sub("RGNN", make_string(region)) + refs);
}

static std::string make_ref(uint32_t raw_frmr, const std::string & object_id)
{
	return make_sub("FRMR", make_uint32(raw_frmr)) + make_sub("NAME", make_string(object_id)) +
	       make_sub("DATA", std::string(24, '\0'));
}

static uint32_t read_npc_flag(const std::string & content)
{
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (view.type == "FLAG" && view.size == 4)
		{
			uint32_t value = 0;
			std::memcpy(&value, view.data, 4);
			return value;
		}
	}
	return 0;
}

static size_t count_sub_records(const std::string & content, const std::string & sub_type)
{
	size_t count = 0;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (view.type == sub_type)
			++count;
	}
	return count;
}

using plugin_files_t = std::vector<std::pair<std::string, std::string>>;

struct merged_patch_t
{
	std::vector<std::string> masters;
	std::vector<std::pair<std::string, std::string>> records;

	const std::string * find(const std::string & rec_type, const std::string & record_id) const
	{
		for (const auto & [key, content] : records)
		{
			if (key == rec_type + ":" + record_id)
				return &content;
		}
		return nullptr;
	}

	bool has_master(const std::string & filename) const
	{
		return std::find(masters.begin(), masters.end(), filename) != masters.end();
	}
};

// Loads the plugins in order, runs the auto-merge with the rules, then builds the master list and rebases the cell
// references the way saving the merged patch does.
static merged_patch_t merge_plugins(const plugin_files_t & files, const std::vector<exclude_rule_t> & rules)
{
	namespace fs = std::filesystem;

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		const auto path = (test_temp::dir() / name).string();
		std::ofstream file(path, std::ios::binary);
		file.write(body.data(), static_cast<std::streamsize>(body.size()));
		file.close();
		scan.load_plugin(path);
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	merge_config_t config;
	config.exclusions.set_rules(rules);
	auto_merge_t merge(scan);
	merge.set_config(config);
	merge.execute();
	scan.rebuild_conflicts();

	std::vector<std::vector<int>> entry_plugin_indices;
	for (const auto & entry : scan.entries())
	{
		auto & indices = entry_plugin_indices.emplace_back();
		for (const auto & version : entry.versions)
			indices.push_back(version.plugin_idx);
	}

	std::vector<std::string> filenames;
	int active_index = -1;
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
	{
		filenames.push_back(scan.plugin_filename(i));
		if (scan.is_active_plugin(i))
			active_index = i;
	}

	std::vector<int> owner_indices;
	for (const auto & owner : scan.active_ref_owner_files())
	{
		for (int i = 0; i < static_cast<int>(filenames.size()); ++i)
		{
			if (filenames[i] == owner)
				owner_indices.push_back(i);
		}
	}

	merged_patch_t patch;
	for (const int index : save_routing::select_merge_master_indices(
	         { entry_plugin_indices, filenames, config.exclusions, active_index, owner_indices }))
		patch.masters.push_back(filenames[index]);

	scan.rebase_active_masters(patch.masters);

	for (size_t i = 0; i < scan.active_record_count(); ++i)
		patch.records.emplace_back(
		    scan.active_record_type(i) + ":" + scan.active_record_id(i), scan.active_record_content(i));

	for (const auto & [name, body] : files)
		fs::remove(test_temp::dir() / name);

	return patch;
}

// M.esm places guard and other_npc. A, B and C each set one FLAG bit on both, so the merge combines the bits. A also
// renames guard, which only A does.
static plugin_files_t npc_plugins()
{
	const std::vector<std::string> masters { "yampt_xm_m.esm" };
	return {
		{ "yampt_xm_m.esm", make_header({}) + make_npc("guard", "Guard", 0) + make_npc("other_npc", "Other", 0) },
		{ "yampt_xm_a.esp",
		  make_header(masters) + make_npc("guard", "Renamed By A", 0x1) + make_npc("other_npc", "Other", 0x1) },
		{ "yampt_xm_b.esp",
		  make_header(masters) + make_npc("guard", "Guard", 0x2) + make_npc("other_npc", "Other", 0x2) },
		{ "yampt_xm_c.esp",
		  make_header(masters) + make_npc("guard", "Guard", 0x4) + make_npc("other_npc", "Other", 0x4) },
	};
}

TEST_CASE("auto_merge_t::execute, file rule keeps the plugin's data and the plugin itself out of the merged patch", "[i]")
{
	const auto files = npc_plugins();

	const auto without_rule = merge_plugins(files, {});
	REQUIRE(without_rule.find("NPC_", "guard") != nullptr);
	CHECK(read_npc_flag(*without_rule.find("NPC_", "guard")) == 0x7);
	CHECK(without_rule.find("NPC_", "guard")->find("Renamed By A") != std::string::npos);
	CHECK(without_rule.has_master("yampt_xm_a.esp"));

	const auto with_rule = merge_plugins(files, { { exclude_kind_t::file, "yampt_xm_a.esp" } });
	REQUIRE(with_rule.find("NPC_", "guard") != nullptr);
	CHECK(read_npc_flag(*with_rule.find("NPC_", "guard")) == 0x6);
	CHECK(with_rule.find("NPC_", "guard")->find("Renamed By A") == std::string::npos);
	CHECK_FALSE(with_rule.has_master("yampt_xm_a.esp"));
	CHECK(with_rule.has_master("yampt_xm_m.esm"));
}

TEST_CASE("auto_merge_t::execute, file rule matches the plugin name case-insensitively", "[i]")
{
	const auto with_rule = merge_plugins(npc_plugins(), { { exclude_kind_t::file, "YAMPT_XM_A.ESP" } });

	REQUIRE(with_rule.find("NPC_", "guard") != nullptr);
	CHECK(read_npc_flag(*with_rule.find("NPC_", "guard")) == 0x6);
	CHECK_FALSE(with_rule.has_master("yampt_xm_a.esp"));
}

TEST_CASE("auto_merge_t::execute, record ID rule keeps only the matching record out of the merged patch", "[i]")
{
	const auto files = npc_plugins();
	const exclude_rule_t rule { exclude_kind_t::record_id, merge_exclusions::anchored_id_token("guard") };

	const auto without_rule = merge_plugins(files, {});
	CHECK(without_rule.find("NPC_", "guard") != nullptr);
	CHECK(without_rule.find("NPC_", "other_npc") != nullptr);

	const auto with_rule = merge_plugins(files, { rule });
	CHECK(with_rule.find("NPC_", "guard") == nullptr);
	REQUIRE(with_rule.find("NPC_", "other_npc") != nullptr);
	CHECK(read_npc_flag(*with_rule.find("NPC_", "other_npc")) == 0x7);
}

TEST_CASE("auto_merge_t::execute, record type rule keeps every record of the type out of the merged patch", "[i]")
{
	const auto files = npc_plugins();

	const auto without_rule = merge_plugins(files, {});
	CHECK(without_rule.find("NPC_", "guard") != nullptr);
	CHECK(without_rule.find("NPC_", "other_npc") != nullptr);

	const auto with_rule = merge_plugins(files, { { exclude_kind_t::record_type, "NPC_" } });
	CHECK(with_rule.find("NPC_", "guard") == nullptr);
	CHECK(with_rule.find("NPC_", "other_npc") == nullptr);
	CHECK(with_rule.records.empty());
}

TEST_CASE("auto_merge_t::execute, sub-record rule leaves only that sub-record out of the merged record", "[i]")
{
	const auto files = npc_plugins();

	const auto without_rule = merge_plugins(files, {});
	REQUIRE(without_rule.find("NPC_", "guard") != nullptr);
	CHECK(count_sub_records(*without_rule.find("NPC_", "guard"), "FNAM") == 1);

	const auto with_rule = merge_plugins(files, { { exclude_kind_t::sub_record, "NPC_:FNAM" } });
	REQUIRE(with_rule.find("NPC_", "guard") != nullptr);
	const auto & guard = *with_rule.find("NPC_", "guard");
	CHECK(count_sub_records(guard, "FNAM") == 0);
	CHECK(guard.find("Renamed By A") == std::string::npos);
	CHECK(read_npc_flag(guard) == 0x7);
	CHECK(with_rule.has_master("yampt_xm_a.esp"));
}

TEST_CASE("auto_merge_t::execute, excluded groundcover plugin is not a master and adds no cell references", "[i]")
{
	const std::vector<std::string> masters { "yampt_xg_m.esm" };
	const plugin_files_t files {
		{ "yampt_xg_m.esm", make_header({}) + make_exterior_cell("Region 1", "") },
		{ "yampt_xg_a.esp", make_header(masters) + make_exterior_cell("Region 2", "") },
		{ "yampt_xg_grass.esp",
		  make_header(masters) + make_exterior_cell("Region 1", make_ref(1, "grass_01") + make_ref(2, "grass_02")) },
		{ "yampt_xg_b.esp", make_header(masters) + make_exterior_cell("Region 1", "") },
	};

	const auto without_rule = merge_plugins(files, {});
	REQUIRE(without_rule.find("CELL", "GRID[1,1]") != nullptr);
	CHECK(without_rule.find("CELL", "GRID[1,1]")->find("Region 2") != std::string::npos);

	const auto with_rule = merge_plugins(files, { { exclude_kind_t::file, "yampt_xg_grass.esp" } });
	REQUIRE(with_rule.find("CELL", "GRID[1,1]") != nullptr);
	const auto & cell = *with_rule.find("CELL", "GRID[1,1]");
	CHECK(cell.find("Region 2") != std::string::npos);
	CHECK(count_sub_records(cell, "FRMR") == 0);
	CHECK(cell.find("grass_0") == std::string::npos);
	CHECK_FALSE(with_rule.has_master("yampt_xg_grass.esp"));
	CHECK(with_rule.has_master("yampt_xg_m.esm"));
	CHECK(with_rule.has_master("yampt_xg_a.esp"));
}

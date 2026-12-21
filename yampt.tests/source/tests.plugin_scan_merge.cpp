#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <patcher/patch_builder.hpp>
#include <scanner/auto_merge.hpp>
#include <scanner/dialogue_arranger.hpp>
#include <scanner/leveled_list_merge.hpp>
#include <scanner/merge_lock_set.hpp>
#include <scanner/plugin_scan.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
#include <utility/string_utils.hpp>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>

static std::string make_sub_record(const std::string & sub_id, const std::string & content)
{
	std::string result;
	result += sub_id;
	result += domain_types::convert_uint_to_string_byte_array(content.size());
	result += content;
	return result;
}

static std::string make_record(const std::string & rec_id, const std::string & sub_records)
{
	std::string header;
	header += rec_id;
	header += domain_types::convert_uint_to_string_byte_array(sub_records.size());
	header += domain_types::convert_uint_to_string_byte_array(0);
	header += domain_types::convert_uint_to_string_byte_array(0);
	return header + sub_records;
}

static std::string make_tes3_record()
{
	return make_record("TES3", make_sub_record("HEDR", std::string(300, '\0')));
}

static std::string make_intv(uint16_t level)
{
	return std::string(reinterpret_cast<const char *>(&level), 2);
}

static std::string make_levi_record(
    const std::string & list_name,
    uint32_t flags,
    uint8_t chance_none,
    const std::vector<std::pair<std::string, uint16_t>> & items)
{
	std::string body;
	body += make_sub_record("NAME", list_name + '\0');

	std::string data_content(4, '\0');
	std::memcpy(&data_content[0], &flags, 4);
	body += make_sub_record("DATA", data_content);

	std::string nnam_content(1, '\0');
	nnam_content[0] = static_cast<char>(chance_none);
	body += make_sub_record("NNAM", nnam_content);

	uint32_t item_count = static_cast<uint32_t>(items.size());
	std::string indx_content(4, '\0');
	std::memcpy(&indx_content[0], &item_count, 4);
	body += make_sub_record("INDX", indx_content);

	for (const auto & [item_id, level] : items)
	{
		body += make_sub_record("INAM", item_id + '\0');
		body += make_sub_record("INTV", make_intv(level));
	}

	return make_record("LEVI", body);
}

static std::string get_temp_path(const std::string & filename)
{
	return (test_temp::dir() / filename).string();
}

static void write_binary_file(const std::string & path, const std::string & content)
{
	std::ofstream file(path, std::ios::binary);
	file.write(content.data(), content.size());
}

static std::vector<std::pair<std::string, uint16_t>> extract_items_from_content(const std::string & content)
{
	std::vector<std::pair<std::string, uint16_t>> items;
	size_t pos = 16;
	std::string current_id;

	while (pos + 8 <= content.size())
	{
		std::string sub_type = content.substr(pos, 4);
		uint32_t sub_size = 0;
		std::memcpy(&sub_size, content.data() + pos + 4, 4);
		if (sub_size == 0)
			sub_size = 1;

		if (pos + 8 + sub_size > content.size())
			break;

		if (sub_type == "INAM" || sub_type == "CNAM")
		{
			std::string raw(content.data() + pos + 8, sub_size);
			current_id = string_utils::erase_null_chars(raw);
		}
		else if (sub_type == "INTV" && !current_id.empty())
		{
			uint16_t level = 0;
			if (sub_size >= 2)
				std::memcpy(&level, content.data() + pos + 8, 2);
			items.push_back({ current_id, level });
			current_id.clear();
		}

		pos += 8 + sub_size;
	}

	return items;
}

static std::string find_sub_record(const std::string & content, const std::string & target_type)
{
	size_t pos = 16;

	while (pos + 8 <= content.size())
	{
		std::string sub_type = content.substr(pos, 4);
		uint32_t sub_size = 0;
		std::memcpy(&sub_size, content.data() + pos + 4, 4);
		if (sub_size == 0)
			sub_size = 1;

		if (pos + 8 + sub_size > content.size())
			break;

		if (sub_type == target_type)
			return std::string(content.data() + pos + 8, sub_size);

		pos += 8 + sub_size;
	}

	return {};
}

struct merge_test_fixture_t
{
	plugin_scan_t scan;
	std::string master_path;
	std::string plugin_path;

	merge_test_fixture_t(const std::string & master_levi, const std::string & plugin_levi)
	{
		master_path = get_temp_path("yampt_merge_test_master.esm");
		plugin_path = get_temp_path("yampt_merge_test_plugin.esp");

		std::string master_file = make_tes3_record() + master_levi;
		std::string plugin_file = make_tes3_record() + plugin_levi;

		write_binary_file(master_path, master_file);
		write_binary_file(plugin_path, plugin_file);

		scan.load_plugin(master_path);
		scan.load_plugin(plugin_path);
		scan.set_active_plugin("Merged Patch.esp");
	}

	~merge_test_fixture_t()
	{
		std::filesystem::remove(master_path);
		std::filesystem::remove(plugin_path);
	}

	conflict_entry_t make_conflict(const std::string & list_name)
	{
		conflict_entry_t entry;
		entry.rec_type = "LEVI";
		entry.record_id = list_name;

		record_version_t master_ver;
		master_ver.plugin_idx = 0;
		master_ver.record_index = 1;
		entry.versions.push_back(master_ver);

		record_version_t plugin_ver;
		plugin_ver.plugin_idx = 1;
		plugin_ver.record_index = 1;
		entry.versions.push_back(plugin_ver);

		return entry;
	}

	const std::string & merged_content()
	{
		return scan.active_record_content(0);
	}

	void merge_leveled_list(const conflict_entry_t & entry)
	{
		std::vector<std::string> version_contents;
		for (const auto & ver : entry.versions)
			version_contents.push_back(scan.read_record_content(ver.plugin_idx, ver.record_index));

		merge_input_t input;
		input.rec_type = entry.rec_type;
		input.record_id = entry.record_id;
		input.version_contents = std::move(version_contents);

		const auto result = leveled_list_merge_t::merge(input);
		if (!result.content.empty())
			scan.copy_record_to_active_raw(entry.rec_type, entry.record_id, result.content);
	}
};

TEST_CASE("leveled_list_merge_t::merge, additions-only preserving master", "[i]")
{
	auto master_levi = make_levi_record(
	    "lev_item_test",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	        { "steel_dagger", 3 },
	    });

	auto plugin_levi = make_levi_record(
	    "lev_item_test",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	        { "steel_dagger", 3 },
	        { "glass_blade", 5 },
	    });

	merge_test_fixture_t fixture(master_levi, plugin_levi);
	auto entry = fixture.make_conflict("lev_item_test");

	fixture.merge_leveled_list(entry);

	REQUIRE(fixture.scan.active_record_count() == 1);
	auto items = extract_items_from_content(fixture.merged_content());

	REQUIRE(items.size() == 3);
	REQUIRE(items[0] == std::pair<std::string, uint16_t> { "iron_sword", 1 });
	REQUIRE(items[1] == std::pair<std::string, uint16_t> { "steel_dagger", 3 });
	REQUIRE(items[2] == std::pair<std::string, uint16_t> { "glass_blade", 5 });
}

TEST_CASE("leveled_list_merge_t::merge, deduplication by item and level", "[i]")
{
	auto master_levi = make_levi_record(
	    "lev_item_dup",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	        { "steel_sword", 5 },
	    });

	auto plugin_levi = make_levi_record(
	    "lev_item_dup",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	        { "steel_sword", 5 },
	        { "daedric_axe", 10 },
	    });

	merge_test_fixture_t fixture(master_levi, plugin_levi);
	auto entry = fixture.make_conflict("lev_item_dup");

	fixture.merge_leveled_list(entry);

	REQUIRE(fixture.scan.active_record_count() == 1);
	auto items = extract_items_from_content(fixture.merged_content());

	REQUIRE(items.size() == 3);
	REQUIRE(items[0] == std::pair<std::string, uint16_t> { "iron_sword", 1 });
	REQUIRE(items[1] == std::pair<std::string, uint16_t> { "steel_sword", 5 });
	REQUIRE(items[2] == std::pair<std::string, uint16_t> { "daedric_axe", 10 });
}

TEST_CASE("leveled_list_merge_t::merge, header from winner", "[i]")
{
	uint32_t master_flags = 0x02;
	uint8_t master_chance = 25;

	auto master_levi = make_levi_record(
	    "lev_header_test",
	    master_flags,
	    master_chance,
	    {
	        { "iron_sword", 1 },
	    });

	uint32_t plugin_flags = 0x01;
	uint8_t plugin_chance = 50;

	auto plugin_levi = make_levi_record(
	    "lev_header_test",
	    plugin_flags,
	    plugin_chance,
	    {
	        { "iron_sword", 1 },
	        { "glass_blade", 5 },
	    });

	merge_test_fixture_t fixture(master_levi, plugin_levi);
	auto entry = fixture.make_conflict("lev_header_test");

	fixture.merge_leveled_list(entry);

	REQUIRE(fixture.scan.active_record_count() == 1);

	auto merged_data = find_sub_record(fixture.merged_content(), "DATA");
	auto merged_nnam = find_sub_record(fixture.merged_content(), "NNAM");
	auto plugin_data = find_sub_record(plugin_levi, "DATA");
	auto plugin_nnam = find_sub_record(plugin_levi, "NNAM");

	REQUIRE(merged_data == plugin_data);
	REQUIRE(merged_nnam == plugin_nnam);
}

TEST_CASE("leveled_list_merge_t::merge, same item different levels are distinct", "[i]")
{
	auto master_levi = make_levi_record(
	    "lev_item_levels",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	    });

	auto plugin_levi = make_levi_record(
	    "lev_item_levels",
	    1,
	    0,
	    {
	        { "iron_sword", 1 },
	        { "iron_sword", 5 },
	        { "iron_sword", 10 },
	    });

	merge_test_fixture_t fixture(master_levi, plugin_levi);
	auto entry = fixture.make_conflict("lev_item_levels");

	fixture.merge_leveled_list(entry);

	REQUIRE(fixture.scan.active_record_count() == 1);
	auto items = extract_items_from_content(fixture.merged_content());

	REQUIRE(items.size() == 3);
	REQUIRE(items[0] == std::pair<std::string, uint16_t> { "iron_sword", 1 });
	REQUIRE(items[1] == std::pair<std::string, uint16_t> { "iron_sword", 5 });
	REQUIRE(items[2] == std::pair<std::string, uint16_t> { "iron_sword", 10 });
}

static std::string null_terminated(const std::string & text)
{
	return text + std::string(1, '\0');
}

static std::string make_dial_record(const std::string & topic_name, uint8_t dial_type = 0)
{
	std::string data_content(1, static_cast<char>(dial_type));
	std::string subs;
	subs += make_sub_record("NAME", null_terminated(topic_name));
	subs += make_sub_record("DATA", data_content);
	return make_record("DIAL", subs);
}

static std::string make_info_record(
    const std::string & info_id,
    const std::string & response_text,
    const std::string & prev_id = "",
    const std::string & next_id = "")
{
	std::string subs;
	subs += make_sub_record("INAM", null_terminated(info_id));
	subs += make_sub_record("PNAM", null_terminated(prev_id));
	subs += make_sub_record("NNAM", null_terminated(next_id));
	subs += make_sub_record("NAME", null_terminated(response_text));
	return make_record("INFO", subs);
}

struct speaker_info_fields_t
{
	std::string speaker;
	std::string response_text;
};

static std::string make_speaker_info_record(const std::string & info_id, const speaker_info_fields_t & fields)
{
	std::string subs;
	subs += make_sub_record("INAM", null_terminated(info_id));
	subs += make_sub_record("PNAM", null_terminated(""));
	subs += make_sub_record("NNAM", null_terminated(""));
	subs += make_sub_record("ONAM", null_terminated(fields.speaker));
	subs += make_sub_record("NAME", null_terminated(fields.response_text));
	return make_record("INFO", subs);
}

static std::string make_plugin(const std::vector<std::string> & records)
{
	std::string result = make_tes3_record();
	for (const auto & rec : records)
		result += rec;
	return result;
}

struct merge_dialogue_fixture_t
{
	plugin_scan_t scan;
	patch_builder_t builder;
	std::vector<std::string> temp_files;

	void add_plugin(const std::string & filename, const std::string & content)
	{
		const auto path = get_temp_path(filename);
		write_binary_file(path, content);
		scan.load_plugin(path);
		temp_files.push_back(path);
	}

	void setup_merge()
	{
		scan.set_active_plugin("Merged.esp");
		scan.rebuild_conflicts();
	}

	void merge_dialogue(const conflict_entry_t & entry)
	{
		auto_merge_t merge(scan);
		merge.execute();
		const auto arranged = dialogue_arranger::arrange_active(scan);
		for (const auto & record : arranged.records)
			builder.add_record_raw(record.rec_type, record.record_id, record.content);

		std::vector<std::string> dial_versions;
		for (const auto & version : entry.versions)
			dial_versions.push_back(scan.read_record_content(version.plugin_idx, version.record_index));
		builder.merge_dialogue({ entry.rec_type, entry.record_id, dial_versions });
	}

	~merge_dialogue_fixture_t()
	{
		for (const auto & path : temp_files)
			std::filesystem::remove(path);
	}
};

TEST_CASE("patch_builder_t::merge_dialogue, DIAL content from last plugin", "[i]")
{
	merge_dialogue_fixture_t fixture;

	const auto plugin_a = make_plugin(
	    {
	        make_dial_record("greeting", 0),
	        make_info_record("info1", "hello from A"),
	    });

	const auto plugin_b = make_plugin(
	    {
	        make_dial_record("greeting", 2),
	        make_info_record("info1", "hello from B"),
	    });

	fixture.add_plugin("yampt_test_dial_a.esp", plugin_a);
	fixture.add_plugin("yampt_test_dial_b.esp", plugin_b);
	fixture.setup_merge();

	const auto * entry = fixture.scan.find("DIAL", "greeting");
	REQUIRE(entry != nullptr);

	fixture.merge_dialogue(*entry);

	REQUIRE(fixture.builder.record_count() >= 1);

	const auto & dial_content = fixture.builder.record_content(0);
	const auto expected_dial_b = make_dial_record("greeting", 2);
	REQUIRE(dial_content == expected_dial_b);
}

TEST_CASE("patch_builder_t::merge_dialogue, INFO ordering preserves first-seen position", "[i]")
{
	merge_dialogue_fixture_t fixture;

	const auto master = make_plugin(
	    {
	        make_dial_record("topic"),
	        make_info_record("alpha", "draft alpha"),
	        make_info_record("beta", "draft beta"),
	        make_info_record("gamma", "draft gamma"),
	    });

	const auto plugin_a = make_plugin(
	    {
	        make_dial_record("topic"),
	        make_info_record("alpha", "response alpha"),
	        make_info_record("beta", "response beta"),
	        make_info_record("gamma", "response gamma"),
	    });

	const auto plugin_b = make_plugin(
	    {
	        make_dial_record("topic"),
	        make_info_record("gamma", "draft gamma", "beta"),
	        make_info_record("beta", "draft beta", "alpha"),
	        make_info_record("alpha", "draft alpha", "", "beta"),
	    });

	fixture.add_plugin("yampt_test_order_master.esm", master);
	fixture.add_plugin("yampt_test_order_a.esp", plugin_a);
	fixture.add_plugin("yampt_test_order_b.esp", plugin_b);
	fixture.setup_merge();

	const auto * entry = fixture.scan.find("DIAL", "topic");
	REQUIRE(entry != nullptr);

	fixture.merge_dialogue(*entry);

	REQUIRE(fixture.builder.record_count() == 4);

	const auto & info1_content = fixture.builder.record_content(1);
	const auto & info2_content = fixture.builder.record_content(2);
	const auto & info3_content = fixture.builder.record_content(3);

	REQUIRE(fixture.builder.record_type(0) == "DIAL");
	REQUIRE(fixture.builder.record_id(1) == "topic|alpha");
	REQUIRE(fixture.builder.record_id(2) == "topic|beta");
	REQUIRE(fixture.builder.record_id(3) == "topic|gamma");
	REQUIRE(info1_content.find("response alpha") != std::string::npos);
	REQUIRE(info2_content.find("response beta") != std::string::npos);
	REQUIRE(info3_content.find("response gamma") != std::string::npos);
	REQUIRE(info2_content.find(make_sub_record("PNAM", null_terminated("alpha"))) != std::string::npos);
	REQUIRE(info3_content.find(make_sub_record("PNAM", null_terminated("beta"))) != std::string::npos);
}

TEST_CASE("patch_builder_t::merge_dialogue, all distinct INFO IDs included", "[i]")
{
	merge_dialogue_fixture_t fixture;

	const auto master = make_plugin(
	    {
	        make_dial_record("quest"),
	        make_info_record("info_x", "x draft"),
	        make_info_record("info_y", "y draft"),
	        make_info_record("info_z", "z draft"),
	        make_info_record("info_w", "w draft"),
	    });

	const auto plugin_a = make_plugin(
	    {
	        make_dial_record("quest"),
	        make_info_record("info_x", "x text"),
	        make_info_record("info_y", "y text"),
	    });

	const auto plugin_b = make_plugin(
	    {
	        make_dial_record("quest"),
	        make_info_record("info_z", "z text"),
	        make_info_record("info_w", "w text"),
	    });

	const auto plugin_c = make_plugin(
	    {
	        make_dial_record("quest"),
	        make_info_record("info_x", "x draft", "", "info_y"),
	        make_info_record("info_y", "y draft", "info_x", "info_z"),
	        make_info_record("info_z", "z draft", "info_y", "info_w"),
	        make_info_record("info_w", "w draft", "info_z", ""),
	    });

	fixture.add_plugin("yampt_test_all_master.esm", master);
	fixture.add_plugin("yampt_test_all_a.esp", plugin_a);
	fixture.add_plugin("yampt_test_all_b.esp", plugin_b);
	fixture.add_plugin("yampt_test_all_c.esp", plugin_c);
	fixture.setup_merge();

	const auto * entry = fixture.scan.find("DIAL", "quest");
	REQUIRE(entry != nullptr);

	fixture.merge_dialogue(*entry);

	REQUIRE(fixture.builder.record_count() == 5);

	const auto & content1 = fixture.builder.record_content(1);
	const auto & content2 = fixture.builder.record_content(2);
	const auto & content3 = fixture.builder.record_content(3);
	const auto & content4 = fixture.builder.record_content(4);

	REQUIRE(fixture.builder.record_id(1) == "quest|info_x");
	REQUIRE(fixture.builder.record_id(2) == "quest|info_y");
	REQUIRE(fixture.builder.record_id(3) == "quest|info_z");
	REQUIRE(fixture.builder.record_id(4) == "quest|info_w");
	REQUIRE(content1.find("x text") != std::string::npos);
	REQUIRE(content2.find("y text") != std::string::npos);
	REQUIRE(content3.find("z text") != std::string::npos);
	REQUIRE(content4.find("w text") != std::string::npos);
}

TEST_CASE("patch_builder_t::merge_dialogue, INFO content last-wins for duplicates", "[i]")
{
	merge_dialogue_fixture_t fixture;

	const auto master = make_plugin(
	    {
	        make_dial_record("rumors"),
	        make_speaker_info_record("shared", { "town_crier", "old rumor text" }),
	    });

	const auto plugin_a = make_plugin(
	    {
	        make_dial_record("rumors"),
	        make_speaker_info_record("shared", { "street_vendor", "middle rumor text" }),
	    });

	const auto plugin_b = make_plugin(
	    {
	        make_dial_record("rumors"),
	        make_speaker_info_record("shared", { "town_crier", "updated rumor text" }),
	    });

	fixture.add_plugin("yampt_test_lastwins_master.esm", master);
	fixture.add_plugin("yampt_test_lastwins_a.esp", plugin_a);
	fixture.add_plugin("yampt_test_lastwins_b.esp", plugin_b);
	fixture.setup_merge();

	const auto * entry = fixture.scan.find("DIAL", "rumors");
	REQUIRE(entry != nullptr);

	fixture.merge_dialogue(*entry);

	REQUIRE(fixture.builder.record_count() == 2);

	const auto & info_content = fixture.builder.record_content(1);
	REQUIRE(info_content.find("updated rumor text") != std::string::npos);
	REQUIRE(info_content.find("old rumor text") == std::string::npos);
	REQUIRE(info_content.find("middle rumor text") == std::string::npos);
	REQUIRE(info_content.find(make_sub_record("ONAM", null_terminated("street_vendor"))) != std::string::npos);
}

TEST_CASE("patch_builder_t::merge_dialogue, orphan PNAM/NNAM references ignored", "[i]")
{
	merge_dialogue_fixture_t fixture;

	const auto master = make_plugin(
	    {
	        make_dial_record("lore"),
	        make_info_record("real1", "lore draft one", "", "ghost_id"),
	        make_info_record("real2", "lore draft two", "ghost_id", ""),
	    });

	const auto plugin_a = make_plugin(
	    {
	        make_dial_record("lore"),
	        make_info_record("real1", "lore text one", "", "ghost_id"),
	        make_info_record("real2", "lore text two", "ghost_id", ""),
	    });

	const auto plugin_b = make_plugin(
	    {
	        make_dial_record("lore"),
	        make_info_record("real1", "lore draft one", "", "ghost_other"),
	        make_info_record("real2", "lore draft two", "ghost_other", ""),
	    });

	fixture.add_plugin("yampt_test_orphan_master.esm", master);
	fixture.add_plugin("yampt_test_orphan_a.esp", plugin_a);
	fixture.add_plugin("yampt_test_orphan_b.esp", plugin_b);
	fixture.setup_merge();

	const auto * entry = fixture.scan.find("DIAL", "lore");
	REQUIRE(entry != nullptr);

	fixture.merge_dialogue(*entry);

	REQUIRE(fixture.builder.record_count() == 3);

	const auto & content1 = fixture.builder.record_content(1);
	const auto & content2 = fixture.builder.record_content(2);

	REQUIRE(content1.find("lore text one") != std::string::npos);
	REQUIRE(content2.find("lore text two") != std::string::npos);
	REQUIRE(content1.find(make_sub_record("NNAM", null_terminated("ghost_other"))) != std::string::npos);
	REQUIRE(content2.find(make_sub_record("PNAM", null_terminated("ghost_other"))) != std::string::npos);
}

static std::string make_weap_record(const std::string & weap_id, const std::string & display_name)
{
	std::string subs;
	subs += make_sub_record("NAME", null_terminated(weap_id));
	subs += make_sub_record("FNAM", null_terminated(display_name));
	subs += make_sub_record("WPDT", std::string(32, '\0'));
	return make_record("WEAP", subs);
}

struct slot_result_fixture_t
{
	plugin_scan_t scan;
	std::vector<std::string> temp_files;

	void add_plugin(const std::string & filename, const std::string & content)
	{
		const auto path = get_temp_path(filename);
		write_binary_file(path, content);
		scan.load_plugin(path);
		temp_files.push_back(path);
	}

	~slot_result_fixture_t()
	{
		for (const auto & path : temp_files)
			std::filesystem::remove(path);
	}
};

TEST_CASE("plugin_scan_t::rebuild_conflicts, computes conflict status for overridden record", "[i]")
{
	slot_result_fixture_t fixture;

	const auto plugin_a = make_plugin({ make_weap_record("iron_dagger", "Iron Dagger") });
	const auto plugin_b = make_plugin({ make_weap_record("iron_dagger", "Steel Dagger") });

	fixture.add_plugin("yampt_test_slotresult_a.esm", plugin_a);
	fixture.add_plugin("yampt_test_slotresult_b.esp", plugin_b);
	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.scan.find("WEAP", "iron_dagger");
	REQUIRE(entry != nullptr);
	REQUIRE(entry->versions.size() == 2);
	REQUIRE(entry->conflict_all > conflict_all_t::only_one);
}

TEST_CASE("plugin_scan_t::build_slot_result_for, rebuilds alignment on demand", "[i]")
{
	slot_result_fixture_t fixture;

	const auto plugin_a = make_plugin({ make_weap_record("iron_dagger", "Iron Dagger") });
	const auto plugin_b = make_plugin({ make_weap_record("iron_dagger", "Steel Dagger") });

	fixture.add_plugin("yampt_test_buildslot_a.esm", plugin_a);
	fixture.add_plugin("yampt_test_buildslot_b.esp", plugin_b);
	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.scan.find("WEAP", "iron_dagger");
	REQUIRE(entry != nullptr);

	const auto slot_result = fixture.scan.build_slot_result_for(*entry);
	REQUIRE(slot_result != nullptr);
	REQUIRE(slot_result->contents.size() == 2);
	REQUIRE_FALSE(slot_result->aligned.empty());
}

static std::string make_tes3_record_with_masters(const std::vector<std::string> & masters)
{
	auto body = make_sub_record("HEDR", std::string(300, '\0'));
	for (const auto & master : masters)
		body += make_sub_record("MAST", master + std::string(1, '\0')) + make_sub_record("DATA", std::string(8, '\0'));
	return make_record("TES3", body);
}

static uint64_t frmr_identity(uint64_t plugin_idx, uint32_t value)
{
	return (plugin_idx << 32) | value;
}

TEST_CASE("plugin_scan_t::resolve_frmr, out of range master keeps the raw value under the plugin", "[i]")
{
	slot_result_fixture_t fixture;

	fixture.add_plugin("yampt_frmr_oor_m.esm", make_plugin({ make_weap_record("dagger_m", "M") }));
	fixture.add_plugin(
	    "yampt_frmr_oor_a.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_oor_m.esm" }) + make_weap_record("dagger_a", "A"));
	fixture.add_plugin(
	    "yampt_frmr_oor_b.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_oor_m.esm" }) + make_weap_record("dagger_b", "B"));

	const uint64_t from_a = fixture.scan.resolve_frmr(1, 0x05000010);
	const uint64_t from_b = fixture.scan.resolve_frmr(2, 0x05000010);

	CHECK(from_a == frmr_identity(1, 0x05000010));
	CHECK(from_b == frmr_identity(2, 0x05000010));
	CHECK(from_a != fixture.scan.resolve_frmr(1, 0x00000010));
}

TEST_CASE("plugin_scan_t::resolve_frmr, master name matches the loaded file in any letter case", "[i]")
{
	slot_result_fixture_t fixture;

	fixture.add_plugin("Yampt_Frmr_Case_M.esm", make_plugin({ make_weap_record("dagger_m", "M") }));
	fixture.add_plugin(
	    "yampt_frmr_case_p.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_case_m.ESM" }) + make_weap_record("dagger_p", "P"));

	CHECK(fixture.scan.resolve_frmr(1, 0x01000010) == frmr_identity(0, 0x10));
}

TEST_CASE("plugin_scan_t::resolve_frmr, master loaded after the plugin is not used", "[i]")
{
	slot_result_fixture_t fixture;

	fixture.add_plugin(
	    "yampt_frmr_late_p.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_late_m.esm" }) + make_weap_record("dagger_p", "P"));
	fixture.add_plugin("yampt_frmr_late_m.esm", make_plugin({ make_weap_record("dagger_m", "M") }));

	CHECK(fixture.scan.resolve_frmr(0, 0x01000010) == frmr_identity(0, 0x10));
}

TEST_CASE("plugin_scan_t::resolve_frmr, in range high byte zero unchanged", "[i]")
{
	slot_result_fixture_t fixture;

	const auto plugin_a = make_plugin({ make_weap_record("iron_dagger", "Iron Dagger") });
	fixture.add_plugin("yampt_test_frmr_inrange.esp", plugin_a);

	const uint32_t raw_frmr = 0x00000010;
	const uint64_t result = fixture.scan.resolve_frmr(0, raw_frmr);

	REQUIRE(result == ((static_cast<uint64_t>(0) << 32) | 0x10));
}

static std::string make_cell_record_with_refs(const std::string & cell_name, const std::vector<uint32_t> & raw_frmrs)
{
	auto subs = make_sub_record("NAME", null_terminated(cell_name)) + make_sub_record("DATA", std::string(12, '\0'));
	for (const auto raw_frmr : raw_frmrs)
	{
		subs += make_sub_record("FRMR", std::string(reinterpret_cast<const char *>(&raw_frmr), 4));
		subs += make_sub_record("NAME", null_terminated("misc_com_bottle_01"));
	}
	return make_record("CELL", subs);
}

TEST_CASE("plugin_scan_t::frmr_master_state, classifies the master byte the way OpenMW does", "[i]")
{
	slot_result_fixture_t fixture;

	fixture.add_plugin("yampt_frmr_state_early.esm", make_plugin({ make_weap_record("dagger_e", "E") }));
	fixture.add_plugin(
	    "yampt_frmr_state_p.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_state_late.esm", "Yampt_Frmr_State_Early.ESM" }) +
	        make_weap_record("dagger_p", "P"));
	fixture.add_plugin(
	    "yampt_frmr_state_q.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_state_early.esm" }) + make_weap_record("dagger_q", "Q"));
	fixture.add_plugin("yampt_frmr_state_late.esm", make_plugin({ make_weap_record("dagger_l", "L") }));

	using state_t = plugin_scan_t::frmr_master_state_t;
	CHECK(fixture.scan.frmr_master_state(2, 0x00000010) == state_t::own);
	CHECK(fixture.scan.frmr_master_state(2, 0x01000010) == state_t::master);
	CHECK(fixture.scan.frmr_master_state(2, 0x02000010) == state_t::invalid_master);
	CHECK(fixture.scan.frmr_master_state(2, 0xFF000010) == state_t::invalid_master);
	CHECK(fixture.scan.frmr_master_state(1, 0x01000010) == state_t::master_not_loaded_before);
	CHECK(fixture.scan.frmr_master_state(1, 0x02000010) == state_t::master);
	CHECK(fixture.scan.frmr_master_state(1, 0x03000010) == state_t::invalid_master);
}

TEST_CASE("plugin_scan_t::count_frmr_master_problems, counts placed references per plugin", "[i]")
{
	slot_result_fixture_t fixture;

	fixture.add_plugin("yampt_frmr_count_m.esm", make_plugin({ make_cell_record_with_refs("Seyda Neen", { 1, 2 }) }));
	fixture.add_plugin(
	    "yampt_frmr_count_p.esp",
	    make_tes3_record_with_masters({ "yampt_frmr_count_m.esm", "yampt_frmr_count_late.esm" }) +
	        make_cell_record_with_refs(
	            "Seyda Neen", { 0x00000010, 0x01000011, 0x02000012, 0x02000013, 0x07000014, 0x09000015 }));
	fixture.add_plugin("yampt_frmr_count_late.esm", make_plugin({ make_weap_record("dagger_l", "L") }));

	const auto problems = fixture.scan.count_frmr_master_problems();

	REQUIRE(problems.size() == 3);
	CHECK(problems[0].master_not_loaded_before == 0);
	CHECK(problems[0].invalid_master == 0);
	CHECK(problems[1].master_not_loaded_before == 2);
	CHECK(problems[1].invalid_master == 2);
	CHECK(problems[2].master_not_loaded_before == 0);
	CHECK(problems[2].invalid_master == 0);
}

TEST_CASE("plugin_scan_t::run_entry_computation, successful work runs", "[u]")
{
	conflict_entry_t entry;
	entry.rec_type = "WEAP";
	entry.record_id = "iron_dagger";

	bool work_ran = false;

	plugin_scan_t::run_entry_computation(entry, [&work_ran] { work_ran = true; });

	REQUIRE(work_ran);
}

TEST_CASE("plugin_scan_t::run_entry_computation, out of range throw surfaces with the entry named", "[u]")
{
	conflict_entry_t entry;
	entry.rec_type = "WEAP";
	entry.record_id = "iron_dagger";
	record_version_t ver;
	ver.plugin_idx = 2;
	ver.record_index = 9999;
	entry.versions.push_back(ver);

	REQUIRE_THROWS_WITH(
	    plugin_scan_t::run_entry_computation(entry, [] { throw std::out_of_range("vector"); }),
	    Catch::Matchers::ContainsSubstring("WEAP") && Catch::Matchers::ContainsSubstring("iron_dagger") &&
	        Catch::Matchers::ContainsSubstring("record_index=9999") && Catch::Matchers::ContainsSubstring("vector"));
}

TEST_CASE("plugin_scan_t::capture_computation_failure, throwing computation gives an error line", "[u]")
{
	const auto error_line =
	    plugin_scan_t::capture_computation_failure([] { throw std::runtime_error("conflict computation failed"); });
	REQUIRE(error_line == "[error] conflict computation failed");
}

TEST_CASE("plugin_scan_t::capture_computation_failure, successful computation gives no line", "[u]")
{
	bool computation_ran = false;
	const auto error_line = plugin_scan_t::capture_computation_failure([&computation_ran] { computation_ran = true; });
	REQUIRE(computation_ran);
	REQUIRE(error_line.empty());
}

TEST_CASE("plugin_scan_t::run_entry_computation, non std throw is not swallowed", "[u]")
{
	conflict_entry_t entry;
	entry.rec_type = "CELL";
	entry.record_id = "Balmora";

	REQUIRE_THROWS_AS(plugin_scan_t::run_entry_computation(entry, [] { throw 42; }), int);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, bad record index is skipped and others still compute", "[i]")
{
	slot_result_fixture_t fixture;

	const auto plugin_a = make_plugin({ make_weap_record("iron_dagger", "Iron Dagger") });
	const auto plugin_b = make_plugin({ make_weap_record("iron_dagger", "Steel Dagger") });

	fixture.add_plugin("yampt_test_badidx_a.esm", plugin_a);
	fixture.add_plugin("yampt_test_badidx_b.esp", plugin_b);

	app_logger_t::reset_log();
	REQUIRE_NOTHROW(fixture.scan.rebuild_conflicts());

	const auto * entry = fixture.scan.find("WEAP", "iron_dagger");
	REQUIRE(entry != nullptr);
	REQUIRE(entry->conflict_all > conflict_all_t::only_one);
}

static merge_lock_t make_whole_record_lock(
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & frozen_content)
{
	merge_lock_t lock;
	lock.rec_type = rec_type;
	lock.record_id = record_id;
	lock.scope = lock_scope_t::whole_record;
	lock.frozen_content = frozen_content;
	return lock;
}

static std::string simulate_whole_record_restamp(plugin_scan_t & scan, const merge_lock_t & lock)
{
	scan.copy_record_to_active_raw(lock.rec_type, lock.record_id, lock.frozen_content);
	const auto * restamped = scan.find_active_content(lock.rec_type, lock.record_id);
	return restamped == nullptr ? std::string {} : *restamped;
}

static const merge_lock_t * find_lock(
    const merge_lock_set_t & locks,
    const std::string & rec_type,
    const std::string & record_id)
{
	for (const auto & lock : locks.all())
	{
		if (lock.rec_type == rec_type && lock.record_id == record_id)
			return &lock;
	}

	return nullptr;
}

TEST_CASE("merge_lock_set_t::resync_to_content, whole_record lock then edit survives merge re-stamp", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("iron_helm", "Iron Helm");
	const auto record_b = make_weap_record("iron_helm", "Steel Helm");

	scan.copy_record_to_active_raw("WEAP", "iron_helm", record_a);
	locks.add(make_whole_record_lock("WEAP", "iron_helm", record_a));

	scan.copy_record_to_active_raw("WEAP", "iron_helm", record_b);
	locks.resync_to_content("WEAP", "iron_helm", *scan.find_active_content("WEAP", "iron_helm"));

	const auto * lock = find_lock(locks, "WEAP", "iron_helm");
	REQUIRE(lock != nullptr);
	REQUIRE(lock->frozen_content == record_b);

	REQUIRE(simulate_whole_record_restamp(scan, *lock) == record_b);
}

TEST_CASE("merge_lock_set_t::resync_to_content, sub_record lock then edit refreshes frozen content", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("steel_helm", "Steel Helm");
	const auto record_b = make_weap_record("steel_helm", "Glass Helm");

	scan.copy_record_to_active_raw("WEAP", "steel_helm", record_a);

	merge_lock_t lock;
	lock.rec_type = "WEAP";
	lock.record_id = "steel_helm";
	lock.scope = lock_scope_t::sub_record;
	lock.sub_type = "FNAM";
	lock.frozen_content = record_a;
	locks.add(lock);

	scan.copy_record_to_active_raw("WEAP", "steel_helm", record_b);
	locks.resync_to_content("WEAP", "steel_helm", *scan.find_active_content("WEAP", "steel_helm"));

	const auto * stored = find_lock(locks, "WEAP", "steel_helm");
	REQUIRE(stored != nullptr);
	REQUIRE(stored->frozen_content == record_b);
	REQUIRE(find_sub_record(stored->frozen_content, "FNAM") == find_sub_record(record_b, "FNAM"));
}

TEST_CASE("merge_lock_set_t::resync_to_content, group lock recomputes members from edited content", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("glass_helm", "Glass Helm");
	const auto record_b = make_weap_record("glass_helm", "Ebony Helm");

	scan.copy_record_to_active_raw("WEAP", "glass_helm", record_a);

	merge_lock_t lock;
	lock.rec_type = "WEAP";
	lock.record_id = "glass_helm";
	lock.scope = lock_scope_t::group;
	lock.group_start = 0;
	lock.group_end = 2;
	lock.frozen_content = record_a;
	lock.group_members = sub_record_merge_t::group_members_in_range(record_a, 0, 2);
	locks.add(lock);

	scan.copy_record_to_active_raw("WEAP", "glass_helm", record_b);
	locks.resync_to_content("WEAP", "glass_helm", *scan.find_active_content("WEAP", "glass_helm"));

	const auto * stored = find_lock(locks, "WEAP", "glass_helm");
	REQUIRE(stored != nullptr);
	REQUIRE(stored->frozen_content == record_b);
	REQUIRE(stored->group_members == sub_record_merge_t::group_members_in_range(record_b, 0, 2));
}

TEST_CASE("merge_lock_set_t::resync_to_content, edit then lock stays at edited value and is idempotent", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("dwemer_helm", "Dwemer Helm");
	const auto record_b = make_weap_record("dwemer_helm", "Daedric Helm");

	scan.copy_record_to_active_raw("WEAP", "dwemer_helm", record_a);
	scan.copy_record_to_active_raw("WEAP", "dwemer_helm", record_b);
	locks.add(make_whole_record_lock("WEAP", "dwemer_helm", record_b));

	const auto * before = find_lock(locks, "WEAP", "dwemer_helm");
	REQUIRE(before != nullptr);
	REQUIRE(before->frozen_content == record_b);

	locks.resync_to_content("WEAP", "dwemer_helm", *scan.find_active_content("WEAP", "dwemer_helm"));

	const auto * after = find_lock(locks, "WEAP", "dwemer_helm");
	REQUIRE(after != nullptr);
	REQUIRE(after->frozen_content == record_b);
}

TEST_CASE("merge_lock_set_t::resync_to_content, unlocked record is left untouched", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("bonemold_helm", "Bonemold Helm");
	scan.copy_record_to_active_raw("WEAP", "bonemold_helm", record_a);

	const auto before = *scan.find_active_content("WEAP", "bonemold_helm");

	locks.resync_to_content("WEAP", "bonemold_helm", *scan.find_active_content("WEAP", "bonemold_helm"));

	REQUIRE(locks.all().empty());
	REQUIRE(*scan.find_active_content("WEAP", "bonemold_helm") == before);
}

TEST_CASE("merge_lock_set_t::resync_to_content, lock with unchanged value keeps frozen content", "[u]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");

	const auto record_a = make_weap_record("chitin_helm", "Chitin Helm");
	scan.copy_record_to_active_raw("WEAP", "chitin_helm", record_a);
	locks.add(make_whole_record_lock("WEAP", "chitin_helm", record_a));

	locks.resync_to_content("WEAP", "chitin_helm", *scan.find_active_content("WEAP", "chitin_helm"));

	const auto * lock = find_lock(locks, "WEAP", "chitin_helm");
	REQUIRE(lock != nullptr);
	REQUIRE(lock->frozen_content == record_a);
	REQUIRE(simulate_whole_record_restamp(scan, *lock) == record_a);
}

TEST_CASE("plugin_scan_t::missing_masters, all present returns empty", "[u]")
{
	const std::vector<std::string> declared = { "Morrowind.esm", "Tribunal.esm" };
	const std::vector<std::string> loaded = { "Morrowind.esm", "Tribunal.esm", "Mod.esp" };

	REQUIRE(plugin_scan_t::missing_masters(declared, loaded).empty());
}

TEST_CASE("plugin_scan_t::missing_masters, absent master is returned", "[u]")
{
	const std::vector<std::string> declared = { "Morrowind.esm", "Bloodmoon.esm" };
	const std::vector<std::string> loaded = { "Morrowind.esm" };

	const auto missing = plugin_scan_t::missing_masters(declared, loaded);

	REQUIRE(missing.size() == 1);
	REQUIRE(missing[0] == "Bloodmoon.esm");
}

TEST_CASE("plugin_scan_t::missing_masters, case-mismatched master is not missing", "[u]")
{
	const std::vector<std::string> declared = { "morrowind.ESM" };
	const std::vector<std::string> loaded = { "Morrowind.esm" };

	REQUIRE(plugin_scan_t::missing_masters(declared, loaded).empty());
}

#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/save_routing.hpp>
#include <decoder/sub_record_iter.hpp>
#include <scanner/auto_merge.hpp>
#include <scanner/leveled_list_merge.hpp>
#include <scanner/plugin_scan.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

static std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	uint32_t size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

static std::string make_record(const std::string & rec_type, const std::string & subs, uint32_t flags = 0)
{
	std::string header;
	header += rec_type;
	uint32_t body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	uint32_t header1 = 0;
	header.append(reinterpret_cast<const char *>(&header1), 4);
	header.append(reinterpret_cast<const char *>(&flags), 4);
	return header + subs;
}

static std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

static std::string make_uint16(uint16_t value)
{
	std::string result(2, '\0');
	std::memcpy(result.data(), &value, 2);
	return result;
}

static std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

static std::string make_levi_entry(const std::string & item_id, uint16_t level)
{
	return make_sub("INAM", make_string(item_id)) + make_sub("INTV", make_uint16(level));
}

static std::string make_levc_entry(const std::string & creature_id, uint16_t level)
{
	return make_sub("CNAM", make_string(creature_id)) + make_sub("INTV", make_uint16(level));
}

static std::string make_levi_header(
    const std::string & list_id,
    uint32_t list_flags,
    uint8_t chance_none,
    uint32_t item_count)
{
	return make_sub("NAME", make_string(list_id)) + make_sub("DATA", make_uint32(list_flags)) +
	       make_sub("NNAM", std::string(1, static_cast<char>(chance_none))) + make_sub("INDX", make_uint32(item_count));
}

TEST_CASE("leveled_list_merge_t::merge, plugin count increase applied", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("iron_sword", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto winner_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
		make_record("LEVI", winner_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	size_t count = 0;
	size_t search_pos = 0;
	while ((search_pos = result.content.find("INAM", search_pos)) != std::string::npos)
	{
		++count;
		search_pos += 4;
	}
	REQUIRE(count == 3);
}

TEST_CASE("leveled_list_merge_t::merge, two mods add different items", "[u]")
{
	auto header = make_levi_header("list_id", 1, 0, 1);
	auto first_subs = header + make_levi_entry("item_a", 1);
	auto mod1_subs = make_levi_header("list_id", 1, 0, 2) + make_levi_entry("item_a", 1) + make_levi_entry("item_b", 1);
	auto mod2_subs = make_levi_header("list_id", 1, 0, 2) + make_levi_entry("item_a", 1) + make_levi_entry("item_c", 5);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("item_a") != std::string::npos);
	REQUIRE(result.content.find("item_b") != std::string::npos);
	REQUIRE(result.content.find("item_c") != std::string::npos);
}

TEST_CASE("leveled_list_merge_t::merge, sorted by level then ident", "[u]")
{
	auto header = make_levi_header("list_id", 1, 0, 1);
	auto first_subs = header + make_levi_entry("zzz_item", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("zzz_item", 1) +
	                make_levi_entry("aaa_item", 5) + make_levi_entry("bbb_item", 3);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	size_t pos_zzz = result.content.find("zzz_item");
	size_t pos_bbb = result.content.find("bbb_item");
	size_t pos_aaa = result.content.find("aaa_item");
	REQUIRE(pos_zzz < pos_bbb);
	REQUIRE(pos_bbb < pos_aaa);
}

TEST_CASE("leveled_list_merge_t::merge, winner header used", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);
	auto winner_subs = make_levi_header("list_id", 3, 50, 1) + make_levi_entry("item_a", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", winner_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	size_t nnam_pos = result.content.find("NNAM");
	REQUIRE(nnam_pos != std::string::npos);
	uint8_t chance = static_cast<uint8_t>(result.content[nnam_pos + 8]);
	REQUIRE(chance == 50);
}

TEST_CASE("leveled_list_merge_t::merge, mod removes item entirely", "[u]")
{
	auto first_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("keep_item", 1) + make_levi_entry("remove_me", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("keep_item", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.content.find("keep_item") != std::string::npos);
	REQUIRE(result.content.find("remove_me") == std::string::npos);
}

TEST_CASE("leveled_list_merge_t::merge, mod reduces count partial", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("item_a", 1) +
	                  make_levi_entry("item_a", 1) + make_levi_entry("item_a", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	size_t count = 0;
	size_t search_pos = 0;
	while ((search_pos = result.content.find("item_a", search_pos)) != std::string::npos)
	{
		++count;
		search_pos += 6;
	}
	REQUIRE(count == 1);
}

TEST_CASE("leveled_list_merge_t::merge, later change beats earlier removal", "[u]")
{
	auto first_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("contested", 1) + make_levi_entry("safe_item", 1);
	auto mod_remove = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("safe_item", 1);
	auto mod_keep = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("contested", 1) +
	                make_levi_entry("contested", 1) + make_levi_entry("safe_item", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_remove),
		make_record("LEVI", mod_keep),
	};

	auto result = leveled_list_merge_t::merge(input);

	const std::string contested = "contested";
	size_t count = 0;
	size_t search_pos = 0;
	while ((search_pos = result.content.find(contested, search_pos)) != std::string::npos)
	{
		++count;
		search_pos += contested.size();
	}
	REQUIRE(count == 2);
	REQUIRE(result.content.find("safe_item") != std::string::npos);
}

TEST_CASE("leveled_list_merge_t::merge, removal wins when winner equals base", "[u]")
{
	auto first_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("contested", 1) + make_levi_entry("safe_item", 1);
	auto mod_remove = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("safe_item", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_remove),
		make_record("LEVI", first_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.content.find("contested") == std::string::npos);
	REQUIRE(result.content.find("safe_item") != std::string::npos);
}

TEST_CASE("leveled_list_merge_t::merge, no deletion when all mods keep item", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);
	auto mod1_subs = make_levi_header("list_id", 1, 0, 2) + make_levi_entry("item_a", 1) + make_levi_entry("item_a", 1);
	auto mod2_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.content.find("item_a") != std::string::npos);
}

TEST_CASE("leveled_list_merge_t::merge, LEVC creature list works same", "[u]")
{
	auto first_subs = make_levi_header("crea_list", 1, 0, 1) + make_levc_entry("rat", 1);
	auto mod_subs = make_levi_header("crea_list", 1, 0, 2) + make_levc_entry("rat", 1) + make_levc_entry("mudcrab", 3);
	auto winner_subs = make_levi_header("crea_list", 1, 0, 1) + make_levc_entry("rat", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVC";
	input.record_id = "crea_list";
	input.version_contents = {
		make_record("LEVC", first_subs),
		make_record("LEVC", mod_subs),
		make_record("LEVC", winner_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("rat") != std::string::npos);
	REQUIRE(result.content.find("mudcrab") != std::string::npos);
}

static uint16_t read_entry_level(const std::string & content, const std::string & item_id)
{
	const auto id_pos = content.find(item_id);
	REQUIRE(id_pos != std::string::npos);

	const auto intv_pos = content.find("INTV", id_pos);
	REQUIRE(intv_pos != std::string::npos);

	uint16_t level = 0;
	std::memcpy(&level, content.data() + intv_pos + 8, 2);
	return level;
}

static size_t count_occurrences(const std::string & content, const std::string & needle)
{
	size_t count = 0;
	size_t search_pos = 0;
	while ((search_pos = content.find(needle, search_pos)) != std::string::npos)
	{
		++count;
		search_pos += needle.size();
	}

	return count;
}

TEST_CASE("leveled_list_merge_t::merge, plugin changes entry PC level wins", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 13);
	auto mod_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 14);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(count_occurrences(result.content, "dwe_long") == 1);
	REQUIRE(read_entry_level(result.content, "dwe_long") == 14);
}

TEST_CASE("leveled_list_merge_t::merge, unchanged level keeps master value", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 13);
	auto mod_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("dwe_long", 13) + make_levi_entry("new_item", 5);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_entry_level(result.content, "dwe_long") == 13);
	REQUIRE(read_entry_level(result.content, "new_item") == 5);
}

TEST_CASE("leveled_list_merge_t::merge, last plugin wins on level conflict", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 13);
	auto mod1_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 20);
	auto mod2_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("dwe_long", 30);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(count_occurrences(result.content, "dwe_long") == 1);
	REQUIRE(read_entry_level(result.content, "dwe_long") == 30);
}

TEST_CASE("leveled_list_merge_t::merge, duplicate weighting preserved not collapsed", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                  make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "iron_sword") == 3);
}

TEST_CASE("leveled_list_merge_t::merge, count change wins over master", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("iron_sword", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "iron_sword") == 3);
}

TEST_CASE("leveled_list_merge_t::merge, two mods same count is not summed", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 0);
	auto mod1_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                 make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto mod2_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("iron_sword", 1) +
	                 make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "iron_sword") == 3);
}

TEST_CASE("leveled_list_merge_t::merge, last plugin count wins on conflict", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("iron_sword", 1);
	auto mod1_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto mod2_subs = make_levi_header("list_id", 1, 0, 5) + make_levi_entry("iron_sword", 1) +
	                 make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1) +
	                 make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "iron_sword") == 5);
}

TEST_CASE("leveled_list_merge_t::merge, unchanged count keeps master", "[u]")
{
	auto first_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto mod1_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);
	auto mod2_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("iron_sword", 1) + make_levi_entry("iron_sword", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "iron_sword") == 2);
}

TEST_CASE("leveled_list_merge_t::merge, added item count from last plugin", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 0);
	auto mod1_subs = make_levi_header("list_id", 1, 0, 3) + make_levi_entry("new_item", 1) +
	                 make_levi_entry("new_item", 1) + make_levi_entry("new_item", 1);
	auto mod2_subs =
	    make_levi_header("list_id", 1, 0, 2) + make_levi_entry("new_item", 1) + make_levi_entry("new_item", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod1_subs),
		make_record("LEVI", mod2_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(count_occurrences(result.content, "new_item") == 2);
}

static std::string make_tes3_header_record()
{
	std::string hedr(300, '\0');
	return make_record("TES3", make_sub("HEDR", hedr));
}

static void write_plugin_file(const std::string & path, const std::string & body)
{
	std::ofstream file(path, std::ios::binary);
	file.write(body.data(), body.size());
}

static std::string temp_plugin_path(const std::string & filename)
{
	return (test_temp::dir() / filename).string();
}

TEST_CASE("auto_merge_t::execute, leveled list entry level merges from plugin file", "[i]")
{
	namespace fs = std::filesystem;

	const auto master_body =
	    make_tes3_header_record() +
	    make_record("LEVI", make_levi_header("test_list", 1, 0, 1) + make_levi_entry("dwe_long", 13));
	const auto plugin_body =
	    make_tes3_header_record() +
	    make_record("LEVI", make_levi_header("test_list", 1, 0, 1) + make_levi_entry("dwe_long", 14));
	const auto revert_body =
	    make_tes3_header_record() +
	    make_record("LEVI", make_levi_header("test_list", 1, 0, 1) + make_levi_entry("dwe_long", 13));

	const auto master_path = temp_plugin_path("yampt_levi_master.esm");
	const auto plugin_path = temp_plugin_path("yampt_levi_plugin.esp");
	const auto revert_path = temp_plugin_path("yampt_levi_revert.esp");
	write_plugin_file(master_path, master_body);
	write_plugin_file(plugin_path, plugin_body);
	write_plugin_file(revert_path, revert_body);

	plugin_scan_t scan;
	scan.load_plugin(master_path);
	scan.load_plugin(plugin_path);
	scan.load_plugin(revert_path);
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.execute();

	const auto * merged = scan.find_active_content("LEVI", "test_list");
	REQUIRE(merged != nullptr);

	const auto intv_pos = merged->find("INTV");
	REQUIRE(intv_pos != std::string::npos);
	uint16_t level = 0;
	std::memcpy(&level, merged->data() + intv_pos + 8, 2);
	REQUIRE(level == 14);

	const auto second_intv = merged->find("INTV", intv_pos + 1);
	REQUIRE(second_intv == std::string::npos);

	fs::remove(master_path);
	fs::remove(plugin_path);
	fs::remove(revert_path);
}

static uint32_t read_data_flags(const std::string & content)
{
	const auto data_pos = content.find("DATA");
	REQUIRE(data_pos != std::string::npos);

	uint32_t flags = 0;
	std::memcpy(&flags, content.data() + data_pos + 8, 4);
	return flags;
}

TEST_CASE("leveled_list_merge_t::merge, DATA flags merge per bit", "[u]")
{
	auto first_subs = make_levi_header("list_id", 0, 0, 1) + make_levi_entry("item_a", 1);
	auto mod_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);
	auto winner_subs = make_levi_header("list_id", 2, 0, 1) + make_levi_entry("item_a", 1);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
		make_record("LEVI", winner_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_data_flags(result.content) == 3);
}

TEST_CASE("leveled_list_merge_t::merge, DATA unchanged flag keeps master bit", "[u]")
{
	auto first_subs = make_levi_header("list_id", 1, 0, 1) + make_levi_entry("item_a", 1);
	auto mod_subs = make_levi_header("list_id", 3, 0, 2) + make_levi_entry("item_a", 1) + make_levi_entry("item_b", 2);

	leveled_list_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_id";
	input.version_contents = {
		make_record("LEVI", first_subs),
		make_record("LEVI", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(read_data_flags(result.content) == 3);
}

TEST_CASE("auto_merge_t::execute, leveled list DATA flags merge per bit from plugin files", "[i]")
{
	namespace fs = std::filesystem;

	const auto master_body = make_tes3_header_record() +
	                         make_record("LEVI", make_levi_header("flag_list", 0, 0, 1) + make_levi_entry("item_a", 1));
	const auto plugin1_body =
	    make_tes3_header_record() +
	    make_record("LEVI", make_levi_header("flag_list", 1, 0, 1) + make_levi_entry("item_a", 1));
	const auto plugin2_body =
	    make_tes3_header_record() +
	    make_record("LEVI", make_levi_header("flag_list", 2, 0, 1) + make_levi_entry("item_a", 1));

	const auto master_path = temp_plugin_path("yampt_levi_flag_master.esm");
	const auto plugin1_path = temp_plugin_path("yampt_levi_flag_p1.esp");
	const auto plugin2_path = temp_plugin_path("yampt_levi_flag_p2.esp");
	write_plugin_file(master_path, master_body);
	write_plugin_file(plugin1_path, plugin1_body);
	write_plugin_file(plugin2_path, plugin2_body);

	plugin_scan_t scan;
	scan.load_plugin(master_path);
	scan.load_plugin(plugin1_path);
	scan.load_plugin(plugin2_path);
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.execute();

	const auto * merged = scan.find_active_content("LEVI", "flag_list");
	REQUIRE(merged != nullptr);
	REQUIRE(read_data_flags(*merged) == 3);

	fs::remove(master_path);
	fs::remove(plugin1_path);
	fs::remove(plugin2_path);
}

static std::string make_npc_record(const std::string & npc_id, uint32_t flag_value)
{
	return make_record("NPC_", make_sub("NAME", make_string(npc_id)) + make_sub("FLAG", make_uint32(flag_value)));
}

static uint32_t read_npc_flag(const std::string & content)
{
	const auto flag_pos = content.find("FLAG");
	REQUIRE(flag_pos != std::string::npos);

	uint32_t value = 0;
	std::memcpy(&value, content.data() + flag_pos + 8, 4);
	return value;
}

TEST_CASE("auto_merge_t::execute, NPC FLAG merges per bit from plugin files", "[i]")
{
	namespace fs = std::filesystem;

	const auto master_body = make_tes3_header_record() + make_npc_record("guard", 0);
	const auto plugin1_body = make_tes3_header_record() + make_npc_record("guard", 0x0001);
	const auto plugin2_body = make_tes3_header_record() + make_npc_record("guard", 0x0002);

	const auto master_path = temp_plugin_path("yampt_npc_flag_master.esm");
	const auto plugin1_path = temp_plugin_path("yampt_npc_flag_p1.esp");
	const auto plugin2_path = temp_plugin_path("yampt_npc_flag_p2.esp");
	write_plugin_file(master_path, master_body);
	write_plugin_file(plugin1_path, plugin1_body);
	write_plugin_file(plugin2_path, plugin2_body);

	plugin_scan_t scan;
	scan.load_plugin(master_path);
	scan.load_plugin(plugin1_path);
	scan.load_plugin(plugin2_path);
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.execute();

	const auto * merged = scan.find_active_content("NPC_", "guard");
	REQUIRE(merged != nullptr);
	REQUIRE(read_npc_flag(*merged) == 0x0003);

	fs::remove(master_path);
	fs::remove(plugin1_path);
	fs::remove(plugin2_path);
}

static std::string make_land(int32_t grid_x, int32_t grid_y, const std::string & height_data)
{
	std::string intv;
	intv.append(reinterpret_cast<const char *>(&grid_x), 4);
	intv.append(reinterpret_cast<const char *>(&grid_y), 4);

	auto body = make_sub("INTV", intv);
	body += make_sub("DATA", make_uint32(1));
	body += make_sub("VHGT", height_data);
	return make_record("LAND", body);
}

TEST_CASE("auto_merge_t::execute, LAND record excluded from merged patch", "[i]")
{
	namespace fs = std::filesystem;

	const auto master_body = make_tes3_header_record() + make_land(0, 0, std::string(64, '\x01'));
	const auto plugin_body = make_tes3_header_record() + make_land(0, 0, std::string(64, '\x02'));

	const auto master_path = temp_plugin_path("yampt_land_master.esm");
	const auto plugin_path = temp_plugin_path("yampt_land_plugin.esp");
	write_plugin_file(master_path, master_body);
	write_plugin_file(plugin_path, plugin_body);

	plugin_scan_t scan;
	scan.load_plugin(master_path);
	scan.load_plugin(plugin_path);
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.execute();

	REQUIRE(scan.find_active_content("LAND", "GRID[0,0]") == nullptr);

	fs::remove(master_path);
	fs::remove(plugin_path);
}

static std::string make_cell_data(uint32_t cell_flags, int32_t grid_x, int32_t grid_y)
{
	std::string result(12, '\0');
	std::memcpy(result.data(), &cell_flags, 4);
	std::memcpy(result.data() + 4, &grid_x, 4);
	std::memcpy(result.data() + 8, &grid_y, 4);
	return result;
}

static std::string make_interior_cell_zero_fog(const std::string & name)
{
	const std::string ambi(16, '\0');
	return make_record(
	    "CELL",
	    make_sub("NAME", make_string(name)) + make_sub("DATA", make_cell_data(0x01, 0, 0)) + make_sub("AMBI", ambi));
}

static std::string make_exterior_cell(const std::string & name, int32_t grid_x, int32_t grid_y)
{
	return make_record(
	    "CELL", make_sub("NAME", make_string(name)) + make_sub("DATA", make_cell_data(0x00, grid_x, grid_y)));
}

static std::string make_summon_creature(const std::string & creature_id)
{
	return make_record("CREA", make_sub("NAME", make_string(creature_id)));
}

// Merges the given record bodies (first one is the master) with fixes on and returns the record written to the
// merged patch, or an empty string when the merge wrote nothing for it.
static std::string merge_with_exclusions(
    const std::vector<std::string> & records,
    const std::vector<exclude_rule_t> & rules,
    const std::string & rec_type,
    const std::string & record_id)
{
	namespace fs = std::filesystem;

	std::vector<std::string> paths;
	plugin_scan_t scan;
	for (size_t i = 0; i < records.size(); ++i)
	{
		const auto path = temp_plugin_path("yampt_excl_fix_" + std::to_string(i) + (i == 0 ? ".esm" : ".esp"));
		write_plugin_file(path, make_tes3_header_record() + records[i]);
		scan.load_plugin(path);
		paths.push_back(path);
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	merge_config_t config;
	config.exclusions.set_rules(rules);

	auto_merge_t merge(scan);
	merge.set_config(config);
	merge.execute();

	const auto * merged = scan.find_active_content(rec_type, record_id);
	std::string result = merged ? *merged : std::string();

	for (const auto & path : paths)
		fs::remove(path);

	return result;
}

TEST_CASE("auto_merge_t::execute, fog fix follows exclusion rules", "[i]")
{
	const std::vector<std::string> records { make_interior_cell_zero_fog("Fog Cell") };
	const exclude_rule_t by_type { exclude_kind_t::record_type, "CELL" };
	const exclude_rule_t by_id { exclude_kind_t::record_id, merge_exclusions::anchored_id_token("Fog Cell") };
	const exclude_rule_t other_type { exclude_kind_t::record_type, "CREA" };

	REQUIRE_FALSE(merge_with_exclusions(records, {}, "CELL", "Fog Cell").empty());
	REQUIRE_FALSE(merge_with_exclusions(records, { other_type }, "CELL", "Fog Cell").empty());
	REQUIRE(merge_with_exclusions(records, { by_type }, "CELL", "Fog Cell").empty());
	REQUIRE(merge_with_exclusions(records, { by_id }, "CELL", "Fog Cell").empty());
}

TEST_CASE("auto_merge_t::execute, summon fix follows exclusion rules", "[i]")
{
	const std::vector<std::string> records { make_summon_creature("clannfear_summon") };
	const exclude_rule_t by_type { exclude_kind_t::record_type, "CREA" };
	const exclude_rule_t by_id { exclude_kind_t::record_id, merge_exclusions::anchored_id_token("clannfear_summon") };
	const exclude_rule_t other_type { exclude_kind_t::record_type, "CELL" };

	REQUIRE_FALSE(merge_with_exclusions(records, {}, "CREA", "clannfear_summon").empty());
	REQUIRE_FALSE(merge_with_exclusions(records, { other_type }, "CREA", "clannfear_summon").empty());
	REQUIRE(merge_with_exclusions(records, { by_type }, "CREA", "clannfear_summon").empty());
	REQUIRE(merge_with_exclusions(records, { by_id }, "CREA", "clannfear_summon").empty());
}

TEST_CASE("auto_merge_t::execute, cell name fix follows exclusion rules", "[i]")
{
	const std::vector<std::string> records { make_exterior_cell("Old Name", 3, 4),
		                                     make_exterior_cell("New Name", 3, 4),
		                                     make_exterior_cell("Old Name", 3, 4) };
	const exclude_rule_t by_type { exclude_kind_t::record_type, "CELL" };
	const exclude_rule_t by_id { exclude_kind_t::record_id, merge_exclusions::anchored_id_token("GRID[3,4]") };
	const exclude_rule_t other_type { exclude_kind_t::record_type, "CREA" };

	REQUIRE(merge_with_exclusions(records, {}, "CELL", "GRID[3,4]").find("New Name") != std::string::npos);
	REQUIRE(merge_with_exclusions(records, { other_type }, "CELL", "GRID[3,4]").find("New Name") != std::string::npos);
	REQUIRE(merge_with_exclusions(records, { by_type }, "CELL", "GRID[3,4]").empty());
	REQUIRE(merge_with_exclusions(records, { by_id }, "CELL", "GRID[3,4]").empty());
}

static std::string make_header_with_masters(const std::vector<std::string> & masters)
{
	auto body = make_sub("HEDR", std::string(300, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", make_string(master)) + make_sub("DATA", std::string(8, '\0'));
	return make_record("TES3", body);
}

static std::string make_ref_group(uint32_t raw_frmr, const std::string & object_id, const std::string & owner)
{
	return make_sub("FRMR", make_uint32(raw_frmr)) + make_sub("NAME", make_string(object_id)) +
	       make_sub("ANAM", make_string(owner)) + make_sub("DATA", std::string(24, '\0'));
}

static std::string make_ref_cell(const std::string & refs)
{
	return make_record(
	    "CELL", make_sub("NAME", make_string("Ref Cell")) + make_sub("DATA", make_cell_data(0x01, 0, 0)) + refs);
}

static std::vector<uint32_t> read_raw_frmr_values(const std::string & content)
{
	std::vector<uint32_t> values;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (view.type == "FRMR")
			values.push_back(read_frmr_raw_index(view.data, view.size));
	}
	return values;
}

struct ref_master_result_t
{
	std::vector<std::string> patch_masters;
	std::vector<std::string> ref_owners;
};

// Load order M1.esm, M2.esm, B.esp, X.esp, C.esp. M2 places reference 1 (a chest owned by owner_m2) in Ref Cell.
// B and X (masters M1, M2) and C (masters M1, M2, B) override it: B keeps the owner, X changes it to owner_x, and C
// wins and keeps owner_m2, so the merge writes the chest with owner_x. M1 touches the cell only when
// first_master_has_cell is set. The merged patch master list is built and the references rebased onto it the way
// saving does; the result names the file each merged reference points at through that list.
static ref_master_result_t merge_ref_cell(bool first_master_has_cell, const std::vector<exclude_rule_t> & rules)
{
	namespace fs = std::filesystem;

	const std::string master_1 = "yampt_frmr_m1.esm";
	const std::string master_2 = "yampt_frmr_m2.esm";
	const std::string plugin_b = "yampt_frmr_b.esp";
	const std::string plugin_x = "yampt_frmr_x.esp";
	const std::string plugin_c = "yampt_frmr_c.esp";
	const uint32_t ref_in_m2 = (2u << 24) | 1u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ master_1, make_header_with_masters({}) + (first_master_has_cell ? make_ref_cell("") : "") },
		{ master_2, make_header_with_masters({}) + make_ref_cell(make_ref_group(1, "chest", "owner_m2")) },
		{ plugin_b,
		  make_header_with_masters({ master_1, master_2 }) +
		      make_ref_cell(make_ref_group(ref_in_m2, "chest", "owner_m2")) },
		{ plugin_x,
		  make_header_with_masters({ master_1, master_2 }) +
		      make_ref_cell(make_ref_group(ref_in_m2, "chest", "owner_x")) },
		{ plugin_c,
		  make_header_with_masters({ master_1, master_2, plugin_b }) +
		      make_ref_cell(make_ref_group(ref_in_m2, "chest", "owner_m2")) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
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

	ref_master_result_t result;
	for (const int index : save_routing::select_merge_master_indices(
	         { entry_plugin_indices, filenames, config.exclusions, active_index, owner_indices }))
		result.patch_masters.push_back(filenames[index]);

	scan.rebase_active_masters(result.patch_masters);

	if (const auto * merged = scan.find_active_content("CELL", "Ref Cell"))
	{
		for (const auto raw : read_raw_frmr_values(*merged))
		{
			const uint32_t master_byte = raw >> 24;
			const bool in_range = master_byte >= 1 && master_byte <= result.patch_masters.size();
			result.ref_owners.push_back(
			    in_range ? result.patch_masters[master_byte - 1] : "master " + std::to_string(master_byte));
		}
	}

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));

	return result;
}

TEST_CASE("auto_merge_t::execute, merged cell reference points at its owner when a master has no merged record", "[i]")
{
	const auto result = merge_ref_cell(false, {});

	CHECK(result.ref_owners == std::vector<std::string> { "yampt_frmr_m2.esm" });
	CHECK(
	    std::find(result.patch_masters.begin(), result.patch_masters.end(), "yampt_frmr_m1.esm") ==
	    result.patch_masters.end());
}

TEST_CASE("auto_merge_t::execute, merged cell reference points at its owner when another master is excluded", "[i]")
{
	const auto result = merge_ref_cell(true, { { exclude_kind_t::file, "yampt_frmr_m1.esm" } });

	CHECK(result.ref_owners == std::vector<std::string> { "yampt_frmr_m2.esm" });
	CHECK(
	    std::find(result.patch_masters.begin(), result.patch_masters.end(), "yampt_frmr_m1.esm") ==
	    result.patch_masters.end());
}

TEST_CASE("auto_merge_t::execute, merged cell reference is left out when its owner is excluded", "[i]")
{
	const auto result = merge_ref_cell(false, { { exclude_kind_t::file, "yampt_frmr_m2.esm" } });

	CHECK(result.ref_owners.empty());
	CHECK(
	    std::find(result.patch_masters.begin(), result.patch_masters.end(), "yampt_frmr_m2.esm") ==
	    result.patch_masters.end());
}

// Load order M1.esm, M2.esm, P.esp. M2 places reference 1 (a chest) in Ref Cell. P has masters M1 and M2 and overrides
// the chest, so its reference carries master number 2. M1 has no record, so the merged patch never lists it and its
// master list differs from P's. The cell is copied by hand from P into the merged patch the way yEditor does, then the
// patch master list is built and the references rebased the way saving does. The result names the file each
// reference in the merged patch points at through that list.
static ref_master_result_t copy_ref_cell_by_hand()
{
	namespace fs = std::filesystem;

	const std::string master_1 = "yampt_copy_m1.esm";
	const std::string master_2 = "yampt_copy_m2.esm";
	const std::string plugin_p = "yampt_copy_p.esp";
	const uint32_t ref_in_m2 = (2u << 24) | 1u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ master_1, make_header_with_masters({}) },
		{ master_2, make_header_with_masters({}) + make_ref_cell(make_ref_group(1, "chest", "owner_m2")) },
		{ plugin_p,
		  make_header_with_masters({ master_1, master_2 }) +
		      make_ref_cell(make_ref_group(ref_in_m2, "chest", "owner_p")) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	int source_index = -1;
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
	{
		if (scan.plugin_filename(i) == plugin_p)
			source_index = i;
	}

	const auto * entry = scan.find("CELL", "Ref Cell");
	REQUIRE(entry != nullptr);
	for (const auto & version : entry->versions)
	{
		if (version.plugin_idx == source_index)
			scan.copy_record_to_active(source_index, version.record_index);
	}
	scan.rebuild_conflicts();

	std::vector<std::vector<int>> entry_plugin_indices;
	for (const auto & each : scan.entries())
	{
		auto & indices = entry_plugin_indices.emplace_back();
		for (const auto & version : each.versions)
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

	ref_master_result_t result;
	for (const int index : save_routing::select_merge_master_indices(
	         { entry_plugin_indices, filenames, merge_exclusions_t {}, active_index, owner_indices }))
		result.patch_masters.push_back(filenames[index]);

	scan.rebase_active_masters(result.patch_masters);

	if (const auto * merged = scan.find_active_content("CELL", "Ref Cell"))
	{
		for (const auto raw : read_raw_frmr_values(*merged))
		{
			const uint32_t master_byte = raw >> 24;
			const bool in_range = master_byte >= 1 && master_byte <= result.patch_masters.size();
			result.ref_owners.push_back(
			    in_range ? result.patch_masters[master_byte - 1] : "master " + std::to_string(master_byte));
		}
	}

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));

	return result;
}

TEST_CASE("plugin_scan_t::copy_record_to_active, copied cell reference points at its owner", "[i]")
{
	const auto result = copy_ref_cell_by_hand();

	CHECK(result.ref_owners == std::vector<std::string> { "yampt_copy_m2.esm" });
	CHECK(
	    std::find(result.patch_masters.begin(), result.patch_masters.end(), "yampt_copy_m1.esm") ==
	    result.patch_masters.end());
}

static std::string make_named_ref_cell(const std::string & name, const std::string & refs)
{
	return make_record(
	    "CELL", make_sub("NAME", make_string(name)) + make_sub("DATA", make_cell_data(0x01, 0, 0)) + refs);
}

static int find_plugin_index(const plugin_scan_t & scan, const std::string & filename)
{
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
	{
		if (scan.plugin_filename(i) == filename)
			return i;
	}
	return -1;
}

static size_t count_log_lines(const std::vector<merge_log_entry_t> & log, const std::string & text)
{
	return static_cast<size_t>(std::count_if(log.begin(), log.end(), [&](const merge_log_entry_t & entry) {
		return entry.message.find(text) != std::string::npos;
	}));
}

// Load order base.esm, X.esp, Y.esp, late.esm. In Ref Cell, Y adds a crate whose master number names late.esm, which
// is loaded after Y (wrong load order). In Other Cell, X and Y change different base references, so that cell needs a
// real merge. The whole Ref Cell is left out of the merged patch with one log line. Other Cell is still merged.
TEST_CASE("auto_merge_t::execute, cell with a reference whose master is loaded later is left out whole", "[i]")
{
	namespace fs = std::filesystem;

	const std::string base = "yampt_block_base.esm";
	const std::string plugin_x = "yampt_block_x.esp";
	const std::string plugin_y = "yampt_block_y.esp";
	const std::string late = "yampt_block_late.esm";
	const uint32_t base_chest = (1u << 24) | 1u;
	const uint32_t base_barrel = (1u << 24) | 2u;
	const uint32_t late_crate = (2u << 24) | 5u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ base,
		  make_header_with_masters({}) + make_named_ref_cell("Ref Cell", make_ref_group(1, "chest", "o_base")) +
		      make_named_ref_cell(
		          "Other Cell", make_ref_group(1, "chest", "o_base") + make_ref_group(2, "barrel", "o_base")) },
		{ plugin_x,
		  make_header_with_masters({ base }) +
		      make_named_ref_cell("Ref Cell", make_ref_group(base_chest, "chest", "o_x")) +
		      make_named_ref_cell(
		          "Other Cell",
		          make_ref_group(base_chest, "chest", "o_x") + make_ref_group(base_barrel, "barrel", "o_base")) },
		{ plugin_y,
		  make_header_with_masters({ base, late }) +
		      make_named_ref_cell(
		          "Ref Cell",
		          make_ref_group(base_chest, "chest", "o_base") + make_ref_group(late_crate, "crate", "o_y")) +
		      make_named_ref_cell(
		          "Other Cell",
		          make_ref_group(base_chest, "chest", "o_base") + make_ref_group(base_barrel, "barrel", "o_y")) },
		{ late, make_header_with_masters({}) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.set_config(merge_config_t {});
	merge.execute();

	CHECK(scan.find_active_content("CELL", "Ref Cell") == nullptr);

	const auto * other = scan.find_active_content("CELL", "Other Cell");
	REQUIRE(other != nullptr);
	CHECK(other->find("o_x") != std::string::npos);
	CHECK(other->find("o_y") == std::string::npos);

	const auto & log = merge.log_entries();
	CHECK(count_log_lines(log, "[warning] CELL \"Ref Cell\"") == 1);
	CHECK(count_log_lines(log, "reference 5 of " + plugin_y) == 1);
	CHECK(count_log_lines(log, "the load order is wrong or a master is missing") == 1);
	CHECK(count_log_lines(log, "[warning]") == 1);
	CHECK(count_log_lines(log, "merge 3-way: CELL \"Other Cell\"") == 1);

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
}

// Load order base.esm, Y.esp, Z.esp, late.esm. Only Y, which Z overrides, has the reference to late.esm (loaded after
// Y). The winning version in Z is clean, yet the cell is left out of the merged patch.
TEST_CASE("auto_merge_t::execute, cell broken only in a plugin that does not win is left out", "[i]")
{
	namespace fs = std::filesystem;

	const std::string base = "yampt_block_nw_base.esm";
	const std::string plugin_y = "yampt_block_nw_y.esp";
	const std::string plugin_z = "yampt_block_nw_z.esp";
	const std::string late = "yampt_block_nw_late.esm";
	const uint32_t base_chest = (1u << 24) | 1u;
	const uint32_t late_crate = (2u << 24) | 5u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ base, make_header_with_masters({}) + make_named_ref_cell("Ref Cell", make_ref_group(1, "chest", "o_base")) },
		{ plugin_y,
		  make_header_with_masters({ base, late }) +
		      make_named_ref_cell(
		          "Ref Cell",
		          make_ref_group(base_chest, "chest", "o_y") + make_ref_group(late_crate, "crate", "o_y")) },
		{ plugin_z,
		  make_header_with_masters({ base }) +
		      make_named_ref_cell("Ref Cell", make_ref_group(base_chest, "chest", "o_z")) },
		{ late, make_header_with_masters({}) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.set_config(merge_config_t {});
	merge.execute();

	CHECK(scan.find_active_content("CELL", "Ref Cell") == nullptr);

	const auto & log = merge.log_entries();
	CHECK(count_log_lines(log, "[warning] CELL \"Ref Cell\"") == 1);
	CHECK(count_log_lines(log, "reference 5 of " + plugin_y) == 1);
	CHECK(count_log_lines(log, plugin_z) == 0);

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
}

// Load order base.esm, P.esp, Q.esp, late.esm. Bad Cell has a reference to late.esm in P. Mixed Cell is clean in P and
// broken in Q. Good Cell is clean everywhere. A hand copy of the two blocked cells, from any plugin, changes nothing
// in the active plugin. Good Cell is copied.
TEST_CASE("plugin_scan_t::copy_record_to_active, blocked cell is not copied and changes nothing", "[i]")
{
	namespace fs = std::filesystem;

	const std::string base = "yampt_block_copy_base.esm";
	const std::string plugin_p = "yampt_block_copy_p.esp";
	const std::string plugin_q = "yampt_block_copy_q.esp";
	const std::string late = "yampt_block_copy_late.esm";
	const uint32_t base_chest = (1u << 24) | 1u;
	const uint32_t late_crate = (2u << 24) | 7u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ base,
		  make_header_with_masters({}) + make_named_ref_cell("Bad Cell", make_ref_group(1, "chest", "o_base")) +
		      make_named_ref_cell("Mixed Cell", make_ref_group(1, "chest", "o_base")) +
		      make_named_ref_cell("Good Cell", make_ref_group(1, "chest", "o_base")) },
		{ plugin_p,
		  make_header_with_masters({ base, late }) +
		      make_named_ref_cell(
		          "Bad Cell", make_ref_group(base_chest, "chest", "o_p") + make_ref_group(late_crate, "crate", "o_p")) +
		      make_named_ref_cell("Mixed Cell", make_ref_group(base_chest, "chest", "o_p")) +
		      make_named_ref_cell("Good Cell", make_ref_group(base_chest, "chest", "o_p")) },
		{ plugin_q,
		  make_header_with_masters({ base, late }) +
		      make_named_ref_cell(
		          "Mixed Cell",
		          make_ref_group(base_chest, "chest", "o_q") + make_ref_group(late_crate, "crate", "o_q")) },
		{ late, make_header_with_masters({}) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	const int source_index = find_plugin_index(scan, plugin_p);
	REQUIRE(source_index >= 0);
	for (const std::string cell : { "Bad Cell", "Mixed Cell", "Good Cell" })
	{
		const auto * entry = scan.find("CELL", cell);
		REQUIRE(entry != nullptr);
		for (const auto & version : entry->versions)
		{
			if (version.plugin_idx == source_index)
				scan.copy_record_to_active(source_index, version.record_index);
		}
	}

	CHECK(scan.find_active_content("CELL", "Bad Cell") == nullptr);
	CHECK(scan.find_active_content("CELL", "Mixed Cell") == nullptr);
	CHECK(scan.active_record_count() == 1);

	const auto * good = scan.find_active_content("CELL", "Good Cell");
	REQUIRE(good != nullptr);
	CHECK(good->find("chest") != std::string::npos);

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
}

// Load order base.esm, P.esp, Q.esp, late.esm. P has masters base.esm and late.esm. The checks the merge and every
// copy action use must name the broken reference and its plugin, look at every version of the cell, and leave other
// record types alone.
TEST_CASE("plugin_scan_t::record_broken_reason, names every plugin with a broken placed reference", "[i]")
{
	namespace fs = std::filesystem;

	const std::string base = "yampt_ref_reason_base.esm";
	const std::string plugin_p = "yampt_ref_reason_p.esp";
	const std::string plugin_q = "yampt_ref_reason_q.esp";
	const std::string late = "yampt_ref_reason_late.esm";
	const uint32_t own = 3u;
	const uint32_t from_base = (1u << 24) | 4u;
	const uint32_t from_late = (2u << 24) | 5u;
	const uint32_t out_of_range = (3u << 24) | 6u;

	const std::vector<std::pair<std::string, std::string>> files {
		{ base, make_header_with_masters({}) },
		{ plugin_p,
		  make_header_with_masters({ base, late }) +
		      make_named_ref_cell("Late Cell", make_ref_group(from_late, "chest", "o")) +
		      make_named_ref_cell(
		          "Clean Cell", make_ref_group(own, "chest", "o") + make_ref_group(from_base, "a", "o")) +
		      make_named_ref_cell("Both Cell", make_ref_group(from_late, "chest", "o")) },
		{ plugin_q,
		  make_header_with_masters({ base }) +
		      make_named_ref_cell("Late Cell", make_ref_group(from_base, "chest", "o")) +
		      make_named_ref_cell("Both Cell", make_ref_group(out_of_range, "chest", "o")) },
		{ late, make_header_with_masters({}) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.rebuild_conflicts();

	const int source_index = find_plugin_index(scan, plugin_p);
	REQUIRE(source_index >= 0);

	CHECK(scan.broken_ref_reason(source_index, own).empty());
	CHECK(scan.broken_ref_reason(source_index, from_base).empty());
	const auto late_reason = scan.broken_ref_reason(source_index, from_late);
	CHECK(late_reason.find("reference 5 of " + plugin_p) != std::string::npos);
	CHECK(late_reason.find("not loaded before") != std::string::npos);
	CHECK(late_reason.find("the load order is wrong or a master is missing") != std::string::npos);
	CHECK(
	    scan.broken_ref_reason(find_plugin_index(scan, plugin_q), out_of_range).find("invalid master") !=
	    std::string::npos);

	const auto group_of = [](uint32_t raw)
	{ return make_named_ref_cell("Any Cell", make_ref_group(raw, "chest", "o")); };
	CHECK(scan.first_broken_ref_reason(source_index, group_of(from_base)).empty());
	CHECK(scan.first_broken_ref_reason(source_index, group_of(from_late)) == late_reason);

	// Broken in P only: the reason names P and not Q, although Q is loaded later and would win.
	const auto late_cell = scan.record_broken_reason("CELL", "Late Cell");
	CHECK(late_cell.find(plugin_p) != std::string::npos);
	CHECK(late_cell.find(plugin_q) == std::string::npos);

	CHECK(scan.record_broken_reason("CELL", "Clean Cell").empty());
	CHECK(scan.record_broken_reason("CELL", "No Such Cell").empty());
	CHECK(scan.record_broken_reason("STAT", "Late Cell").empty());

	// Broken in both plugins: one reason per plugin.
	const auto both_cell = scan.record_broken_reason("CELL", "Both Cell");
	CHECK(both_cell.find(plugin_p) != std::string::npos);
	CHECK(both_cell.find(plugin_q) != std::string::npos);
	CHECK(both_cell.find("invalid master") != std::string::npos);

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
}

static std::string make_moved_ref_group(
    uint32_t raw_frmr,
    const std::string & object_id,
    int32_t grid_x,
    int32_t grid_y)
{
	std::string destination(8, '\0');
	std::memcpy(destination.data(), &grid_x, 4);
	std::memcpy(destination.data() + 4, &grid_y, 4);
	return make_sub("MVRF", make_uint32(raw_frmr)) + make_sub("CNDT", destination) +
	       make_ref_group(raw_frmr, object_id, "");
}

static size_t count_moved_markers_without_their_reference(const std::string & content)
{
	size_t orphans = 0;
	bool marker_open = false;
	uint32_t marker_index = 0;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (view.type == "MVRF")
		{
			orphans += marker_open ? 1 : 0;
			marker_open = true;
			marker_index = read_frmr_raw_index(view.data, view.size) & 0x00FFFFFF;
			continue;
		}

		if (view.type != "FRMR" || !marker_open)
			continue;

		orphans += (read_frmr_raw_index(view.data, view.size) & 0x00FFFFFF) == marker_index ? 0 : 1;
		marker_open = false;
	}
	return orphans + (marker_open ? 1 : 0);
}

static size_t count_sub_records(const std::string & content, const std::string & sub_type)
{
	size_t total = 0;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
		total += view.type == sub_type ? 1 : 0;
	return total;
}

static std::vector<uint32_t> read_raw_marker_values(const std::string & content)
{
std::vector<uint32_t> values;
sub_record_iter_t iter(content);
sub_record_view_t view;
while (iter.next(view))
{
if (view.type == "MVRF")
values.push_back(read_frmr_raw_index(view.data, view.size));
}
return values;
}
static std::string localize_moved_ref_cell(const std::string & cell_content, const std::string & excluded_owner)
{
	namespace fs = std::filesystem;

	const std::string master_1 = "yampt_moved_m1.esm";
	const std::string master_2 = "yampt_moved_m2.esm";
	const std::string plugin_p = "yampt_moved_p.esp";

	const std::vector<std::pair<std::string, std::string>> files {
		{ master_1, make_header_with_masters({}) },
		{ master_2, make_header_with_masters({}) },
		{ plugin_p, make_header_with_masters({ master_1, master_2 }) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");

	const auto localized = scan.localize_cell_refs_to_active(
	    find_plugin_index(scan, plugin_p), cell_content, [&](const std::string & owner) {
		return owner == excluded_owner;
	});

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
	return localized;
}

TEST_CASE(
    "plugin_scan_t::localize_cell_refs_to_active, moved reference of an excluded owner leaves no orphan marker",
    "[i]")
{
	const uint32_t moved_in_m2 = (2u << 24) | 1u;
	const auto cell_content = make_ref_cell(
	    make_ref_group(3, "chest", "") + make_moved_ref_group(moved_in_m2, "barrel", 4, 5) +
	    make_ref_group(9, "crate", ""));
	REQUIRE(count_moved_markers_without_their_reference(cell_content) == 0);

	const auto localized = localize_moved_ref_cell(cell_content, "yampt_moved_m2.esm");

	CHECK(read_raw_frmr_values(localized).size() == 2);
	CHECK(count_moved_markers_without_their_reference(localized) == 0);
	CHECK(count_sub_records(localized, "MVRF") == 0);
	CHECK(count_sub_records(localized, "CNDT") == 0);
}

TEST_CASE(
    "plugin_scan_t::localize_cell_refs_to_active, first moved reference of an excluded owner drops its marker",
    "[i]")
{
	const uint32_t moved_in_m2 = (2u << 24) | 1u;
	const auto cell_content =
	    make_ref_cell(make_moved_ref_group(moved_in_m2, "barrel", 4, 5) + make_ref_group(9, "crate", ""));

	const auto localized = localize_moved_ref_cell(cell_content, "yampt_moved_m2.esm");

	CHECK(read_raw_frmr_values(localized).size() == 1);
	CHECK(count_sub_records(localized, "MVRF") == 0);
	CHECK(count_sub_records(localized, "CNDT") == 0);
}

TEST_CASE(
    "plugin_scan_t::localize_cell_refs_to_active, moved reference of an owner that is not excluded keeps its marker",
    "[i]")
{
	const uint32_t moved_in_m2 = (2u << 24) | 1u;
	const auto cell_content = make_ref_cell(
	    make_ref_group(3, "chest", "") + make_moved_ref_group(moved_in_m2, "barrel", 4, 5) +
	    make_ref_group(9, "crate", ""));

	const auto localized = localize_moved_ref_cell(cell_content, "yampt_moved_m1.esm");

	CHECK(read_raw_frmr_values(localized).size() == 3);
	CHECK(count_sub_records(localized, "MVRF") == 1);
	CHECK(count_sub_records(localized, "CNDT") == 1);
	CHECK(count_moved_markers_without_their_reference(localized) == 0);
}

TEST_CASE(
    "plugin_scan_t::localize_cell_refs_to_active, kept moved reference gets the same master number on marker and reference",
    "[i]")
{
const uint32_t moved_in_m1 = (1u << 24) | 1u;
const auto cell_content = make_ref_cell(
    make_ref_group(3, "chest", "") + make_moved_ref_group(moved_in_m1, "barrel", 4, 5) +
    make_ref_group(9, "crate", ""));

const auto localized = localize_moved_ref_cell(cell_content, "yampt_moved_m2.esm");

const auto marker_values = read_raw_marker_values(localized);
const auto reference_values = read_raw_frmr_values(localized);
REQUIRE(marker_values.size() == 1);
REQUIRE(reference_values.size() == 3);
CHECK(marker_values[0] == reference_values[1]);
CHECK((marker_values[0] >> 24) == 2u);
CHECK((marker_values[0] & 0x00FFFFFFu) == 1u);
}

TEST_CASE("plugin_scan_t::rebase_active_masters, moved reference marker is rebased with its reference", "[i]")
{
namespace fs = std::filesystem;
const std::string master_1 = "yampt_rebase_m1.esm";
const std::string master_2 = "yampt_rebase_m2.esm";
const std::string plugin_p = "yampt_rebase_p.esp";
const uint32_t moved_in_m2 = (2u << 24) | 1u;
const std::vector<std::pair<std::string, std::string>> files {
{ master_1, make_header_with_masters({}) },
{ master_2, make_header_with_masters({}) },
{ plugin_p,
  make_header_with_masters({ master_1, master_2 }) +
      make_ref_cell(make_moved_ref_group(moved_in_m2, "barrel", 4, 5)) },
};
plugin_scan_t scan;
for (const auto & [name, body] : files)
{
write_plugin_file(temp_plugin_path(name), body);
scan.load_plugin(temp_plugin_path(name));
}
scan.set_active_plugin("Merged Patch.esp");
scan.rebuild_conflicts();
const auto source_index = find_plugin_index(scan, plugin_p);
const auto * entry = scan.find("CELL", "Ref Cell");
REQUIRE(entry != nullptr);
for (const auto & version : entry->versions)
{
if (version.plugin_idx == source_index)
scan.copy_record_to_active(source_index, version.record_index);
}

scan.rebase_active_masters({ master_1, master_2 });

const auto * merged = scan.find_active_content("CELL", "Ref Cell");
REQUIRE(merged != nullptr);
const auto marker_values = read_raw_marker_values(*merged);
const auto reference_values = read_raw_frmr_values(*merged);
REQUIRE(marker_values.size() == 1);
REQUIRE(reference_values.size() == 1);
CHECK(reference_values[0] == moved_in_m2);
CHECK(marker_values[0] == reference_values[0]);
for (const auto & [name, body] : files)
fs::remove(temp_plugin_path(name));
}
TEST_CASE("plugin_scan_t::patch_sub_record_from_plugin, copied reference gets a master number of the active plugin", "[i]")
{
namespace fs = std::filesystem;
const std::string master_1 = "yampt_copysub_m1.esm";
const std::string master_2 = "yampt_copysub_m2.esm";
const std::string plugin_p = "yampt_copysub_p.esp";
const uint32_t reference_in_m2 = (2u << 24) | 7u;
const std::vector<std::pair<std::string, std::string>> files {
{ master_1, make_header_with_masters({}) },
{ master_2, make_header_with_masters({}) },
{ plugin_p, make_header_with_masters({ master_1, master_2 }) },
};

plugin_scan_t scan;
for (const auto & [name, body] : files)
{
write_plugin_file(temp_plugin_path(name), body);
scan.load_plugin(temp_plugin_path(name));
}
scan.set_active_plugin("Merged Patch.esp");

const int reference_binary_idx = 2;
plugin_scan_t::sub_record_copy_t copy;
copy.merge_content = make_ref_cell("");
copy.source_content = make_ref_cell(make_ref_group(reference_in_m2, "barrel", ""));
copy.sub_type = "FRMR";
copy.binary_idx = reference_binary_idx;
const auto result = scan.patch_sub_record_from_plugin(find_plugin_index(scan, plugin_p), copy);

REQUIRE(result.success);
const auto references = read_raw_frmr_values(result.content);
REQUIRE(references.size() == 1);
const auto & active_masters = scan.master_list(scan.active_plugin_index());
REQUIRE(active_masters.size() == 1);
CHECK(active_masters[0] == master_2);
CHECK((references[0] >> 24) == 1u);
CHECK((references[0] & 0x00FFFFFFu) == 7u);

for (const auto & [name, body] : files)
fs::remove(temp_plugin_path(name));
}

TEST_CASE("plugin_scan_t::patch_field_from_plugin, copied reference field gets a master number of the active plugin", "[i]")
{
	namespace fs = std::filesystem;
	const std::string master_1 = "yampt_copyfld_m1.esm";
	const std::string master_2 = "yampt_copyfld_m2.esm";
	const std::string plugin_p = "yampt_copyfld_p.esp";
	const uint32_t reference_in_m2 = (2u << 24) | 7u;
	const std::vector<std::pair<std::string, std::string>> files {
		{ master_1, make_header_with_masters({}) },
		{ master_2, make_header_with_masters({}) },
		{ plugin_p, make_header_with_masters({ master_1, master_2 }) },
	};

	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");

	const int reference_binary_idx = 2;
	const int object_index_field = 0;
	plugin_scan_t::field_copy_t copy;
	copy.sub_record.merge_content = make_ref_cell(make_ref_group(7u, "barrel", ""));
	copy.sub_record.source_content = make_ref_cell(make_ref_group(reference_in_m2, "barrel", ""));
	copy.sub_record.sub_type = "FRMR";
	copy.sub_record.binary_idx = reference_binary_idx;
	copy.record_type = "CELL";
	copy.sub_size = 4;
	copy.field_idx = object_index_field;
	const auto result = scan.patch_field_from_plugin(find_plugin_index(scan, plugin_p), copy);

	REQUIRE(result.success);
	const auto references = read_raw_frmr_values(result.content);
	REQUIRE(references.size() == 1);
	const auto & active_masters = scan.master_list(scan.active_plugin_index());
	REQUIRE(active_masters.size() == 1);
	CHECK(active_masters[0] == master_2);
	CHECK((references[0] >> 24) == 1u);
	CHECK((references[0] & 0x00FFFFFFu) == 7u);

	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
}

static std::string make_zero_fog_ref_cell(const std::string & refs)
{
	return make_record(
	    "CELL",
	    make_sub("NAME", make_string("Ref Cell")) + make_sub("DATA", make_cell_data(0x01, 0, 0)) +
	        make_sub("AMBI", std::string(16, '\0')) + refs);
}

struct fog_reference_merge_t
{
	std::string merged;
	std::vector<merge_log_entry_t> log;
	std::vector<std::string> owner_files;
};

static fog_reference_merge_t merge_zero_fog_ref_cell(const merge_config_t & config)
{
	namespace fs = std::filesystem;
	const std::string base = "yampt_fogref_base.esm";
	const std::string plugin_x = "yampt_fogref_x.esp";
	const std::string plugin_y = "yampt_fogref_y.esp";
	const uint32_t base_chest = (1u << 24) | 1u;
	const uint32_t base_barrel = (1u << 24) | 2u;
	const std::vector<std::pair<std::string, std::string>> files {
		{ base,
		  make_header_with_masters({}) +
		      make_zero_fog_ref_cell(make_ref_group(1, "chest", "o_base") + make_ref_group(2, "barrel", "o_base")) },
		{ plugin_x,
		  make_header_with_masters({ base }) +
		      make_zero_fog_ref_cell(
		          make_ref_group(base_chest, "chest", "o_x") + make_ref_group(base_barrel, "barrel", "o_x")) },
		{ plugin_y,
		  make_header_with_masters({ base }) +
		      make_zero_fog_ref_cell(
		          make_sub("MVRF", make_uint32(base_chest)) + make_sub("CNDT", std::string(8, '\0')) +
		          make_ref_group(base_chest, "chest", "o_base") + make_ref_group(base_barrel, "barrel", "o_base")) },
	};
	plugin_scan_t scan;
	for (const auto & [name, body] : files)
	{
		write_plugin_file(temp_plugin_path(name), body);
		scan.load_plugin(temp_plugin_path(name));
	}
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();
	auto_merge_t merge(scan);
	merge.set_config(config);
	merge.execute();
	fog_reference_merge_t result;
	if (const auto * merged = scan.find_active_content("CELL", "Ref Cell"))
		result.merged = *merged;
	result.log = merge.log_entries();
	result.owner_files = scan.active_ref_owner_files();
	for (const auto & [name, body] : files)
		fs::remove(temp_plugin_path(name));
	return result;
}

TEST_CASE("auto_merge_t::execute, fog fix keeps the references of a merged cell", "[i]")
{
	const auto result = merge_zero_fog_ref_cell(merge_config_t {});
	const auto & merged = result.merged;
	REQUIRE_FALSE(merged.empty());
	const auto reference_values = read_raw_frmr_values(merged);
	const auto marker_values = read_raw_marker_values(merged);
	REQUIRE(reference_values.size() == 2);
	REQUIRE(marker_values.size() == 1);
	CHECK(marker_values[0] == reference_values[0]);
	CHECK((reference_values[0] & 0x00FFFFFFu) == 1u);
	CHECK((reference_values[1] & 0x00FFFFFFu) == 2u);
	CHECK((reference_values[0] >> 24) == (reference_values[1] >> 24));
	CHECK(merged.find("o_base") == std::string::npos);
	CHECK(count_moved_markers_without_their_reference(merged) == 0);
	CHECK(result.owner_files == std::vector<std::string> { "yampt_fogref_base.esm" });
	const auto ambi_offset = merged.find("AMBI");
	REQUIRE(ambi_offset != std::string::npos);
	float fixed_fog = 0.0f;
	std::memcpy(&fixed_fog, merged.data() + ambi_offset + 8 + 12, sizeof(float));
	CHECK(fixed_fog == Catch::Approx(0.01f));
	CHECK(count_log_lines(result.log, "fog fix: \"Ref Cell\"") == 1);
}

TEST_CASE("auto_merge_t::execute, merged cell keeps one move marker for a moved first reference", "[i]")
{
	merge_config_t config;
	config.fog_fix_enabled = false;
	const auto result = merge_zero_fog_ref_cell(config);
	REQUIRE_FALSE(result.merged.empty());
	const auto reference_values = read_raw_frmr_values(result.merged);
	const auto marker_values = read_raw_marker_values(result.merged);
	REQUIRE(reference_values.size() == 2);
	REQUIRE(marker_values.size() == 1);
	CHECK(marker_values[0] == reference_values[0]);
	CHECK(count_moved_markers_without_their_reference(result.merged) == 0);
}
TEST_CASE("leveled_list_merge_t::merge, intermediate deletion under an unchanged winner gives the deleted record", "[u]")
{
const auto base = make_record("LEVI", make_levi_header("list_id", 1, 0, 1) + make_levi_entry("iron_sword", 1));
const auto deleted = make_record("LEVI", make_sub("NAME", make_string("list_id")) + make_sub("DELE", make_uint32(0)));
leveled_list_input_t input;
input.rec_type = "LEVI";
input.record_id = "list_id";
input.version_contents = { base, deleted, base };
const auto result = leveled_list_merge_t::merge(input);
REQUIRE(result.changed);
CHECK(result.content == deleted);
}
TEST_CASE("leveled_list_merge_t::merge, winner deletion keeps the winner record", "[u]")
{
const auto base = make_record("LEVC", make_sub("NAME", make_string("list_id")) + make_sub("DATA", make_uint32(1)) +
                                          make_sub("NNAM", std::string(1, '\0')) + make_sub("INDX", make_uint32(1)) +
                                          make_levc_entry("rat", 1));
const auto deleted = make_record("LEVC", make_sub("NAME", make_string("list_id")) + make_sub("DELE", make_uint32(0)));
leveled_list_input_t input;
input.rec_type = "LEVC";
input.record_id = "list_id";
input.version_contents = { base, deleted };
const auto result = leveled_list_merge_t::merge(input);
CHECK_FALSE(result.changed);
CHECK(result.content == deleted);
}
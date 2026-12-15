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

TEST_CASE("leveled_list_merge_t::merge, one mod removes one mod keeps deletion wins", "[u]")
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
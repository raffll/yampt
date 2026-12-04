#include "../../yampt.editor/source/model/view_tree_model.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/plugin_scan.hpp>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	const auto size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header;
	header += rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + subs;
}

std::string make_string_field(const std::string & text)
{
	return text + std::string(1, '\0');
}

std::string make_uint16(uint16_t value)
{
	std::string result(2, '\0');
	std::memcpy(result.data(), &value, 2);
	return result;
}

std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

std::string make_tes3_header_record()
{
	return make_record("TES3", make_sub("HEDR", std::string(300, '\0')));
}

std::string levi_entry(const std::string & item_id, uint16_t level)
{
	return make_sub("INAM", make_string_field(item_id)) + make_sub("INTV", make_uint16(level));
}

std::string make_levi(const std::vector<std::string> & items)
{
	std::string subs = make_sub("NAME", make_string_field("l_test_list")) + make_sub("DATA", make_uint32(1)) +
	                   make_sub("NNAM", std::string(1, '\0')) +
	                   make_sub("INDX", make_uint32(static_cast<uint32_t>(items.size())));
	for (const auto & item : items)
		subs += levi_entry(item, 1);

	return make_tes3_header_record() + make_record("LEVI", subs);
}

std::string npco_item(const std::string & item_id)
{
	std::string data(36, '\0');
	const uint32_t count = 1;
	std::memcpy(data.data(), &count, 4);
	const auto id = make_string_field(item_id);
	std::memcpy(data.data() + 4, id.data(), std::min<size_t>(32, id.size()));
	return data;
}

std::string make_cont(const std::vector<std::string> & items)
{
	std::string subs =
	    make_sub("NAME", make_string_field("test_barrel")) + make_sub("FNAM", make_string_field("Barrel"));
	for (const auto & item : items)
		subs += make_sub("NPCO", npco_item(item));

	return make_tes3_header_record() + make_record("CONT", subs);
}

std::string write_plugin_file(const std::string & filename, const std::string & body)
{
	const auto path = (std::filesystem::temp_directory_path() / filename).string();
	std::ofstream file(path, std::ios::binary);
	file.write(body.data(), body.size());
	return path;
}

void load_record(
    plugin_scan_t & scan,
    view_tree_model_t & model,
    const std::string & master_path,
    const std::string & plugin_path,
    const std::string & rec_type,
    const std::string & rec_id)
{
	REQUIRE(scan.load_plugin(master_path));
	REQUIRE(scan.load_plugin(plugin_path));
	scan.rebuild_conflicts();

	const auto * entry = scan.find(rec_type, rec_id);
	REQUIRE(entry != nullptr);
	model.set_record(scan, *entry);
}

} // namespace

TEST_CASE("view_tree_model_t::set_record, leveled list items align by item id across plugins", "[u]")
{
	const auto master_path = write_plugin_file("yampt_align_levi.esm", make_levi({ "l_item_a", "l_item_b" }));
	const auto plugin_path = write_plugin_file("yampt_align_levi.esp", make_levi({ "l_item_b", "l_item_a" }));

	plugin_scan_t scan;
	view_tree_model_t model;
	load_record(scan, model, master_path, plugin_path, "LEVI", "l_test_list");

	size_t item_rows = 0;
	for (const auto & row : model.rows())
	{
		if (row.label.rfind("Item #", 0) != 0)
			continue;

		++item_rows;
		REQUIRE(row.values.size() >= 2);
		CHECK(row.values[0] == row.values[1]);
	}

	CHECK(item_rows == 2);

	std::filesystem::remove(master_path);
	std::filesystem::remove(plugin_path);
}

TEST_CASE("view_tree_model_t::set_record, container items align by item id across plugins", "[u]")
{
	const auto master_path =
	    write_plugin_file("yampt_align_cont.esm", make_cont({ "misc_com_bottle_01", "misc_com_bottle_02" }));
	const auto plugin_path =
	    write_plugin_file("yampt_align_cont.esp", make_cont({ "misc_com_bottle_02", "misc_com_bottle_01" }));

	plugin_scan_t scan;
	view_tree_model_t model;
	load_record(scan, model, master_path, plugin_path, "CONT", "test_barrel");

	size_t npco_rows = 0;
	for (const auto & row : model.rows())
	{
		if (row.type != "NPCO")
			continue;

		++npco_rows;
		CHECK(row.all_identical);
	}

	CHECK(npco_rows == 2);

	std::filesystem::remove(master_path);
	std::filesystem::remove(plugin_path);
}

TEST_CASE("view_tree_model_t::set_record, leveled list item listed twice in one plugin shows twice", "[u]")
{
	const auto master_path = write_plugin_file("yampt_dup_levi.esm", make_levi({ "l_item_a", "l_item_b" }));
	const auto plugin_path = write_plugin_file("yampt_dup_levi.esp", make_levi({ "l_item_a", "l_item_a", "l_item_b" }));

	plugin_scan_t scan;
	view_tree_model_t model;
	load_record(scan, model, master_path, plugin_path, "LEVI", "l_test_list");

	std::vector<std::vector<std::string>> item_values;
	for (const auto & row : model.rows())
	{
		if (row.label.rfind("Item #", 0) == 0)
			item_values.push_back(row.values);
	}

	REQUIRE(item_values.size() == 3);
	CHECK(item_values[0][0] == "l_item_a");
	CHECK(item_values[0][1] == "l_item_a");
	CHECK(item_values[1][0] != "l_item_a");
	CHECK(item_values[1][1] == "l_item_a");
	CHECK(item_values[2][0] == "l_item_b");
	CHECK(item_values[2][1] == "l_item_b");

	std::filesystem::remove(master_path);
	std::filesystem::remove(plugin_path);
}

TEST_CASE("view_tree_model_t::set_record, container item listed twice in one plugin shows twice", "[u]")
{
	const auto master_path =
	    write_plugin_file("yampt_dup_cont.esm", make_cont({ "misc_com_bottle_01", "misc_com_bottle_02" }));
	const auto plugin_path = write_plugin_file(
	    "yampt_dup_cont.esp", make_cont({ "misc_com_bottle_01", "misc_com_bottle_01", "misc_com_bottle_02" }));

	plugin_scan_t scan;
	view_tree_model_t model;
	load_record(scan, model, master_path, plugin_path, "CONT", "test_barrel");

	std::vector<bool> npco_identical;
	for (const auto & row : model.rows())
	{
		if (row.type == "NPCO")
			npco_identical.push_back(row.all_identical);
	}

	REQUIRE(npco_identical.size() == 3);
	CHECK(npco_identical[0]);
	CHECK_FALSE(npco_identical[1]);
	CHECK(npco_identical[2]);

	std::filesystem::remove(master_path);
	std::filesystem::remove(plugin_path);
}

namespace {

std::string make_condition(char slot, const std::string & variable, uint32_t value)
{
	return make_sub("SCVR", std::string(1, slot) + "4JX4" + variable) + make_sub("INTV", make_uint32(value));
}

std::string make_info_plugin(const std::vector<std::string> & conditions)
{
	const auto dial =
	    make_record("DIAL", make_sub("NAME", make_string_field("test topic")) + make_sub("DATA", std::string(1, '\0')));
	std::string subs = make_sub("INAM", make_string_field("1234567890")) + make_sub("PNAM", std::string(1, '\0')) +
	                   make_sub("NNAM", std::string(1, '\0')) + make_sub("NAME", make_string_field("Hello."));
	for (const auto & condition : conditions)
		subs += condition;

	return make_tes3_header_record() + dial + make_record("INFO", subs);
}

std::vector<std::vector<std::string>> condition_values(const view_tree_model_t & model)
{
	std::vector<std::vector<std::string>> result;
	for (const auto & row : model.rows())
	{
		if (row.label.rfind("Condition #", 0) == 0)
			result.push_back(row.values);
	}

	return result;
}

} // namespace

TEST_CASE("view_tree_model_t::set_record, dialogue conditions are shown by position", "[u]")
{
	const auto master_path = write_plugin_file(
	    "yampt_info_cond.esm",
	    make_info_plugin({ make_condition('0', "BM_Rumors", 50), make_condition('1', "NoLore", 0) }));
	const auto plugin_path = write_plugin_file(
	    "yampt_info_cond.esp",
	    make_info_plugin(
	        { make_condition('0', "Other_Quest", 10),
	          make_condition('1', "BM_Rumors", 50),
	          make_condition('2', "NoLore", 0) }));

	plugin_scan_t scan;
	view_tree_model_t model;
	load_record(scan, model, master_path, plugin_path, "INFO", "test topic|1234567890");

	const auto conditions = condition_values(model);

	REQUIRE(conditions.size() == 3);
	CHECK(conditions[0][0].find("BM_Rumors") != std::string::npos);
	CHECK(conditions[0][1].find("Other_Quest") != std::string::npos);
	CHECK(conditions[1][0].find("NoLore") != std::string::npos);
	CHECK(conditions[1][1].find("BM_Rumors") != std::string::npos);
	CHECK(conditions[2][0].find("NoLore") == std::string::npos);
	CHECK(conditions[2][1].find("NoLore") != std::string::npos);

	std::filesystem::remove(master_path);
	std::filesystem::remove(plugin_path);
}

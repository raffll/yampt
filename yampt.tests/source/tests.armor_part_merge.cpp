#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/conflict_slots.hpp>
#include <decoder/sub_record_iter.hpp>
#include <scanner/auto_merge.hpp>
#include <scanner/plugin_scan.hpp>
#include <scanner/sub_record_merge.hpp>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

// ARMO and CLOT body parts are INDX (1 byte, the biped slot) followed by an optional BNAM (male part) and an optional
// CNAM (female part). These tests merge synthetic records whose parts differ between plugins and check the result
// against the rules OpenMW's reader enforces (components/esm3/loadarmo.cpp and loadclot.cpp, PartReferenceList::add).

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
	header.append(std::string(8, '\0'));
	return header + subs;
}

static std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

struct part_t
{
	uint8_t slot = 0;
	std::string male;
	std::string female;
};

static std::string make_part(const part_t & part)
{
	auto result = make_sub("INDX", std::string(1, static_cast<char>(part.slot)));
	if (!part.male.empty())
		result += make_sub("BNAM", make_string(part.male));
	if (!part.female.empty())
		result += make_sub("CNAM", make_string(part.female));
	return result;
}

static std::string make_item(const std::string & rec_type, const std::vector<part_t> & parts)
{
	const std::string data_type = rec_type == "ARMO" ? "AODT" : "CTDT";
	auto body = make_sub("NAME", make_string("test_item")) + make_sub("MODL", make_string("item.nif")) +
	            make_sub(data_type, std::string(rec_type == "ARMO" ? 24 : 12, '\0'));
	for (const auto & part : parts)
		body += make_part(part);
	body += make_sub("ENAM", make_string("test_enchantment"));
	return make_record(rec_type, body);
}

// Reads the body parts the way OpenMW does and returns an empty string when the record loads, or the reason it
// would fail: INDX must be 1 byte, BNAM may only follow INDX, and CNAM may only follow INDX or that part's BNAM.
static std::string openmw_part_error(const std::string & content, std::vector<part_t> & parts)
{
	parts.clear();
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	std::string previous;
	while (iter.next(view))
	{
		const std::string data(view.data, view.size);
		if (view.type == "INDX")
		{
			if (view.size != 1)
				return "INDX of " + std::to_string(view.size) + " bytes";
			parts.push_back({ static_cast<uint8_t>(data[0]), {}, {} });
		}
		else if (view.type == "BNAM")
		{
			if (previous != "INDX")
				return "BNAM after " + previous;
			parts.back().male = data.substr(0, data.find('\0'));
		}
		else if (view.type == "CNAM")
		{
			if (previous != "INDX" && previous != "BNAM")
				return "CNAM after " + previous;
			parts.back().female = data.substr(0, data.find('\0'));
		}
		previous = view.type;
	}
	return {};
}

static bool same_parts(const std::vector<part_t> & lhs, const std::vector<part_t> & rhs)
{
	if (lhs.size() != rhs.size())
		return false;
	for (size_t i = 0; i < lhs.size(); ++i)
	{
		if (lhs[i].slot != rhs[i].slot || lhs[i].male != rhs[i].male || lhs[i].female != rhs[i].female)
			return false;
	}
	return true;
}

static std::vector<part_t> merge_parts(
    const std::string & rec_type,
    const std::vector<std::vector<part_t>> & versions,
    std::string & error)
{
	merge_input_t input;
	input.rec_type = rec_type;
	input.record_id = "test_item";
	for (const auto & parts : versions)
		input.version_contents.push_back(make_item(rec_type, parts));

	const auto result = sub_record_merge_t::merge(input);
	std::vector<part_t> merged;
	error = openmw_part_error(result.content, merged);
	return merged;
}

static const part_t helm { 1, "a_helm", "" };
static const part_t cuirass { 3, "a_cuirass", "a_cuirass_f" };
static const part_t boots { 7, "a_boots", "" };

TEST_CASE("sub_record_merge_t::merge, armor part added by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		std::string error;
		const auto merged = merge_parts(rec_type, { { helm }, { helm, boots }, { helm } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, boots }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor part removed by an earlier plugin is removed", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		std::string error;
		const auto merged = merge_parts(rec_type, { { helm, boots }, { helm }, { helm, boots } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor BNAM changed by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_male { cuirass.slot, "b_cuirass", cuirass.female };
		std::string error;
		const auto merged = merge_parts(rec_type, { { cuirass }, { new_male }, { cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { new_male }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor CNAM changed by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_female { cuirass.slot, cuirass.male, "b_cuirass_f" };
		std::string error;
		const auto merged = merge_parts(rec_type, { { cuirass }, { new_female }, { cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { new_female }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor BNAM and CNAM changed by two plugins land in the same part", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_male { cuirass.slot, "b_cuirass", cuirass.female };
		const part_t new_female { cuirass.slot, cuirass.male, "c_cuirass_f" };
		std::string error;
		const auto merged = merge_parts(
		    rec_type, { { helm, cuirass }, { helm, new_male }, { helm, new_female }, { helm, cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, { cuirass.slot, "b_cuirass", "c_cuirass_f" } }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor parts in a different order are written as valid parts", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_boots { boots.slot, "b_boots", "" };
		std::string error;
		const auto merged = merge_parts(
		    rec_type, { { helm, cuirass, boots }, { boots, cuirass, helm }, { helm, cuirass, new_boots } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, cuirass, new_boots }));
	}
}

static std::string make_item_with_value(const std::string & rec_type, const std::vector<part_t> & parts, char value)
{
	const std::string data_type = rec_type == "ARMO" ? "AODT" : "CTDT";
	const std::string zero_data(rec_type == "ARMO" ? 24 : 12, '\0');
	auto value_data = zero_data;
	value_data.front() = value;
	const auto zero_sub = make_sub(data_type, zero_data);
	auto content = make_item(rec_type, parts);
	content.replace(content.find(zero_sub), zero_sub.size(), make_sub(data_type, value_data));
	return content;
}

TEST_CASE(
    "sub_record_merge_t::merge, armor parts in the winner's order are not rewritten when only data changed",
    "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t groin { 4, "a_groin", "" };
		const part_t left_upper_leg { 22, "a_ul", "" };
		const part_t right_upper_leg { 21, "a_ul", "" };
		const std::vector<part_t> parts { groin, left_upper_leg, right_upper_leg };
		merge_input_t input;
		input.rec_type = rec_type;
		input.record_id = "test_item";
		input.version_contents = { make_item_with_value(rec_type, parts, 70),
			                       make_item_with_value(rec_type, parts, 70),
			                       make_item_with_value(rec_type, parts, 20) };

		const auto result = sub_record_merge_t::merge(input);

		CHECK_FALSE(result.changed);
		CHECK(result.content == input.version_contents.back());
	}
}

static std::string changed_data_sub(const std::string & rec_type, char value)
{
		auto data_bytes = std::string(rec_type == "ARMO" ? 24 : 12, '\0');
		data_bytes.front() = value;
		return make_sub(rec_type == "ARMO" ? "AODT" : "CTDT", data_bytes);
}

TEST_CASE(
		"sub_record_merge_t::merge, sub-record after the parts stays after them in the winner's part order",
		"[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t groin { 4, "a_groin", "" };
		const part_t left_upper_leg { 22, "a_ul", "" };
		const std::vector<part_t> master_parts { groin, left_upper_leg };
		const std::vector<part_t> winner_parts { left_upper_leg, groin };
		auto winner = make_item_with_value(rec_type, winner_parts, 0);
		const auto master_enchantment = make_sub("ENAM", make_string("test_enchantment"));
		const auto winner_enchantment = make_sub("ENAM", make_string("test_enchantmenX"));
		winner.replace(winner.find(master_enchantment), master_enchantment.size(), winner_enchantment);
		merge_input_t input;
		input.rec_type = rec_type;
		input.record_id = "test_item";
		input.version_contents = { make_item_with_value(rec_type, master_parts, 0),
																								make_item_with_value(rec_type, master_parts, 5),
																								winner };

		const auto result = sub_record_merge_t::merge(input);

		std::vector<part_t> merged;
		REQUIRE(openmw_part_error(result.content, merged).empty());
		REQUIRE(merged.size() == 2);
		CHECK(merged[0].slot == 22);
		CHECK(merged[1].slot == 4);
		CHECK(result.content.find(changed_data_sub(rec_type, 5)) != std::string::npos);
		const auto enchantment_position = result.content.find(winner_enchantment);
		REQUIRE(enchantment_position != std::string::npos);
		CHECK(enchantment_position > result.content.find(make_sub("INDX", std::string(1, '\x04'))));
	}
}

static std::string make_plugin_header(const std::vector<std::string> & masters)
{
	auto body = make_sub("HEDR", std::string(300, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", make_string(master)) + make_sub("DATA", std::string(8, '\0'));
	return make_record("TES3", body);
}

TEST_CASE("auto_merge_t::execute, ARMO and CLOT changed only by the last plugin are not written to the patch", "[i]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t groin { 4, "a_groin", "" };
		const part_t left_upper_leg { 22, "a_ul", "" };
		const part_t right_upper_leg { 21, "a_ul", "" };
		const std::vector<part_t> parts { groin, left_upper_leg, right_upper_leg };
		const auto master_content = make_item_with_value(rec_type, parts, 70);
		const auto winner_content = make_item_with_value(rec_type, parts, 20);
		const auto temp_dir = test_temp::dir();
		const std::vector<std::pair<std::string, std::string>> files {
				{ "yampt_armor_master.esm", make_plugin_header({}) + master_content },
				{ "yampt_armor_identical.esm", make_plugin_header({ "yampt_armor_master.esm" }) + master_content },
				{ "yampt_armor_winner.esm",
				  make_plugin_header({ "yampt_armor_master.esm", "yampt_armor_identical.esm" }) + winner_content },
		};
		plugin_scan_t scan;
		for (const auto & [name, body] : files)
		{
				const auto path = (temp_dir / name).string();
				std::ofstream(path, std::ios::binary).write(body.data(), static_cast<std::streamsize>(body.size()));
				scan.load_plugin(path);
		}
		scan.set_active_plugin("Merged Patch.esp");
		scan.rebuild_conflicts();

		auto_merge_t merge(scan);
		merge.execute();

		CHECK(scan.active_record_count() == 0);
		for (const auto & [name, body] : files)
				std::filesystem::remove(temp_dir / name);
	}
}

TEST_CASE("conflict_slots::build, ARMO and CLOT parts with 1-byte INDX align by body part slot", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const auto first = make_item(rec_type, { helm, boots });
		const auto second = make_item(rec_type, { boots });

		const auto result = conflict_slots::build(rec_type, { first, second }, { false, false });

		std::vector<const aligned_slot_t *> indx_slots;
		for (const auto & slot : result.aligned)
		{
			if (slot.key.type == "INDX")
				indx_slots.push_back(&slot);
		}

		REQUIRE(indx_slots.size() == 2);
		CHECK(indx_slots[0]->indices[0] != SIZE_MAX);
		CHECK(indx_slots[0]->indices[1] == SIZE_MAX);
		CHECK(indx_slots[1]->indices[0] != SIZE_MAX);
		CHECK(indx_slots[1]->indices[1] != SIZE_MAX);
		CHECK(result.parsed[0][indx_slots[1]->indices[0]].data[0] == static_cast<char>(boots.slot));
		CHECK(result.parsed[1][indx_slots[1]->indices[1]].data[0] == static_cast<char>(boots.slot));
	}
}

static std::string make_item_with_trailing_script(bool has_script)
{
auto body = make_sub("NAME", make_string("test_item")) + make_sub("MODL", make_string("item.nif")) +
            make_sub("AODT", std::string(24, '\0')) + make_part(helm);
if (has_script)
body += make_sub("SCRI", make_string("trailing_script"));
return make_record("ARMO", body);
}

TEST_CASE(
    "sub_record_merge_t::merge, armor trailing sub-record removed by an earlier plugin is merged without it",
    "[u]")
{
	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "test_item";
	input.version_contents = { make_item_with_trailing_script(true),
		                       make_item_with_trailing_script(false),
		                       make_item_with_trailing_script(true) };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	CHECK(result.content == make_item_with_trailing_script(false));
}

TEST_CASE("sub_record_merge_t::merge, armor enchantment added by an earlier plugin goes after the parts", "[u]")
{
	const auto with_enchantment = make_item("ARMO", { helm });
	const auto without_enchantment = make_record(
	    "ARMO",
	    make_sub("NAME", make_string("test_item")) + make_sub("MODL", make_string("item.nif")) +
	        make_sub("AODT", std::string(24, '\0')) + make_part(helm));
	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "test_item";
	input.version_contents = { without_enchantment, with_enchantment, without_enchantment };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	CHECK(result.content == with_enchantment);
}

TEST_CASE("sub_record_merge_t::merge, armor enchantment removed by an earlier plugin keeps the parts", "[u]")
{
	const auto with_enchantment = make_item("ARMO", { helm });
	auto without_enchantment = make_record(
	    "ARMO",
	    make_sub("NAME", make_string("test_item")) + make_sub("MODL", make_string("item.nif")) +
	        make_sub("AODT", std::string(24, '\0')) + make_part(helm));
	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "test_item";
	input.version_contents = { with_enchantment, without_enchantment, with_enchantment };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	CHECK(result.content == without_enchantment);
}
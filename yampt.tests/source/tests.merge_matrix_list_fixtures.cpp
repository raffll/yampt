#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <scanner/leveled_list_merge.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <tuple>
namespace {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
struct list_item_t
{
	std::string ident;
	uint16_t level;
	bool operator<(const list_item_t & other) const
	{
		return std::tie(ident, level) < std::tie(other.ident, other.level);
	}
	bool operator==(const list_item_t & other) const = default;
};
using item_list_t = std::vector<list_item_t>;
struct leveled_scenario_t
{
	std::string name;
	std::string record_type;
	std::vector<item_list_t> versions;
	std::vector<uint32_t> list_flags;
	item_list_t expected_items;
	uint32_t expected_flags;
};
std::string leveled_record(const std::string & record_type, const item_list_t & items, uint32_t list_flags)
{
	std::string body = make_sub("NAME", make_text("fixture_list")) + make_sub("DATA", little_endian(list_flags, 4)) +
	                   make_sub("NNAM", std::string(1, '\0')) +
	                   make_sub("INDX", little_endian(static_cast<uint32_t>(items.size()), 4));
	const std::string item_sub_type = leveled_item_sub_type_for(record_type);
	for (const auto & item : items)
		body += make_sub(item_sub_type, make_text(item.ident)) + make_sub("INTV", little_endian(item.level, 2));
	return make_record(record_type, body);
}
item_list_t items_of(const std::string & record_type, const std::string & content)
{
	item_list_t items;
	const std::string item_sub_type = leveled_item_sub_type_for(record_type);
	std::string current;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == item_sub_type)
			current = merge_matrix_list_support::trim_at_null(sub_record.data);
		else if (sub_record.type == "INTV")
			items.push_back({ current, static_cast<uint16_t>(static_cast<unsigned char>(sub_record.data[0])) });
	}
	std::sort(items.begin(), items.end());
	return items;
}
uint32_t data_flags_of(const std::string & content)
{
	uint32_t flags = 0;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == "DATA")
			std::memcpy(&flags, sub_record.data.data(), sizeof(flags));
	}
	return flags;
}
merge_result_t merge_leveled(const leveled_scenario_t & scenario)
{
	merge_input_t input;
	input.rec_type = scenario.record_type;
	input.record_id = "fixture_list";
	for (size_t version = 0; version < scenario.versions.size(); ++version)
		input.version_contents.push_back(
		    leveled_record(scenario.record_type, scenario.versions[version], scenario.list_flags[version]));
	return leveled_list_merge_t::merge(input);
}
std::vector<leveled_scenario_t> leveled_scenarios()
{
	constexpr uint32_t calculate_all = 1;
	constexpr uint32_t calculate_each = 2;
	return {
		{ "sc_level_change", "LEVI", { { { "dwe_long", 13 } }, { { "dwe_long", 14 } } }, { 1, 1 }, { { "dwe_long", 14 } }, 1 },
		{ "sc_level_conflict", "LEVI",
		  { { { "dwe_long", 13 } }, { { "dwe_long", 20 } }, { { "dwe_long", 30 } } }, { 1, 1, 1 }, { { "dwe_long", 30 } }, 1 },
		{ "sc_count_change", "LEVI",
		  { { { "gold_001", 1 } }, { { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 } } }, { 1, 1 },
		  { { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 } }, 1 },
		{ "sc_count_conflict", "LEVI",
		  { { { "gold_001", 1 } },
		    { { "gold_001", 1 }, { "gold_001", 1 } },
		    { { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 } } },
		  { 1, 1, 1 },
		  { { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 }, { "gold_001", 1 } }, 1 },
		{ "sc_count_not_summed", "LEVI",
		  { {}, { { "iron_sword", 1 }, { "iron_sword", 1 }, { "iron_sword", 1 } },
		    { { "iron_sword", 1 }, { "iron_sword", 1 }, { "iron_sword", 1 } } },
		  { 1, 1, 1 }, { { "iron_sword", 1 }, { "iron_sword", 1 }, { "iron_sword", 1 } }, 1 },
		{ "sc_count_from_last", "LEVI",
		  { {}, { { "iron_sword", 1 }, { "iron_sword", 1 }, { "iron_sword", 1 } }, { { "iron_sword", 1 }, { "iron_sword", 1 } } },
		  { 1, 1, 1 }, { { "iron_sword", 1 }, { "iron_sword", 1 } }, 1 },
		{ "sc_unchanged_level", "LEVI",
		  { { { "dwe_long", 13 } }, { { "dwe_long", 13 }, { "new_item", 5 } } }, { 1, 1 },
		  { { "dwe_long", 13 }, { "new_item", 5 } }, 1 },
		{ "sc_remove_item", "LEVI",
		  { { { "keep_item", 1 }, { "drop_item", 1 } }, { { "keep_item", 1 } } }, { 1, 1 }, { { "keep_item", 1 } }, 1 },
		{ "sc_add_different", "LEVI",
		  { { { "item_a", 1 } }, { { "item_a", 1 }, { "item_b", 1 } }, { { "item_a", 1 }, { "item_c", 5 } } }, { 1, 1, 1 },
		  { { "item_a", 1 }, { "item_b", 1 }, { "item_c", 5 } }, 1 },
		{ "sc_calc_flags", "LEVI",
		  { { { "iron_dagger", 1 } }, { { "iron_dagger", 1 } }, { { "iron_dagger", 1 } } }, { 0, calculate_all, calculate_each },
		  { { "iron_dagger", 1 } }, calculate_all | calculate_each },
		{ "sc_creature_list", "LEVC",
		  { { { "rat", 1 } }, { { "rat", 1 }, { "mudcrab", 3 } } }, { 1, 1 }, { { "mudcrab", 3 }, { "rat", 1 } }, 1 },
		{ "list_creatures", "LEVI",
		  { { { "rat", 1 }, { "cliff_racer", 3 } }, { { "rat", 1 }, { "kwama_forager", 2 } }, { { "rat", 1 }, { "guar", 2 } } },
		  { 1, 1, 1 }, { { "guar", 2 }, { "kwama_forager", 2 }, { "rat", 1 } }, 1 },
	};
}
std::string armor_record(const std::vector<std::pair<std::string, std::string>> & header_subs, const std::string & parts)
{
	std::string body = make_sub("NAME", make_text("fixture_armor"));
	for (const auto & [sub_type, payload] : header_subs)
		body += make_sub(sub_type, payload);
	return make_record("ARMO", body + parts);
}
std::string aodt_payload(uint32_t value, uint32_t health, uint32_t enchant_points, uint32_t armor_rating)
{
	constexpr float fixture_weight = 4.0f;
	std::string payload = little_endian(0, 4);
	payload.append(reinterpret_cast<const char *>(&fixture_weight), sizeof(fixture_weight));
	return payload + little_endian(value, 4) + little_endian(health, 4) + little_endian(enchant_points, 4) +
	       little_endian(armor_rating, 4);
}
uint32_t read_uint32(const std::string & payload, size_t offset)
{
	uint32_t value = 0;
	std::memcpy(&value, payload.data() + offset, sizeof(value));
	return value;
}
std::string sub_data(const std::string & content, const std::string & sub_type)
{
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == sub_type)
			return sub_record.data;
	}
	return {};
}
merge_result_t merge_records(const std::string & record_type, const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = record_type;
	input.record_id = "fixture_record";
	input.version_contents = versions;
	return sub_record_merge_t::merge(input);
}
std::string enam_slot(uint32_t magnitude_min, uint32_t magnitude_max)
{
	constexpr uint16_t fire_damage = 1;
	constexpr uint32_t fixture_duration = 1;
	return little_endian(fire_damage, 2) + std::string(2, '\0') + little_endian(0, 4) + little_endian(0, 4) +
	       little_endian(fixture_duration, 4) + little_endian(magnitude_min, 4) + little_endian(magnitude_max, 4);
}
std::string npco_payload(const std::string & item, int32_t count)
{
	return little_endian(static_cast<uint32_t>(count), 4) + merge_matrix_list_support::fixed_text(item, 32);
}
} // namespace
TEST_CASE("leveled_list_merge_t::merge, old fixture leveled_lists and list_creatures scenarios", "[u][matrix]")
{
	for (const auto & scenario : leveled_scenarios())
	{
		INFO(scenario.name);
		const auto result = merge_leveled(scenario);
		REQUIRE(result.changed);
		CHECK(items_of(scenario.record_type, result.content) == scenario.expected_items);
		CHECK(data_flags_of(result.content) == scenario.expected_flags);
	}
}
TEST_CASE("sub_record_merge_t::merge, old fixture NPCO inventory union by item id", "[u][matrix]")
{
	const auto inventory = [](const std::vector<std::pair<std::string, int32_t>> & entries)
	{
		std::string body = make_sub("NAME", make_text("merchant"));
		for (const auto & [item, count] : entries)
			body += make_sub("NPCO", npco_payload(item, count));
		return make_record("NPC_", body);
	};
	const std::vector<std::pair<std::string, int32_t>> base { { "gold_001", 1 }, { "iron_dagger", 1 } };
	auto first_plugin = base;
	first_plugin.push_back({ "healing_potion", 1 });
	auto second_plugin = base;
	second_plugin.push_back({ "silver_ring", 1 });
	const auto result = merge_records("NPC_", { inventory(base), inventory(first_plugin), inventory(second_plugin) });
	REQUIRE(result.changed);
	std::vector<std::string> items;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(result.content))
	{
		if (sub_record.type == "NPCO")
			items.push_back(merge_matrix_list_support::trim_at_null(sub_record.data.substr(4)));
	}
	std::sort(items.begin(), items.end());
	CHECK(items == std::vector<std::string> { "gold_001", "healing_potion", "iron_dagger", "silver_ring" });
}
TEST_CASE("sub_record_merge_t::merge, old fixture ENCH ENAM magnitude minimum raised by an intermediate", "[u][matrix]")
{
	const auto enchantment = [](const std::string & slot)
	{
		return make_record("ENCH", make_sub("NAME", make_text("ench_fire")) + make_sub("ENAM", slot));
	};
	const auto result = merge_records("ENCH", { enchantment(enam_slot(5, 10)), enchantment(enam_slot(8, 10)), enchantment(enam_slot(5, 10)) });
	REQUIRE(result.changed);
	const auto slot = sub_data(result.content, "ENAM");
	REQUIRE(slot.size() == enam_layout::slot_size);
	CHECK(read_uint32(slot, enam_layout::magnitude_min_offset) == 8);
	CHECK(read_uint32(slot, enam_layout::magnitude_max_offset) == 10);
}
TEST_CASE("sub_record_merge_t::merge, old fixture armo_field_merge AODT keeps the highest intermediate change", "[u][matrix]")
{
	const std::vector<std::array<uint32_t, 4>> values {
		{ 5000, 900, 500, 70 }, { 5000, 900, 500, 40 }, { 9500, 575, 400, 50 },
		{ 9500, 575, 400, 50 }, { 5000, 900, 500, 70 }, { 5000, 900, 500, 70 },
	};
	std::vector<std::string> versions;
	for (const auto & [value, health, enchant_points, armor_rating] : values)
		versions.push_back(armor_record({ { "MODL", make_text("A\\A_adamantium_helm.nif") },
		                                  { "FNAM", make_text("Adamantium Helmet") },
		                                  { "AODT", aodt_payload(value, health, enchant_points, armor_rating) } },
		                                ""));
	const auto result = merge_records("ARMO", versions);
	REQUIRE(result.changed);
	const auto aodt = sub_data(result.content, "AODT");
	REQUIRE(aodt.size() == 24);
	const auto expected = aodt_payload(9500, 575, 400, 50);
	CHECK(read_uint32(aodt, 8) == read_uint32(expected, 8));
	CHECK(read_uint32(aodt, 12) == read_uint32(expected, 12));
	CHECK(read_uint32(aodt, 16) == read_uint32(expected, 16));
	CHECK(read_uint32(aodt, 20) == read_uint32(expected, 20));
}
TEST_CASE("sub_record_merge_t::merge, old fixture armo_cnam female part name added only by an intermediate", "[u][matrix]")
{
	constexpr char cuirass_slot = 1;
	const auto cuirass = [](const std::string & male, const std::optional<std::string> & female)
	{
		auto parts = make_sub("INDX", std::string(1, cuirass_slot)) + make_sub("BNAM", make_text(male));
		if (female)
			parts += make_sub("CNAM", make_text(*female));
		return parts + make_sub("ENAM", make_text("daedric endurance_en"));
	};
	const auto item = [&cuirass](const std::string & model, const std::string & name, const std::string & male,
	                             const std::optional<std::string> & female)
	{
		return armor_record({ { "MODL", make_text(model) }, { "FNAM", make_text(name) } }, cuirass(male, female));
	};
	const auto result = merge_records(
	    "ARMO",
	    { item("a\\A_Dreugh_Cuirass_GND.NIF", "Dreugh Cuirass", "a_dreugh_cuirass", std::nullopt),
	      item("Anu\\uni\\a\\cuirass_dreu_gnd.nif", "Dreugh Cuirass", "uni_cuirass_dreugh", "uni_cuirass_dreugh_f"),
	      item("a\\A_Dreugh_Cuirass_GND.NIF", "Dreugh Warlord Cuirass", "a_dreugh_cuirass", std::nullopt) });
	REQUIRE(result.changed);
	CHECK(sub_data(result.content, "MODL") == make_text("Anu\\uni\\a\\cuirass_dreu_gnd.nif"));
	CHECK(sub_data(result.content, "FNAM") == make_text("Dreugh Warlord Cuirass"));
	CHECK(sub_data(result.content, "BNAM") == make_text("uni_cuirass_dreugh"));
	CHECK(sub_data(result.content, "CNAM") == make_text("uni_cuirass_dreugh_f"));
	CHECK(sub_data(result.content, "INDX") == std::string(1, cuirass_slot));
}

#include "merge_matrix/merge_matrix_guard_examples.hpp"
#include "merge_matrix/merge_matrix_guard_scenario.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include <cstring>
namespace merge_matrix_guard_examples {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
namespace {
constexpr size_t spell_data_size = 12;
constexpr size_t spell_effect_size = 24;
constexpr size_t cost_offset = 4;
constexpr size_t area_offset = 8;
constexpr size_t magnitude_min_offset = 16;
constexpr size_t magnitude_max_offset = 20;
constexpr size_t container_item_name_size = 32;
constexpr size_t container_item_size = 36;
constexpr size_t container_weight_size = 4;
constexpr size_t container_flags_size = 4;
const char * const shockball_id = "shockball";
const char * const chest_id = "Com_Chest_11_k01";
const char * const no_record_text = "no record";
const char * const example_invariant = "rule_example";
struct spell_values_t
{
	uint32_t cost;
	uint32_t area;
	uint32_t magnitude_min;
	uint32_t magnitude_max;
};
std::string build_shockball(const spell_values_t & values)
{
	auto spell_data = little_endian(0, cost_offset) + little_endian(values.cost, cost_offset);
	spell_data += little_endian(0, spell_data_size - spell_data.size());
	auto effect = std::string(spell_effect_size, '\0');
	std::memcpy(effect.data() + area_offset, &values.area, sizeof(values.area));
	std::memcpy(effect.data() + magnitude_min_offset, &values.magnitude_min, sizeof(values.magnitude_min));
	std::memcpy(effect.data() + magnitude_max_offset, &values.magnitude_max, sizeof(values.magnitude_max));
	auto body = make_sub("NAME", make_text(shockball_id)) + make_sub("FNAM", make_text("Shockball"));
	body += make_sub("SPDT", spell_data) + make_sub("ENAM", effect);
	return make_record("SPEL", body);
}
std::string build_chest(size_t item_count)
{
	auto body = make_sub("NAME", make_text(chest_id)) + make_sub("FNAM", make_text("Chest"));
	body += make_sub("CNDT", std::string(container_weight_size, '\0'));
	body += make_sub("FLAG", std::string(container_flags_size, '\0'));
	for (size_t item = 1; item <= item_count; ++item)
	{
		const auto item_name = merge_matrix_list_support::fixed_text("item_" + std::to_string(item), container_item_name_size);
		body += make_sub("NPCO", little_endian(1, container_item_size - container_item_name_size) + item_name);
	}
	return make_record("CONT", body);
}
uint32_t number_at(const std::string & content, const std::string & sub_type, size_t offset)
{
	const auto payload = merge_matrix_value_case::sub_record_value(content, sub_type);
	uint32_t number = 0;
	if (payload && payload->size() >= offset + sizeof(number))
		std::memcpy(&number, payload->data() + offset, sizeof(number));
	return number;
}
struct spell_check_t
{
	const char * name;
	const char * sub_type;
	size_t offset;
	size_t payload_size;
	uint32_t expected;
};
void check_spell_field(
    const spell_check_t & check,
    const merge_matrix_guard_scenario::scenario_result_t & result,
    merge_matrix_runner::matrix_outcome_t & outcome)
{
	++outcome.total_cases;
	const auto actual = number_at(result.effective_content, check.sub_type, check.offset);
	if (actual == check.expected)
		return;
	const auto unit = merge_matrix_list_support::list_unit("SPEL", check.sub_type, check.payload_size);
	outcome.failures.push_back({ unit,
	                             "example",
	                             "M,G,R3",
	                             { example_invariant, std::to_string(check.expected), std::to_string(actual) },
	                             std::string(merge_matrix_levels::guard_example),
	                             std::string("shockball ") + check.name });
}
std::string joined_items(const std::string & content)
{
	std::string joined;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type != "NPCO")
			continue;
		joined += (joined.empty() ? "" : ",") + merge_matrix_list_support::trim_at_null(sub_record.data.substr(4));
	}
	return joined;
}
} // namespace
void run_shockball_example(merge_matrix_runner::matrix_outcome_t & outcome)
{
	outcome.level = std::string(merge_matrix_levels::guard_example);
	const merge_matrix_guard_scenario::scenario_t scenario {
		"SPEL",
		shockball_id,
		{ build_shockball({ 14, 10, 2, 40 }), build_shockball({ 7, 5, 2, 20 }), build_shockball({ 14, 10, 1, 20 }) },
		1,
		true
	};
	const auto result = merge_matrix_guard_scenario::run_scenario(scenario);
	check_spell_field({ "cost", "SPDT", cost_offset, spell_data_size, 7 }, result, outcome);
	check_spell_field({ "area", "ENAM", area_offset, spell_effect_size, 5 }, result, outcome);
	check_spell_field({ "magnitude_min", "ENAM", magnitude_min_offset, spell_effect_size, 1 }, result, outcome);
	check_spell_field({ "magnitude_max", "ENAM", magnitude_max_offset, spell_effect_size, 20 }, result, outcome);
}
void run_chest_example(merge_matrix_runner::matrix_outcome_t & outcome)
{
	outcome.level = std::string(merge_matrix_levels::guard_example);
	const merge_matrix_guard_scenario::scenario_t scenario {
		"CONT", chest_id, { build_chest(5), build_chest(1), build_chest(5) }, 2, true
	};
	const auto result = merge_matrix_guard_scenario::run_scenario(scenario);
	const auto unit = merge_matrix_list_support::list_unit("CONT", "NPCO", container_item_size);
	const auto expected_items = joined_items(build_chest(5));
	const auto actual_items = joined_items(result.effective_content);
	outcome.total_cases += 2;
	const std::string detail = "Com_Chest_11_k01 ";
	if (expected_items != actual_items)
		outcome.failures.push_back({ unit, "example", "M,P,G", { example_invariant, expected_items, actual_items },
		                             std::string(merge_matrix_levels::guard_example), detail + "items" });
	if (result.written_content)
		outcome.failures.push_back({ unit, "example", "M,P,G", { example_invariant, no_record_text, "record written" },
		                             std::string(merge_matrix_levels::guard_example), detail + "merged record" });
}
} // namespace merge_matrix_guard_examples

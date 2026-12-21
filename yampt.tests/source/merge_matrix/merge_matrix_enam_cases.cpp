#include "merge_matrix/merge_matrix_enam_cases.hpp"
#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <optional>
namespace merge_matrix_enam_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
using merge_matrix_value_case::value_extractor_t;
namespace {
constexpr int bystander_symbol = 9;
constexpr int last_bystander_symbol = 8;
constexpr size_t first_slot = 0;
constexpr size_t second_slot = 1;
constexpr size_t bystander_effect_count = 2;
const std::string enam_sub_type = "ENAM";
merge_unit_t slot_unit(const std::string & record_type)
{
	return merge_matrix_list_support::list_unit(record_type, enam_sub_type, enam_layout::slot_size);
}
std::string slot_payload(const std::string & record_type, int symbol)
{
	return merge_matrix_record_builder::unit_payload(slot_unit(record_type), symbol);
}
std::string build_effects(const std::string & record_type, const std::vector<std::string> & slots)
{
	using merge_matrix_list_support::make_sub;
	std::string body = make_sub("NAME", merge_matrix_list_support::make_text("matrix_record"));
	for (const auto & slot : slots)
		body += make_sub(enam_sub_type, slot);
	return merge_matrix_list_support::make_record(record_type, body);
}
value_extractor_t slot_extractor(size_t slot_index)
{
	return [slot_index](const std::string & content) -> std::optional<std::string>
	{
		size_t seen = 0;
		for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
		{
			if (sub_record.type == enam_sub_type && seen++ == slot_index)
				return sub_record.data;
		}
		return std::nullopt;
	};
}
merge_matrix_list_support::check_request_t slot_check_request(
    const std::string & record_type,
    const pattern_t & pattern,
    size_t slot_index)
{
return { slot_unit(record_type), "slot=" + std::to_string(slot_index), pattern, slot_extractor(slot_index), "" };
}
merge_matrix_value_case::value_check_t slot_check(
    const std::string & record_type,
    const pattern_t & pattern,
    size_t slot_index)
{
return merge_matrix_list_support::make_check(slot_check_request(record_type, pattern, slot_index));
}merge_matrix_list_support::case_request_t slot_request(
    const std::string & record_type,
    std::string_view level,
    size_t version_count)
{
	return { record_type, level, version_count, nullptr, {} };
}
std::string with_slot_pair(const std::string & record_type, int first_symbol, int second_symbol)
{
	std::vector<std::string> slots { slot_payload(record_type, first_symbol) };
	if (merge_matrix_list_support::is_present(second_symbol))
		slots.push_back(slot_payload(record_type, second_symbol));
	return build_effects(record_type, slots);
}
case_list_t slot_pattern_cases(const std::string & record_type, bool tested_is_first)
{
	case_list_t cases;
	const auto set = tested_is_first ? pattern_set_t::value_only : pattern_set_t::with_absence;
	const auto level = tested_is_first ? merge_matrix_levels::enam_slot_first : merge_matrix_levels::enam_slot_last;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, set))
		{
			auto request = slot_request(record_type, level, version_count);
			request.build_version = [&record_type, &pattern, tested_is_first](size_t version)
			{
				if (tested_is_first)
					return with_slot_pair(record_type, pattern[version], bystander_symbol);

				return with_slot_pair(record_type, bystander_symbol, pattern[version]);
			};
			const auto tested_slot = tested_is_first ? first_slot : second_slot;
			const auto bystander_slot = tested_is_first ? second_slot : first_slot;
			request.checks.push_back(slot_check(record_type, pattern, tested_slot));
			request.checks.push_back(slot_check(record_type, pattern_t(version_count, 0), bystander_slot));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
std::vector<std::string> effect_list_variant(const std::string & record_type, int symbol)
{
	std::vector<std::string> effects { slot_payload(record_type, bystander_symbol) };
	if (merge_matrix_list_support::is_present(symbol))
		effects.push_back(slot_payload(record_type, symbol));
	effects.push_back(slot_payload(record_type, last_bystander_symbol));
	return effects;
}
std::vector<std::string> effect_payloads(const std::string & content)
{
	std::vector<std::string> payloads;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == enam_sub_type)
			payloads.push_back(sub_record.data);
	}
	return payloads;
}
std::string join_payloads(const std::vector<std::string> & payloads)
{
	std::string joined;
	for (const auto & payload : payloads)
		joined += payload;
	return joined;
}
value_extractor_t effect_list_extractor()
{
	return [](const std::string & content) -> std::optional<std::string>
	{
		const auto payloads = effect_payloads(content);
		if (payloads.size() <= bystander_effect_count)
			return std::nullopt;

		return join_payloads(payloads);
	};
}
value_extractor_t bystander_effects_extractor()
{
	return [](const std::string & content) -> std::optional<std::string>
	{
		const auto payloads = effect_payloads(content);
		if (payloads.size() < bystander_effect_count)
			return std::nullopt;

		return payloads.front() + payloads.back();
	};
}
const field_pair_rule_t * enam_pair_rule(const std::string & record_type)
{
const auto * behavior = find_record_behavior(record_type);
for (size_t rule_index = 0; behavior && rule_index < behavior->paired_rule_count; ++rule_index)
{
const auto & rule = behavior->paired_rules[rule_index];
if (enam_sub_type == rule.sub_type && rule.expected_size == enam_layout::slot_size)
return rule.pairs;
}
return nullptr;
}
bool is_value_field(const field_def_t & field)
{
const bool is_flags = field.type == field_type_t::flags_u8 || field.type == field_type_t::flags_u16 ||
                      field.type == field_type_t::flags_u32;
return !is_flags && field.type != field_type_t::bool_bit;
}
std::string field_name_at(const sub_record_schema_t & schema, size_t offset)
{
for (size_t field_index = 0; field_index < schema.field_count; ++field_index)
{
if (schema.fields[field_index].offset == offset)
return schema.fields[field_index].name;
}
return "offset " + std::to_string(offset);
}
std::vector<merge_matrix_field_units::field_unit_t> enam_field_units(const std::string & record_type)
{
const auto unit = slot_unit(record_type);
const auto * schema = find_schema(record_type, enam_sub_type, enam_layout::slot_size);
const auto * pair = enam_pair_rule(record_type);
std::vector<merge_matrix_field_units::field_unit_t> result;
for (size_t field_index = 0; schema && field_index < schema->field_count; ++field_index)
{
const auto & field = schema->fields[field_index];
if (!is_value_field(field) || (pair && field.offset == pair->max_offset))
continue;

if (pair && field.offset == pair->min_offset)
{
const auto name = field_name_at(*schema, pair->min_offset) + "+" + field_name_at(*schema, pair->max_offset);
const auto span = pair->max_offset + pair->field_size - pair->min_offset;
result.push_back({ unit, name, pair->min_offset, span });
continue;
}

result.push_back({ unit, field.name, field.offset, field.size });
}
return result;
}value_extractor_t slot_field_extractor(const merge_matrix_field_units::field_unit_t & field_unit)
{
	return [field_unit](const std::string & content) -> std::optional<std::string>
	{
		const auto slot = slot_extractor(first_slot)(content);
		if (!slot)
			return std::nullopt;

		return slot->substr(field_unit.offset, field_unit.length);
	};
}
} // namespace
case_list_t first_slot_cases(const std::string & record_type)
{
	return slot_pattern_cases(record_type, true);
}
case_list_t last_slot_cases(const std::string & record_type)
{
	return slot_pattern_cases(record_type, false);
}
case_list_t effect_list_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = slot_request(record_type, merge_matrix_levels::enam_effect_list, version_count);
			request.build_version = [&record_type, &pattern](size_t version)
			{
				return build_effects(record_type, effect_list_variant(record_type, pattern[version]));
			};
			request.checks.push_back(merge_matrix_list_support::make_check(
			    { slot_unit(record_type), "list", pattern, effect_list_extractor(), "" }));
			request.checks.push_back(merge_matrix_list_support::make_check(
			    { slot_unit(record_type), "bystanders", pattern_t(version_count, 0), bystander_effects_extractor(), "" }));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}

case_list_t slot_field_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & field_unit : enam_field_units(record_type))
	{
		for (size_t version_count = merge_matrix_list_support::smallest_version_count;
		     version_count <= merge_matrix_list_support::largest_version_count;
		     ++version_count)
		{
			for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::value_only))
			{
				auto request = slot_request(record_type, merge_matrix_levels::enam_slot_field, version_count);
				request.build_version = [&](size_t version)
				{
					const merge_matrix_record_builder::field_variant_t variant {
						field_unit.unit, field_unit.offset, field_unit.length, pattern[version]
					};
					return build_effects(
					    record_type,
					    { merge_matrix_record_builder::field_variant_payload(variant), slot_payload(record_type, bystander_symbol) });
				};
				request.checks.push_back(merge_matrix_list_support::make_check(
				    { field_unit.unit, "field=" + field_unit.name, pattern, slot_field_extractor(field_unit), "" }));
				cases.push_back(merge_matrix_list_support::make_case(request));
			}
		}
	}
	return cases;
}
} // namespace merge_matrix_enam_cases

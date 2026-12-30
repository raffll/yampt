#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <iterator>
#include <set>
namespace merge_matrix_field_units {
using merge_matrix_unit_list::merge_unit_t;
using merge_matrix_unit_list::payload_kind_t;
namespace {
constexpr size_t bits_per_byte = 8;
constexpr unsigned unsigned_bit_count = 32;
size_t flags_width(const field_def_t & field)
{
	switch (field.type)
	{
	case field_type_t::flags_u8:
		return 1;
	case field_type_t::flags_u16:
		return 2;
	case field_type_t::flags_u32:
		return 4;
	default:
		return 0;
	}
}
bool is_enam_list_unit(const merge_unit_t & unit)
{
	return is_enam_effect_list(unit.record_type) && unit.sub_type == "ENAM";
}
bool is_whole_list_unit(const merge_unit_t & unit)
{
	return whole_list_group_of(unit.record_type, unit.sub_type) != nullptr;
}
bool is_linked_bit(const bit_unit_t & bit_unit)
{
	const auto * rule = size_linked_bit_rule_for(bit_unit.unit.record_type);
	if (!rule || bit_unit.unit.sub_type != rule->flag_sub_type)
		return false;

	const auto global_bit = bit_unit.offset * bits_per_byte + bit_unit.bit_index;
	return global_bit < unsigned_bit_count && rule->bit_mask == (1u << global_bit);
}
const sub_record_schema_t * schema_of(const merge_unit_t & unit)
{
	if (unit.kind != payload_kind_t::bytes || is_enam_list_unit(unit) || is_whole_list_unit(unit))
		return nullptr;

	return find_schema(unit.record_type, unit.sub_type, unit.payload_size);
}
const paired_merge_rule_t * paired_rule_of(const merge_unit_t & unit)
{
	const auto * behavior = find_record_behavior(unit.record_type);
	for (size_t rule_index = 0; behavior && rule_index < behavior->paired_rule_count; ++rule_index)
	{
		const auto & rule = behavior->paired_rules[rule_index];
		if (unit.sub_type == rule.sub_type && unit.payload_size == rule.expected_size)
			return &rule;
	}
	return nullptr;
}
const field_pair_rule_t * pair_containing(const merge_unit_t & unit, size_t offset)
{
	const auto * rule = paired_rule_of(unit);
	for (size_t pair_index = 0; rule && pair_index < rule->pair_count; ++pair_index)
	{
		const auto & pair = rule->pairs[pair_index];
		if (offset == pair.min_offset || offset == pair.max_offset)
			return &pair;
	}
	return nullptr;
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
void append_pair_unit(std::vector<field_unit_t> & target, const merge_unit_t & unit, const field_pair_rule_t & pair)
{
	const auto * schema = find_schema(unit.record_type, unit.sub_type, unit.payload_size);
	const auto name = field_name_at(*schema, pair.min_offset) + "+" + field_name_at(*schema, pair.max_offset);
	const auto span_end = pair.max_offset + pair.field_size;
	target.push_back({ unit, name, pair.min_offset, span_end - pair.min_offset });
}
void append_value_field(std::vector<field_unit_t> & target, const merge_unit_t & unit, const field_def_t & field)
{
	if (flags_width(field) != 0 || field.type == field_type_t::bool_bit)
		return;

	if (const auto * pair = pair_containing(unit, field.offset))
	{
		if (field.offset == pair->min_offset)
			append_pair_unit(target, unit, *pair);

		return;
	}

	const size_t length = field.size == 0 ? unit.payload_size - field.offset : field.size;
	if (length == 0 || field.offset + length > unit.payload_size)
		return;

	target.push_back({ unit, field.name, field.offset, length });
}
void append_flag_bits(std::vector<bit_unit_t> & target, const merge_unit_t & unit, const field_def_t & field)
{
	const auto width = flags_width(field);
	const auto bit_count = std::min(static_cast<size_t>(field.flag_count), width * bits_per_byte);
	for (size_t bit = 0; bit < bit_count; ++bit)
	{
		const auto name = std::string(field.name) + "[" + std::to_string(bit) + "]";
		target.push_back({ unit, name, field.offset + bit / bits_per_byte, static_cast<unsigned>(bit % bits_per_byte) });
	}
}
void append_bool_bit(std::vector<bit_unit_t> & target, const merge_unit_t & unit, const field_def_t & field)
{
	const auto name = std::string(field.name) + "[" + std::to_string(field.size) + "]";
	target.push_back({ unit, name, field.offset, static_cast<unsigned>(field.size) });
}
void append_bit_units(std::vector<bit_unit_t> & target, const merge_unit_t & unit, const field_def_t & field)
{
	if (flags_width(field) != 0)
		append_flag_bits(target, unit, field);
	else if (field.type == field_type_t::bool_bit)
		append_bool_bit(target, unit, field);
}
bool is_special_mechanism_unit(const merge_unit_t & unit)
{
	return is_enam_list_unit(unit) || is_whole_list_unit(unit) || is_condition_list_sub_type(unit.record_type, unit.sub_type) ||
	       is_single_choice_sub_type(unit.record_type, unit.sub_type) || is_variable_size_unit(unit) || merge_matrix_record_builder::is_linked_flag_unit(unit);
}
bool is_later_coupled_member(const merge_unit_t & unit)
{
	const auto * coupled = coupled_unit_for(unit.record_type);
	for (size_t member_index = 1; coupled && member_index < coupled->sub_type_count; ++member_index)
	{
		if (unit.sub_type == coupled->sub_types[member_index])
			return true;
	}
	return false;
}
} // namespace
std::vector<field_unit_t> list_field_units(const std::string & record_type)
{
	std::vector<field_unit_t> result;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		const auto * schema = schema_of(unit);
		for (size_t field_index = 0; schema && field_index < schema->field_count; ++field_index)
			append_value_field(result, unit, schema->fields[field_index]);
	}
	return result;
}
std::vector<bit_unit_t> list_bit_units(const std::string & record_type)
{
	std::vector<bit_unit_t> candidates;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		const auto * schema = schema_of(unit);
		for (size_t field_index = 0; schema && field_index < schema->field_count; ++field_index)
			append_bit_units(candidates, unit, schema->fields[field_index]);
	}
	std::vector<bit_unit_t> result;
	std::copy_if(candidates.begin(), candidates.end(), std::back_inserter(result), [](const bit_unit_t & bit_unit)
	              { return !is_linked_bit(bit_unit); });
	return result;
}
std::vector<merge_unit_t> list_independence_units(const std::string & record_type)
{
	std::vector<merge_unit_t> result;
	std::set<std::string> seen_sub_types;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (!seen_sub_types.insert(unit.sub_type).second)
			continue;

		const auto largest = merge_matrix_unit_list::bystander_unit(record_type, unit.sub_type);
		if (!is_special_mechanism_unit(largest) && !is_later_coupled_member(largest))
			result.push_back(largest);
	}
	return result;
}
std::vector<merge_unit_t> list_variable_size_units(const std::string & record_type)
{
	std::vector<merge_unit_t> result;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (is_variable_size_unit(unit))
			result.push_back(unit);
	}
	return result;
}
bool is_winner_only_unit(const merge_unit_t & unit)
{
	const auto * rule = find_sub_record_rule(find_record_behavior(unit.record_type), unit.sub_type, unit.payload_size);
	if (is_condition_list_sub_type(unit.record_type, unit.sub_type) || is_single_choice_sub_type(unit.record_type, unit.sub_type))
		return false;
	return rule && (has_flag(rule->flags, sub_rule_flag_t::skip_merge) || has_flag(rule->flags, sub_rule_flag_t::skip_emit));
}
bool is_variable_size_unit(const merge_unit_t & unit)
{
	const auto * behavior = find_record_behavior(unit.record_type);
	if (!behavior)
		return false;

	for (size_t rule_index = 0; rule_index < behavior->sub_rule_count; ++rule_index)
	{
		const auto & rule = behavior->sub_rules[rule_index];
		if (unit.sub_type == rule.sub_type && has_flag(rule.flags, sub_rule_flag_t::skip_if_size_differs))
			return true;
	}
	return false;
}
bool supports_empty_value(const merge_unit_t & unit)
{
	return unit.kind == payload_kind_t::text;
}
} // namespace merge_matrix_field_units

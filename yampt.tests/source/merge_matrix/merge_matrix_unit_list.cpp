#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <cstring>
#include <set>
#include <string_view>
namespace merge_matrix_unit_list {
namespace {
constexpr size_t text_schema_size = 0;
constexpr std::string_view armor_part_index_sub_type = "INDX";
bool schema_applies(const sub_record_schema_t & schema, const merge_unit_t & unit)
{
	if (schema.sub_type != unit.sub_type)
		return false;
	return std::strcmp(schema.parent_type, "*") == 0 || schema.parent_type == unit.record_type;
}
std::set<size_t> schema_sizes(const std::string & record_type, const std::string & sub_type)
{
	const merge_unit_t probe { record_type, sub_type, payload_kind_t::text, text_schema_size };
	std::set<size_t> specific_sizes;
	std::set<size_t> wildcard_sizes;
	for (const auto & schema : all_schemas())
	{
		if (!schema_applies(schema, probe))
			continue;

		const bool is_wildcard = std::strcmp(schema.parent_type, "*") == 0;
		(is_wildcard ? wildcard_sizes : specific_sizes).insert(schema.expected_size);
	}
	return specific_sizes.empty() ? wildcard_sizes : specific_sizes;
}
const keyed_list_spec_t * keyed_spec_of(const std::string & record_type, const std::string & sub_type)
{
	size_t spec_count = 0;
	const auto * specs = keyed_list_specs_for(record_type, spec_count);
	for (size_t spec_index = 0; spec_index < spec_count; ++spec_index)
	{
		if (sub_type == specs[spec_index].sub_type)
			return &specs[spec_index];
	}
	return nullptr;
}
bool is_keyed_sub_type(const std::string & record_type, const std::string & sub_type)
{
	return keyed_spec_of(record_type, sub_type) != nullptr || is_keyed_list_sub_type(record_type, sub_type);
}
bool is_armor_part_unit(const std::string & record_type, const std::string & sub_type)
{
	const bool armor_parts = merge_strategy_for(record_type) == merge_strategy_t::armor_parts;
	return armor_parts && (sub_type == armor_part_index_sub_type || is_armor_part_sub_type(record_type, sub_type));
}
size_t single_fixed_field_size(const std::string & record_type, const std::string & sub_type)
{
	const auto * schema = find_largest_schema(record_type, sub_type);
	if (!schema || schema->expected_size != text_schema_size || schema->field_count != 1)
		return text_schema_size;
	return schema->fields[0].size;
}

merge_unit_t make_unit(const std::string & record_type, const std::string & sub_type, size_t payload_size)
{
	const auto kind = payload_size == text_schema_size ? payload_kind_t::text : payload_kind_t::bytes;
	return { record_type, sub_type, kind, payload_size };
}
std::vector<merge_unit_t> units_of_sub_type(const std::string & record_type, const std::string & sub_type)
{
	if (const auto * spec = keyed_spec_of(record_type, sub_type))
		return { make_unit(record_type, sub_type, spec->minimum_record_size) };
	const auto sizes = schema_sizes(record_type, sub_type);
	if (sizes.empty())
		return { make_unit(record_type, sub_type, text_schema_size) };
	if (const auto fixed_size = single_fixed_field_size(record_type, sub_type); fixed_size != text_schema_size)
		return { make_unit(record_type, sub_type, fixed_size) };
	std::vector<merge_unit_t> units;
	for (const auto size : sizes)
		units.push_back(make_unit(record_type, sub_type, size));
	return units;
}
} // namespace
std::vector<merge_unit_t> list_units(const std::string & record_type)
{
	const std::string record_id_type = record_id_sub_type_for(record_type);
	std::vector<merge_unit_t> units;
	for (const auto & sub_record : record_composition(record_type))
	{
		const std::string sub_type = sub_record.sub_type;
		if (sub_type == record_id_type || is_keyed_sub_type(record_type, sub_type) || is_armor_part_unit(record_type, sub_type))
			continue;
		const auto sub_units = units_of_sub_type(record_type, sub_record.sub_type);
		units.insert(units.end(), sub_units.begin(), sub_units.end());
	}
	return units;
}
merge_unit_t bystander_unit(const std::string & record_type, const std::string & sub_type)
{
	const auto sub_units = units_of_sub_type(record_type, sub_type);
	return *std::max_element(
	    sub_units.begin(),
	    sub_units.end(),
	    [](const merge_unit_t & left, const merge_unit_t & right) { return left.payload_size < right.payload_size; });
}
std::string describe_unit(const merge_unit_t & unit)
{
	const auto size_text = unit.kind == payload_kind_t::text ? std::string("text") : std::to_string(unit.payload_size);
	return unit.record_type + " " + unit.sub_type + " size=" + size_text;
}
} // namespace merge_matrix_unit_list

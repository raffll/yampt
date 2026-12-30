#include "merge_matrix/merge_matrix_field_cases.hpp"
#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <decoder/sub_record_schema.hpp>
#include <set>
namespace merge_matrix_field_cases {
using merge_matrix_case_support::bit_combo_t;
using merge_matrix_case_support::largest_version_count;
using merge_matrix_case_support::smallest_version_count;
using merge_matrix_field_units::bit_unit_t;
using merge_matrix_field_units::field_unit_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
using merge_matrix_value_case::value_case_t;
using merge_matrix_value_case::value_check_t;
namespace {
const char * const independence_fields_label = "I6";
const char * const independence_bits_label = "I8";
using payload_function_t = std::string (*)(const merge_matrix_record_builder::field_variant_t &);
struct field_request_t
{
	const field_unit_t & field_unit;
	const pattern_t & pattern;
	payload_function_t payload_of;
};
struct field_sweep_t
{
const std::vector<field_unit_t> & field_units;
payload_function_t payload_of;
std::string_view level;
};
value_case_t empty_case(const merge_unit_t & unit, std::string_view level)
{
	return { unit.record_type, std::string(level), {}, {} };
}
void add_version(value_case_t & value_case, const merge_unit_t & unit, const std::string & payload)
{
	value_case.contents.push_back(merge_matrix_record_builder::build_with_payloads({ unit, { { unit.sub_type, payload } } }));
}
value_check_t field_check(const field_unit_t & field_unit, const pattern_t & pattern)
{
	const auto & unit = field_unit.unit;
	return { unit,
		     "field=" + field_unit.name,
		     pattern,
		     merge_matrix_case_support::field_extractor(unit.sub_type, field_unit.offset, field_unit.length),
		     "",
		     merge_matrix_field_units::is_winner_only_unit(unit) };
}
value_case_t make_field_case(const field_request_t & request, std::string_view level)
{
	const auto & field_unit = request.field_unit;
	auto value_case = empty_case(field_unit.unit, level);
	for (const auto symbol : request.pattern)
		add_version(value_case, field_unit.unit, request.payload_of({ field_unit.unit, field_unit.offset, field_unit.length, symbol }));

	value_case.checks.push_back(field_check(field_unit, request.pattern));
	return value_case;
}
case_list_t cases_for_fields(const field_sweep_t & sweep)
{
	case_list_t cases;
	for (const auto & field_unit : sweep.field_units)
	{
		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			for (const auto & pattern : merge_matrix_patterns::enumerate_patterns(version_count, false))
				cases.push_back(make_field_case({ field_unit, pattern, sweep.payload_of }, sweep.level));
		}
	}
	return cases;
}
std::vector<field_unit_t> splice_capable(const std::vector<field_unit_t> & field_units)
{
	std::vector<field_unit_t> result;
	for (const auto & field_unit : field_units)
	{
		if (field_unit.length >= 2)
			result.push_back(field_unit);
	}
	return result;
}
template <typename unit_t>
std::vector<std::vector<unit_t>> group_by_unit(const std::vector<unit_t> & units)
{
	std::vector<std::vector<unit_t>> groups;
	for (const auto & member : units)
	{
		const bool starts_group = groups.empty() || groups.back().front().unit.sub_type != member.unit.sub_type ||
		                          groups.back().front().unit.payload_size != member.unit.payload_size;
		if (starts_group)
			groups.emplace_back();

		groups.back().push_back(member);
	}
	return groups;
}
size_t merge_unit_of(const field_unit_t & member)
{
	const auto * schema = find_schema(member.unit.record_type, member.unit.sub_type, member.unit.payload_size);
	for (size_t field_index = 0; schema && field_index < schema->field_count; ++field_index)
	{
		if (schema->fields[field_index].offset == member.offset)
			return schema->fields[field_index].merge_unit;
	}
	return 0;
}
std::vector<field_unit_t> one_field_per_merge_unit(const std::vector<field_unit_t> & group)
{
	std::vector<field_unit_t> result;
	std::set<size_t> seen_units;
	for (const auto & member : group)
	{
		const auto merge_unit = merge_unit_of(member);
		if (merge_unit == 0 || seen_units.insert(merge_unit).second)
			result.push_back(member);
	}
	return result;
}
std::string rotation_detail(const std::string & name, size_t rotation)
{
	return name + " rotation=" + std::to_string(rotation);
}
value_case_t make_independent_field_case(const std::vector<field_unit_t> & group, size_t version_count, size_t rotation)
{
	const auto & unit = group.front().unit;
	const auto patterns = merge_matrix_patterns::enumerate_patterns(version_count, false);
	auto value_case = empty_case(unit, merge_matrix_levels::independent_field);
	for (size_t version = 0; version < version_count; ++version)
	{
		auto payload = merge_matrix_record_builder::base_payload(unit);
		for (size_t index = 0; index < group.size(); ++index)
		{
			const auto symbol = patterns[(index + rotation) % patterns.size()][version];
			merge_matrix_record_builder::apply_field_symbol(payload, { unit, group[index].offset, group[index].length, symbol });
		}
		add_version(value_case, unit, payload);
	}
	for (size_t index = 0; index < group.size(); ++index)
	{
		auto check = field_check(group[index], patterns[(index + rotation) % patterns.size()]);
		check.detail = rotation_detail(check.detail, rotation);
		check.invariant_label = independence_fields_label;
		value_case.checks.push_back(std::move(check));
	}
	return value_case;
}
value_check_t bit_check(const bit_unit_t & bit_unit, const bit_combo_t & combo)
{
	const auto & unit = bit_unit.unit;
	return { unit,
		     "bit=" + bit_unit.name + " " + merge_matrix_case_support::describe_base_bit(combo),
		     combo.pattern,
		     merge_matrix_case_support::bit_extractor(unit.sub_type, bit_unit.offset, bit_unit.bit_index),
		     "",
		     merge_matrix_field_units::is_winner_only_unit(unit) };
}
value_case_t make_bit_case(const bit_unit_t & bit_unit, const bit_combo_t & combo)
{
	const auto & unit = bit_unit.unit;
	auto value_case = empty_case(unit, merge_matrix_levels::bit);
	for (size_t version = 0; version < combo.pattern.size(); ++version)
	{
		const merge_matrix_record_builder::bit_variant_t variant {
			unit, bit_unit.offset, bit_unit.bit_index, merge_matrix_case_support::bit_in_version(combo, version)
		};
		add_version(value_case, unit, merge_matrix_record_builder::bit_variant_payload(variant));
	}
	value_case.checks.push_back(bit_check(bit_unit, combo));
	return value_case;
}
value_case_t make_independent_bit_case(const std::vector<bit_unit_t> & group, size_t version_count, size_t rotation)
{
	const auto & unit = group.front().unit;
	const auto combos = merge_matrix_case_support::bit_combos(version_count);
	auto value_case = empty_case(unit, merge_matrix_levels::independent_bit);
	for (size_t version = 0; version < version_count; ++version)
	{
		auto payload = merge_matrix_record_builder::base_payload(unit);
		for (size_t index = 0; index < group.size(); ++index)
		{
			const auto bit_on = merge_matrix_case_support::bit_in_version(combos[(index + rotation) % combos.size()], version);
			merge_matrix_record_builder::apply_bit_value(payload, { unit, group[index].offset, group[index].bit_index, bit_on });
		}
		add_version(value_case, unit, payload);
	}
	for (size_t index = 0; index < group.size(); ++index)
	{
		auto check = bit_check(group[index], combos[(index + rotation) % combos.size()]);
		check.detail = rotation_detail(check.detail, rotation);
		check.invariant_label = independence_bits_label;
		value_case.checks.push_back(std::move(check));
	}
	return value_case;
}
} // namespace
case_list_t field_cases(const std::string & record_type)
{
	const auto field_units = merge_matrix_field_units::list_field_units(record_type);
	return cases_for_fields({ field_units, merge_matrix_record_builder::field_variant_payload, merge_matrix_levels::field });
}
case_list_t byte_splice_cases(const std::string & record_type)
{
	const auto field_units = splice_capable(merge_matrix_field_units::list_field_units(record_type));
	return cases_for_fields({ field_units, merge_matrix_record_builder::splice_variant_payload, merge_matrix_levels::byte_splice });
}
case_list_t bit_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & bit_unit : merge_matrix_field_units::list_bit_units(record_type))
	{
		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			for (const auto & combo : merge_matrix_case_support::bit_combos(version_count))
				cases.push_back(make_bit_case(bit_unit, combo));
		}
	}
	return cases;
}
case_list_t independent_field_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & whole_group : group_by_unit(merge_matrix_field_units::list_field_units(record_type)))
	{
		const auto group = one_field_per_merge_unit(whole_group);
		if (group.size() < 2)
			continue;

		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			const auto pattern_count = merge_matrix_patterns::enumerate_patterns(version_count, false).size();
			for (size_t rotation = 0; rotation < pattern_count; ++rotation)
				cases.push_back(make_independent_field_case(group, version_count, rotation));
		}
	}
	return cases;
}
case_list_t independent_bit_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & group : group_by_unit(merge_matrix_field_units::list_bit_units(record_type)))
	{
		if (group.size() < 2)
			continue;

		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			const auto combo_count = merge_matrix_case_support::bit_combos(version_count).size();
			for (size_t rotation = 0; rotation < combo_count; ++rotation)
				cases.push_back(make_independent_bit_case(group, version_count, rotation));
		}
	}
	return cases;
}
} // namespace merge_matrix_field_cases

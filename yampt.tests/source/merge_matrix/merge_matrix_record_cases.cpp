#include "merge_matrix/merge_matrix_record_cases.hpp"
#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_required_sub_records.hpp"
#include <algorithm>
#include <array>
#include <map>
namespace merge_matrix_record_cases {
using merge_matrix_case_support::bit_combo_t;
using merge_matrix_case_support::largest_version_count;
using merge_matrix_case_support::smallest_version_count;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
using merge_matrix_value_case::value_case_t;
using merge_matrix_value_case::value_check_t;
namespace {
const char * const independence_units_label = "I6";
const char * const independence_bits_label = "I8";
const char * const trailing_null_label = "I5";
const char * const empty_label = "I9";
constexpr size_t minimum_null_version_count = 3;
constexpr size_t unsigned_size_length = 4;
constexpr size_t record_header_length = 16;
struct layout_position_t
{
	size_t version;
	size_t version_count;
};
struct null_layout_t
{
	std::string_view name;
	size_t (*extra_nulls)(const layout_position_t & position);
};
size_t nulls_on_base(const layout_position_t & position)
{
	return position.version == 0 ? 1 : 0;
}
size_t nulls_on_winner(const layout_position_t & position)
{
	return position.version + 1 == position.version_count ? 1 : 0;
}
size_t nulls_on_intermediates(const layout_position_t & position)
{
	return position.version > 0 && position.version + 1 < position.version_count ? 1 : 0;
}
size_t nulls_increasing(const layout_position_t & position)
{
	return position.version;
}
constexpr std::array<null_layout_t, 4> null_layouts { { { "base_only", nulls_on_base },
	                                                     { "winner_only", nulls_on_winner },
	                                                     { "intermediates_only", nulls_on_intermediates },
	                                                     { "increasing", nulls_increasing } } };
value_case_t empty_case(const merge_unit_t & unit, std::string_view level)
{
	return { unit.record_type, std::string(level), {}, {} };
}
merge_matrix_value_case::value_extractor_t sub_record_extractor(const std::string & sub_type)
{
	return [sub_type](const std::string & content) { return merge_matrix_value_case::sub_record_value(content, sub_type); };
}
value_check_t unit_check(const merge_unit_t & unit, const pattern_t & pattern)
{
	return { unit,
		     "sub_record=" + unit.sub_type,
		     pattern,
		     sub_record_extractor(unit.sub_type),
		     "",
		     merge_matrix_field_units::is_winner_only_unit(unit) };
}
uint32_t flags_of_version(const std::vector<bool> & bits_on)
{
	uint32_t flags = 0;
	for (size_t bit = 0; bit < bits_on.size(); ++bit)
		flags |= bits_on[bit] ? (1u << bit) : 0u;

	return flags;
}
value_check_t header_bit_check(const merge_unit_t & unit, unsigned bit, const bit_combo_t & combo)
{
	return { unit,
		     "bit=" + std::to_string(bit) + " " + merge_matrix_case_support::describe_base_bit(combo),
		     combo.pattern,
		     merge_matrix_case_support::header_bit_extractor(bit),
		     "",
		     merge_matrix_case_support::is_winner_only_header_bit(bit) };
}
value_case_t make_header_bit_case(const merge_unit_t & unit, unsigned bit, const bit_combo_t & combo)
{
	auto value_case = empty_case(unit, merge_matrix_levels::header_bit);
	for (size_t version = 0; version < combo.pattern.size(); ++version)
	{
		const uint32_t flags = merge_matrix_case_support::bit_in_version(combo, version) ? (1u << bit) : 0u;
		value_case.contents.push_back(merge_matrix_record_builder::version_with_flags(unit, flags));
	}
	value_case.checks.push_back(header_bit_check(unit, bit, combo));
	return value_case;
}
const bit_combo_t & rotated_combo(const std::vector<bit_combo_t> & combos, size_t index)
{
	return combos[index % combos.size()];
}
value_case_t make_independent_header_case(const merge_unit_t & unit, size_t version_count, size_t rotation)
{
	const auto combos = merge_matrix_case_support::bit_combos(version_count);
	auto value_case = empty_case(unit, merge_matrix_levels::independent_header_bit);
	for (size_t version = 0; version < version_count; ++version)
	{
		std::vector<bool> bits_on;
		for (unsigned bit = 0; bit < merge_matrix_case_support::header_flag_bit_count; ++bit)
			bits_on.push_back(!merge_matrix_case_support::is_presence_header_bit(bit) &&
			                  merge_matrix_case_support::bit_in_version(rotated_combo(combos, bit + rotation), version));

		value_case.contents.push_back(merge_matrix_record_builder::version_with_flags(unit, flags_of_version(bits_on)));
	}
	for (unsigned bit = 0; bit < merge_matrix_case_support::header_flag_bit_count; ++bit)
	{
		if (merge_matrix_case_support::is_presence_header_bit(bit))
			continue;
		auto check = header_bit_check(unit, bit, rotated_combo(combos, bit + rotation));
		check.detail += " rotation=" + std::to_string(rotation);
		check.invariant_label = independence_bits_label;
		value_case.checks.push_back(std::move(check));
	}
	return value_case;
}
merge_matrix_record_builder::payload_overrides_t units_overrides(
    const std::vector<merge_unit_t> & units,
    const std::vector<pattern_t> & unit_patterns,
    size_t version)
{
	merge_matrix_record_builder::payload_overrides_t overrides;
	for (size_t index = 0; index < units.size(); ++index)
	{
		const auto symbol = unit_patterns[index][version];
		if (symbol == merge_matrix_patterns::absent_symbol)
			overrides[units[index].sub_type] = std::nullopt;
		else
			overrides[units[index].sub_type] = merge_matrix_record_builder::unit_payload(units[index], symbol);
	}
	return overrides;
}
value_case_t make_independent_unit_case(const std::vector<merge_unit_t> & units, size_t version_count, size_t rotation)
{
	const auto patterns = merge_matrix_patterns::enumerate_patterns(version_count, true);
	std::vector<pattern_t> unit_patterns;
	for (size_t index = 0; index < units.size(); ++index)
	{
		const auto allowed = merge_matrix_required_sub_records::allowed_patterns(units[index], patterns);
		unit_patterns.push_back(allowed[(index + rotation) % allowed.size()]);
	}

	auto value_case = empty_case(units.front(), merge_matrix_levels::independent_sub_record);
	for (size_t version = 0; version < version_count; ++version)
		value_case.contents.push_back(
		    merge_matrix_record_builder::build_with_payloads({ units.front(), units_overrides(units, unit_patterns, version) }));

	for (size_t index = 0; index < units.size(); ++index)
	{
		auto check = unit_check(units[index], unit_patterns[index]);
		check.detail += " rotation=" + std::to_string(rotation);
		check.invariant_label = independence_units_label;
		value_case.checks.push_back(std::move(check));
	}
	return value_case;
}
value_case_t make_unit_pattern_case(const merge_unit_t & unit, const pattern_t & pattern, std::string_view level)
{
	auto value_case = empty_case(unit, level);
	for (const auto symbol : pattern)
		value_case.contents.push_back(merge_matrix_record_builder::build_version(unit, symbol));

	value_case.checks.push_back(unit_check(unit, pattern));
	return value_case;
}
value_case_t make_null_case(const merge_unit_t & unit, const pattern_t & pattern, const null_layout_t & layout)
{
	auto value_case = empty_case(unit, merge_matrix_levels::trailing_null);
	for (size_t version = 0; version < pattern.size(); ++version)
	{
		const auto extra = layout.extra_nulls({ version, pattern.size() });
		const auto payload = merge_matrix_record_builder::unit_payload(unit, pattern[version]) + std::string(extra, '\0');
		value_case.contents.push_back(merge_matrix_record_builder::build_with_payloads({ unit, { { unit.sub_type, payload } } }));
	}
	auto check = unit_check(unit, pattern);
	check.detail = "layout=" + std::string(layout.name);
	check.invariant_label = trailing_null_label;
	check.mode = merge_matrix_value_case::compare_mode_t::trailing_nulls_ignored;
	value_case.checks.push_back(std::move(check));
	return value_case;
}
struct empty_layout_t
{
	std::string_view name;
	bool uncounted_null_byte;
};

constexpr std::array<empty_layout_t, 2> empty_layouts { { { "size_0_only", false }, { "size_0_and_null_byte", true } } };

void insert_uncounted_null_byte(std::string & content, const std::string & sub_type)
{
	const auto header = sub_type + std::string(unsigned_size_length, '\0');
	const auto position = content.find(header, record_header_length);
	if (position != std::string::npos)
		content.insert(position + header.size(), 1, '\0');
}

std::string empty_sub_record_version(const merge_unit_t & unit, int symbol, const empty_layout_t & layout)
{
	if (symbol != merge_matrix_patterns::empty_symbol)
		return merge_matrix_record_builder::build_version(unit, symbol);
	auto content = merge_matrix_record_builder::build_with_payloads({ unit, { { unit.sub_type, std::string() } } });
	if (layout.uncounted_null_byte)
		insert_uncounted_null_byte(content, unit.sub_type);
	return content;
}

value_case_t make_empty_sub_record_case(const merge_unit_t & unit, const pattern_t & pattern, const empty_layout_t & layout)
{
	auto value_case = empty_case(unit, merge_matrix_levels::empty_sub_record);
	for (const auto symbol : pattern)
		value_case.contents.push_back(empty_sub_record_version(unit, symbol, layout));
	auto check = unit_check(unit, pattern);
	check.detail = "layout=" + std::string(layout.name);
	check.invariant_label = empty_label;
	value_case.checks.push_back(std::move(check));
	return value_case;
}

std::map<std::string, std::vector<merge_unit_t>> variable_size_groups(const std::string & record_type)
{
	std::map<std::string, std::vector<merge_unit_t>> groups;
	for (const auto & unit : merge_matrix_field_units::list_variable_size_units(record_type))
		groups[unit.sub_type].push_back(unit);

	return groups;
}
std::vector<size_t> size_choices(size_t symbol_count, size_t assignment, size_t size_count)
{
	std::vector<size_t> choices;
	for (size_t symbol = 0; symbol < symbol_count; ++symbol)
	{
		choices.push_back(assignment % size_count);
		assignment /= size_count;
	}
	return choices;
}
value_case_t make_size_change_case(const std::vector<merge_unit_t> & group, const pattern_t & pattern, const std::vector<size_t> & choices)
{
	auto value_case = empty_case(group.back(), merge_matrix_levels::size_change);
	std::string sizes_text;
	for (const auto symbol : pattern)
	{
		const auto & unit = group[choices[static_cast<size_t>(symbol)]];
		const auto payload = merge_matrix_record_builder::unit_payload(unit, symbol);
		value_case.contents.push_back(
		    merge_matrix_record_builder::build_with_payloads({ unit, { { unit.sub_type, payload } } }));
		sizes_text += (sizes_text.empty() ? "" : ",") + std::to_string(unit.payload_size);
	}
	auto check = unit_check(group.back(), pattern);
	check.detail = "sizes=" + sizes_text;
	value_case.checks.push_back(std::move(check));
	return value_case;
}
bool uses_one_size_only(const std::vector<size_t> & choices)
{
	return std::all_of(choices.begin(), choices.end(), [&choices](size_t choice) { return choice == choices.front(); });
}
void append_size_change_cases(const std::vector<merge_unit_t> & group, case_list_t & cases)
{
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		for (const auto & pattern : merge_matrix_patterns::enumerate_patterns(version_count, false))
		{
			const auto symbol_count = static_cast<size_t>(*std::max_element(pattern.begin(), pattern.end())) + 1;
			size_t assignments = 1;
			for (size_t symbol = 0; symbol < symbol_count; ++symbol)
				assignments *= group.size();

			for (size_t assignment = 0; assignment < assignments; ++assignment)
			{
				const auto choices = size_choices(symbol_count, assignment, group.size());
				if (!uses_one_size_only(choices))
					cases.push_back(make_size_change_case(group, pattern, choices));
			}
		}
	}
}
} // namespace
case_list_t header_bit_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_unit_list::list_units(record_type).front();
	for (unsigned bit = 0; bit < merge_matrix_case_support::header_flag_bit_count; ++bit)
	{
		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			for (const auto & combo : merge_matrix_case_support::bit_combos(version_count))
				cases.push_back(make_header_bit_case(unit, bit, combo));
		}
	}
	return cases;
}
case_list_t independent_header_bit_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_unit_list::list_units(record_type).front();
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto combo_count = merge_matrix_case_support::bit_combos(version_count).size();
		for (size_t rotation = 0; rotation < combo_count; ++rotation)
			cases.push_back(make_independent_header_case(unit, version_count, rotation));
	}
	return cases;
}
case_list_t independent_sub_record_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto units = merge_matrix_field_units::list_independence_units(record_type);
	if (units.size() < 2)
		return cases;

	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto pattern_count = merge_matrix_patterns::enumerate_patterns(version_count, true).size();
		for (size_t rotation = 0; rotation < pattern_count; ++rotation)
			cases.push_back(make_independent_unit_case(units, version_count, rotation));
	}
	return cases;
}
case_list_t empty_value_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (!merge_matrix_field_units::supports_empty_value(unit))
			continue;

		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			const auto patterns = merge_matrix_patterns::enumerate_empty_patterns(version_count);
			for (const auto & pattern : merge_matrix_required_sub_records::allowed_patterns(unit, patterns))
			{
				cases.push_back(make_unit_pattern_case(unit, pattern, merge_matrix_levels::empty_value));
				cases.back().checks.front().invariant_label = empty_label;
			}
		}
	}
	return cases;
}
case_list_t empty_sub_record_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (!merge_matrix_field_units::supports_empty_value(unit))
			continue;

		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			const auto patterns = merge_matrix_patterns::enumerate_empty_patterns(version_count);
			for (const auto & pattern : merge_matrix_required_sub_records::allowed_patterns(unit, patterns))
			{
				for (const auto & layout : empty_layouts)
					cases.push_back(make_empty_sub_record_case(unit, pattern, layout));
			}
		}
	}
	return cases;
}

case_list_t trailing_null_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (unit.kind != merge_matrix_unit_list::payload_kind_t::text)
			continue;

		for (size_t version_count = minimum_null_version_count; version_count <= largest_version_count; ++version_count)
		{
			for (const auto & pattern : merge_matrix_patterns::enumerate_patterns(version_count, false))
			{
				for (const auto & layout : null_layouts)
					cases.push_back(make_null_case(unit, pattern, layout));
			}
		}
	}
	return cases;
}
case_list_t size_change_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & [sub_type, group] : variable_size_groups(record_type))
	{
		if (group.size() >= 2)
			append_size_change_cases(group, cases);
	}
	return cases;
}
} // namespace merge_matrix_record_cases

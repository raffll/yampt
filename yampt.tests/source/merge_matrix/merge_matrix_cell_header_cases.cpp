#include "merge_matrix/merge_matrix_cell_header_cases.hpp"
#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_required_sub_records.hpp"
namespace merge_matrix_cell_header_cases {
using merge_matrix_cell_builder::cell_version_t;
using merge_matrix_cell_runner::cell_case_t;
using merge_matrix_cell_runner::cell_check_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
const char * const independence_label = "I6";
const char * const empty_label = "I9";
const std::string ignored_sub_type = "NAM0";
const std::string intv_sub_type = "INTV";
const std::string whgt_sub_type = "WHGT";
constexpr int no_water = 0;
constexpr int intv_water = 1;
constexpr int whgt_water = 2;
constexpr int second_whgt_water = 3;
constexpr int water_state_count = 4;
std::optional<std::string> payload_for(const merge_unit_t & unit, int symbol)
{
	if (symbol == merge_matrix_patterns::absent_symbol)
		return std::nullopt;

	return merge_matrix_record_builder::unit_payload(unit, symbol);
}
void add_version(cell_case_t & cell_case, const cell_version_t & version)
{
	const auto built = merge_matrix_cell_builder::build_version(version);
	cell_case.contents.push_back(built.content);
	cell_case.identities.push_back(built.identities);
}
cell_check_t unit_check(const merge_unit_t & unit)
{
	cell_check_t check;
	check.unit = unit;
	check.detail = "sub_record=" + unit.sub_type;
	check.extract = merge_matrix_cell_effective::header_extractor(unit.sub_type);
	if (unit.sub_type == intv_sub_type || unit.sub_type == whgt_sub_type)
	{
		check.extract = merge_matrix_cell_effective::water_extractor();
		check.expectation = merge_matrix_cell_runner::expectation_t::water_group;
	}
	if (unit.sub_type == ignored_sub_type)
		check.expectation = merge_matrix_cell_runner::expectation_t::winner_value;

	return check;
}
cell_case_t pattern_case(const merge_unit_t & unit, const pattern_t & pattern)
{
	cell_case_t cell_case;
	cell_case.level = std::string(merge_matrix_levels::cell_header_sub_record);
	for (const auto symbol : pattern)
		add_version(cell_case, { { { unit.sub_type, payload_for(unit, symbol) } }, {} });

	cell_case.checks.push_back(unit_check(unit));
	return cell_case;
}
std::vector<int> water_states(size_t version_count, size_t sequence)
{
	std::vector<int> states;
	for (size_t version = 0; version < version_count; ++version)
	{
		states.push_back(static_cast<int>(sequence % water_state_count));
		sequence /= water_state_count;
	}
	return states;
}
cell_version_t water_version(int state)
{
	const auto intv_unit = merge_matrix_cell_builder::header_unit(intv_sub_type);
	const auto whgt_unit = merge_matrix_cell_builder::header_unit(whgt_sub_type);
	cell_version_t version;
	version.header[intv_sub_type] = state == intv_water ? payload_for(intv_unit, 0) : std::nullopt;
	const bool has_whgt = state == whgt_water || state == second_whgt_water;
	version.header[whgt_sub_type] = has_whgt ? payload_for(whgt_unit, state - whgt_water) : std::nullopt;
	return version;
}
cell_check_t water_group_check()
{
	cell_check_t check;
	check.unit = merge_matrix_unit_list::merge_unit_t { "CELL", "INTV+WHGT", merge_matrix_unit_list::payload_kind_t::bytes, 4 };
	check.detail = "water group";
	check.extract = merge_matrix_cell_effective::water_extractor();
	check.expectation = merge_matrix_cell_runner::expectation_t::water_group;
	return check;
}
bool is_water_member(const merge_unit_t & unit)
{
	return unit.sub_type == intv_sub_type || unit.sub_type == whgt_sub_type;
}
std::string describe_water_states(const std::vector<int> & states)
{
	constexpr std::string_view state_names[] = { "none", "intv", "whgt", "whgt2" };
	std::string text;
	for (const auto state : states)
		text += (text.empty() ? "" : ",") + std::string(state_names[static_cast<size_t>(state)]);

	return text;
}
cell_case_t water_case(const std::vector<int> & states)
{
	cell_case_t cell_case;
	cell_case.level = std::string(merge_matrix_levels::cell_header_water);
	for (const auto state : states)
		add_version(cell_case, water_version(state));

	auto check = water_group_check();
	check.detail += " states=" + describe_water_states(states);
	cell_case.checks.push_back(check);
	return cell_case;
}
std::vector<merge_unit_t> independent_units()
{
	std::vector<merge_unit_t> units;
	for (const auto & unit : merge_matrix_cell_builder::header_units())
	{
		if (unit.sub_type != ignored_sub_type)
			units.push_back(unit);
	}
	return units;
}
cell_case_t independent_case(size_t version_count, size_t rotation)
{
	const auto units = independent_units();
	const auto patterns = merge_matrix_patterns::enumerate_patterns(version_count, true);
	std::vector<pattern_t> unit_patterns;
	for (size_t index = 0; index < units.size(); ++index)
	{
		const auto allowed = merge_matrix_required_sub_records::allowed_patterns(units[index], patterns);
		unit_patterns.push_back(allowed[(index + rotation) % allowed.size()]);
	}
	cell_case_t cell_case;
	cell_case.level = std::string(merge_matrix_levels::cell_header_independent);
	for (size_t version = 0; version < version_count; ++version)
	{
		cell_version_t cell_version;
		for (size_t index = 0; index < units.size(); ++index)
			cell_version.header[units[index].sub_type] = payload_for(units[index], unit_patterns[index][version]);

		add_version(cell_case, cell_version);
	}
	for (const auto & unit : units)
	{
		if (unit.sub_type == whgt_sub_type)
			continue;

		auto check = is_water_member(unit) ? water_group_check() : unit_check(unit);
		check.detail += " rotation=" + std::to_string(rotation);
		check.invariant_label = independence_label;
		cell_case.checks.push_back(check);
	}
	return cell_case;
}
cell_case_t empty_case(const merge_unit_t & unit, const pattern_t & pattern)
{
	auto cell_case = pattern_case(unit, pattern);
	cell_case.level = std::string(merge_matrix_levels::cell_header_empty);
	cell_case.checks.front().invariant_label = empty_label;
	return cell_case;
}
} // namespace
case_list_t sub_record_cases()
{
	case_list_t cases;
	for (const auto & unit : merge_matrix_cell_builder::header_units())
	{
		for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
		{
			const auto patterns = merge_matrix_patterns::enumerate_patterns(version_count, true);
			for (const auto & pattern : merge_matrix_required_sub_records::allowed_patterns(unit, patterns))
				cases.push_back(pattern_case(unit, pattern));
		}
	}
	return cases;
}
case_list_t water_cases()
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		size_t sequence_count = 1;
		for (size_t version = 0; version < version_count; ++version)
			sequence_count *= water_state_count;

		for (size_t sequence = 0; sequence < sequence_count; ++sequence)
			cases.push_back(water_case(water_states(version_count, sequence)));
	}
	return cases;
}
case_list_t independent_cases()
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto pattern_count = merge_matrix_patterns::enumerate_patterns(version_count, true).size();
		for (size_t rotation = 0; rotation < pattern_count; ++rotation)
			cases.push_back(independent_case(version_count, rotation));
	}
	return cases;
}
case_list_t empty_cases()
{
	case_list_t cases;
	const auto unit = merge_matrix_cell_builder::header_unit("RGNN");
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		for (const auto & pattern : merge_matrix_patterns::enumerate_empty_patterns(version_count))
			cases.push_back(empty_case(unit, pattern));
	}
	return cases;
}
} // namespace merge_matrix_cell_header_cases

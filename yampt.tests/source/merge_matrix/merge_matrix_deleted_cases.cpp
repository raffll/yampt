#include "merge_matrix/merge_matrix_deleted_cases.hpp"
#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <array>
#include <optional>
#include <stdexcept>
namespace merge_matrix_deleted_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr size_t dele_payload_size = 4;
constexpr int deleted_field_symbol = 3;
const std::string dele_sub_type = "DELE";
const std::string record_name = "matrix_record";
const std::string leveled_field_sub_type = "NNAM";
const std::string leveled_flags_sub_type = "DATA";
const std::string leveled_count_sub_type = "INDX";
constexpr size_t leveled_field_size = 1;
constexpr size_t leveled_flags_size = 4;
constexpr size_t leveled_count_size = 4;
enum class record_state_t
{
	base,
	first_change,
	second_change,
	deleted_bare,
	deleted_with_field
};
constexpr std::array<record_state_t, 5> all_states { record_state_t::base,
	                                                  record_state_t::first_change,
	                                                  record_state_t::second_change,
	                                                  record_state_t::deleted_bare,
	                                                  record_state_t::deleted_with_field };
using state_list_t = std::vector<record_state_t>;
bool is_deleted(record_state_t state)
{
	return state == record_state_t::deleted_bare || state == record_state_t::deleted_with_field;
}
std::string state_label(record_state_t state)
{
	switch (state)
	{
	case record_state_t::base:
		return "base";
	case record_state_t::first_change:
		return "change_1";
	case record_state_t::second_change:
		return "change_2";
	case record_state_t::deleted_bare:
		return "deleted";
	case record_state_t::deleted_with_field:
		return "deleted_with_field";
	}
	return {};
}
bool is_leveled(const std::string & record_type)
{
	return decode_mode_for(record_type) == decode_mode_t::leveled;
}
merge_unit_t field_unit(const std::string & record_type)
{
	if (is_leveled(record_type))
		return merge_matrix_list_support::list_unit(record_type, leveled_field_sub_type, leveled_field_size);

	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (!merge_matrix_field_units::is_winner_only_unit(unit))
			return unit;
	}
	throw std::invalid_argument("no field unit for " + record_type);
}
std::string field_payload(const merge_unit_t & unit, int symbol)
{
	if (is_leveled(unit.record_type))
		return merge_matrix_list_support::little_endian(static_cast<uint32_t>(symbol), leveled_field_size);

	return merge_matrix_record_builder::unit_payload(unit, symbol);
}
std::string id_only_content(const merge_unit_t & unit)
{
	const std::string id_sub_type = record_id_sub_type_for(unit.record_type);
	if (is_leveled(unit.record_type))
		return merge_matrix_list_support::make_record(
		    unit.record_type,
		    merge_matrix_list_support::make_sub(id_sub_type, merge_matrix_list_support::make_text(record_name)));

	merge_matrix_record_builder::payload_overrides_t overrides;
	for (const auto & sub_record : record_composition(unit.record_type))
	{
		if (sub_record.sub_type != id_sub_type)
			overrides[sub_record.sub_type] = std::nullopt;
	}
	return merge_matrix_record_builder::build_with_payloads({ unit, overrides });
}
std::string normal_content(const merge_unit_t & unit, int symbol)
{
	if (!is_leveled(unit.record_type))
		return merge_matrix_record_builder::build_version(unit, symbol);

	using merge_matrix_list_support::make_sub;
	auto body = make_sub(record_id_sub_type_for(unit.record_type), merge_matrix_list_support::make_text(record_name));
	body += make_sub(leveled_flags_sub_type, std::string(leveled_flags_size, '\0'));
	body += make_sub(unit.sub_type, field_payload(unit, symbol));
	body += make_sub(leveled_count_sub_type, merge_matrix_list_support::little_endian(0, leveled_count_size));
	return merge_matrix_list_support::make_record(unit.record_type, body);
}
std::string deleted_content(const merge_unit_t & unit, bool with_field)
{
	sub_record_sequence_t added { { dele_sub_type, std::string(dele_payload_size, '\0') } };
	if (with_field)
		added.push_back({ unit.sub_type, field_payload(unit, deleted_field_symbol) });

	return merge_matrix_list_support::append_sub_records(id_only_content(unit), added);
}
std::string build_state(const merge_unit_t & unit, record_state_t state)
{
	switch (state)
	{
	case record_state_t::base:
		return normal_content(unit, 0);
	case record_state_t::first_change:
		return normal_content(unit, 1);
	case record_state_t::second_change:
		return normal_content(unit, 2);
	case record_state_t::deleted_bare:
		return deleted_content(unit, false);
	case record_state_t::deleted_with_field:
		return deleted_content(unit, true);
	}
	return {};
}
pattern_t pattern_of(const state_list_t & states)
{
	pattern_t pattern;
	state_list_t distinct;
	for (const auto state : states)
	{
		const auto found = std::find(distinct.begin(), distinct.end(), state);
		pattern.push_back(static_cast<int>(found - distinct.begin()));
		if (found == distinct.end())
			distinct.push_back(state);
	}
	return pattern;
}
bool has_earlier_change(const state_list_t & states, size_t winning_index)
{
	for (size_t version = 1; version < winning_index; ++version)
	{
		if (states[version] != record_state_t::base && !is_deleted(states[version]))
			return true;
	}
	return false;
}
bool has_other_deleted_layout(const state_list_t & states, size_t winning_index)
{
	for (size_t version = 0; version < winning_index; ++version)
	{
		if (is_deleted(states[version]) && states[version] != states[winning_index])
			return true;
	}
	return false;
}
std::string rule_name(const state_list_t & states)
{
	const auto winning_index = merge_matrix_value_case::expected_version_index(pattern_of(states));
	if (winning_index == 0)
		return "no_change";
	if (!is_deleted(states[winning_index]))
		return std::any_of(states.begin(), states.end(), is_deleted) ? "later_change_wins" : "no_deletion";
	if (has_other_deleted_layout(states, winning_index))
		return "deleted_fields_kept_apart";
	if (winning_index + 1 == states.size())
		return "winner_deletes";

	return has_earlier_change(states, winning_index) ? "change_then_delete" : "intermediate_deletion_stands";
}
std::string describe_states(const state_list_t & states)
{
	std::string text = "rule=" + rule_name(states) + " states=";
	for (size_t version = 0; version < states.size(); ++version)
		text += (version == 0 ? "" : ",") + state_label(states[version]);

	return text;
}
std::optional<std::string> whole_record(const std::string & content)
{
	return content;
}
merge_matrix_value_case::value_case_t deleted_case(const std::string & record_type, const state_list_t & states)
{
	const auto unit = field_unit(record_type);
	merge_matrix_list_support::case_request_t request { record_type, merge_matrix_levels::deleted_record, states.size(), nullptr, {} };
	request.build_version = [&unit, &states](size_t version) { return build_state(unit, states[version]); };
	if (is_leveled(record_type))
		request.seam = merge_matrix_value_case::merge_seam_t::leveled_list_merge;
	request.checks.push_back(merge_matrix_list_support::make_check({ unit, describe_states(states), pattern_of(states), whole_record, "" }));
	return merge_matrix_list_support::make_case(request);
}
state_list_t decode_sequence(size_t version_count, size_t sequence)
{
	state_list_t states { record_state_t::base };
	for (size_t version = 1; version < version_count; ++version)
	{
		states.push_back(all_states[sequence % all_states.size()]);
		sequence /= all_states.size();
	}
	return states;
}
} // namespace
case_list_t deleted_record_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		size_t sequence_count = 1;
		for (size_t version = 1; version < version_count; ++version)
			sequence_count *= all_states.size();
		for (size_t sequence = 0; sequence < sequence_count; ++sequence)
			cases.push_back(deleted_case(record_type, decode_sequence(version_count, sequence)));
	}
	return cases;
}
} // namespace merge_matrix_deleted_cases

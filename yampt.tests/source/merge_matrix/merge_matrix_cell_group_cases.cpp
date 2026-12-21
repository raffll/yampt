#include "merge_matrix/merge_matrix_cell_group_cases.hpp"
#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_required_sub_records.hpp"
#include <algorithm>
namespace merge_matrix_cell_group_cases {
using merge_matrix_cell_builder::cell_version_t;
using merge_matrix_cell_builder::group_spec_t;
using merge_matrix_cell_runner::cell_case_t;
using merge_matrix_cell_runner::cell_check_t;
using merge_matrix_cell_runner::expectation_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr size_t full_pair_version_limit = 3;
constexpr uint32_t first_object_index = 1;
constexpr uint32_t second_object_index = 2;
constexpr uint32_t third_object_index = 3;
constexpr size_t word_size = 4;
constexpr size_t pair_stride = 7;
constexpr size_t pair_offset = 3;
const char * const independence_label = "I6";
const char * const whole_reference_label = "I2";
const std::string cell_record_type = "CELL";
struct reference_state_t
{
	bool present = false;
	std::optional<int> owner;
	bool deleted = false;
	std::optional<int> marker;
};
using alphabet_t = std::vector<reference_state_t>;
struct alphabets_t
{
	alphabet_t base;
	alphabet_t later;
};
struct sequence_request_t
{
	size_t version_count;
	size_t sequence;
};
struct level_request_t
{
	std::string_view level;
	alphabets_t alphabets;
	std::vector<cell_check_t> checks;
};
const reference_state_t absent_state { false, std::nullopt, false, std::nullopt };
const reference_state_t plain_state { true, std::nullopt, false, std::nullopt };
reference_state_t owned_state(int owner)
{
	return { true, owner, false, std::nullopt };
}
reference_state_t deleted_state(bool deleted)
{
	return { true, 0, deleted, std::nullopt };
}
reference_state_t moved_state(int marker, int owner)
{
	return { true, owner, false, marker > 0 ? std::optional<int>(marker) : std::nullopt };
}
alphabets_t owner_alphabets()
{
	return { { plain_state, owned_state(0) }, { absent_state, plain_state, owned_state(0), owned_state(1) } };
}
alphabets_t added_alphabets()
{
	return { { absent_state }, owner_alphabets().later };
}
alphabets_t deleted_alphabets()
{
	return { { deleted_state(false), deleted_state(true) }, { absent_state, deleted_state(false), deleted_state(true) } };
}
alphabets_t marker_alphabets()
{
	return { { moved_state(0, 0), moved_state(1, 0) },
		     { absent_state, moved_state(0, 0), moved_state(0, 1), moved_state(1, 0), moved_state(1, 1), moved_state(2, 0), moved_state(2, 1) } };
}
size_t sequence_count(const alphabets_t & alphabets, size_t version_count)
{
	size_t count = alphabets.base.size();
	for (size_t version = 1; version < version_count; ++version)
		count *= alphabets.later.size();

	return count;
}
std::string describe_states(const std::vector<reference_state_t> & states)
{
std::string text;
for (const auto & state : states)
{
std::string token = !state.present ? "-" : (!state.owner ? "p" : (*state.owner == 0 ? "x" : "y"));
token += state.deleted ? "!" : "";
token += state.marker ? "m" + std::to_string(*state.marker) : "";
text += (text.empty() ? "" : ",") + token;
}
return text;
}
std::vector<reference_state_t> decode_states(const alphabets_t & alphabets, const sequence_request_t & request)
{
	auto remaining = request.sequence;
	std::vector<reference_state_t> states { alphabets.base[remaining % alphabets.base.size()] };
	remaining /= alphabets.base.size();
	for (size_t version = 1; version < request.version_count; ++version)
	{
		states.push_back(alphabets.later[remaining % alphabets.later.size()]);
		remaining /= alphabets.later.size();
	}
	return states;
}
std::optional<group_spec_t> make_group(uint32_t object_index, const reference_state_t & state, size_t version)
{
	if (!state.present)
		return std::nullopt;

	group_spec_t group;
	group.identity = object_index;
	group.raw_reference =
	    version == 0 ? object_index : merge_matrix_cell_builder::override_reference(object_index, static_cast<uint32_t>(version));
	group.owner_symbol = state.owner;
	group.scale_symbol = static_cast<int>(version);
	group.deleted = state.deleted;
	group.marker_symbol = state.marker;
	return group;
}
void add_version(cell_case_t & cell_case, const cell_version_t & version)
{
	const auto built = merge_matrix_cell_builder::build_version(version);
	cell_case.contents.push_back(built.content);
	cell_case.identities.push_back(built.identities);
}
cell_check_t make_check(const std::string & sub_type, size_t payload_size, const std::string & detail)
{
	cell_check_t check;
	check.unit = merge_matrix_list_support::list_unit(cell_record_type, sub_type, payload_size);
	check.detail = detail;
	return check;
}
void apply_absence_rule(cell_check_t & check, const reference_state_t & winner_state)
{
	if (!winner_state.present && check.unit.sub_type == "ANAM")
		check.expectation = expectation_t::winner_value;
}
cell_check_t owner_check(uint32_t object_index, expectation_t expectation)
{
	auto check = make_check("ANAM", 0, "reference=" + std::to_string(object_index));
	check.extract = merge_matrix_cell_effective::owner_extractor(object_index);
	check.expectation = expectation;
	return check;
}
cell_check_t whole_reference_check(uint32_t object_index)
{
	auto check = make_check("FRMR", word_size, "reference=" + std::to_string(object_index) + " whole reference");
	check.extract = merge_matrix_cell_effective::reference_rest_extractor(object_index);
	check.expectation = expectation_t::winner_value;
	check.invariant_label = whole_reference_label;
	return check;
}
cell_check_t deleted_check(uint32_t object_index)
{
	auto check = make_check("DELE", word_size, "reference=" + std::to_string(object_index));
	check.extract = merge_matrix_cell_effective::deleted_extractor(object_index);
	check.expectation = expectation_t::winner_value;
	return check;
}
cell_check_t marker_check(uint32_t object_index)
{
	auto check = make_check("MVRF", word_size, "reference=" + std::to_string(object_index) + " moved marker");
	check.extract = merge_matrix_cell_effective::marker_extractor(object_index);
	check.expectation = expectation_t::winner_value;
	check.invariant_label = whole_reference_label;
	return check;
}
cell_check_t orphan_check()
{
	auto check = make_check("MVRF", word_size, "orphan markers");
	check.extract = merge_matrix_cell_effective::orphan_marker_extractor();
	return check;
}
cell_case_t single_reference_case(const level_request_t & level_request, const sequence_request_t & request)
{
	cell_case_t cell_case;
	cell_case.level = std::string(level_request.level);
	const auto states = decode_states(level_request.alphabets, request);
	for (size_t version = 0; version < states.size(); ++version)
	{
		cell_version_t cell_version;
		const auto group = make_group(first_object_index, states[version], version);
		if (group)
			cell_version.groups.push_back(*group);

		add_version(cell_case, cell_version);
	}
	cell_case.checks = level_request.checks;
	for (auto & check : cell_case.checks)
	{
		check.detail += " states=" + describe_states(states);
		apply_absence_rule(check, states.back());
	}

	return cell_case;
}
case_list_t single_reference_cases(const level_request_t & level_request)
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto count = sequence_count(level_request.alphabets, version_count);
		for (size_t sequence = 0; sequence < count; ++sequence)
			cases.push_back(single_reference_case(level_request, { version_count, sequence }));
	}
	return cases;
}
struct pair_request_t
{
	size_t version_count;
	size_t first_sequence;
	size_t second_sequence;
};
cell_case_t independent_reference_case(const pair_request_t & request)
{
	const auto alphabets = owner_alphabets();
	const auto first_states = decode_states(alphabets, { request.version_count, request.first_sequence });
	const auto second_states = decode_states(alphabets, { request.version_count, request.second_sequence });
	cell_case_t cell_case;
	cell_case.level = std::string(merge_matrix_levels::cell_group_independent_refs);
	for (size_t version = 0; version < request.version_count; ++version)
	{
		std::vector<group_spec_t> groups;
		for (const auto & group : { make_group(first_object_index, first_states[version], version),
		                             make_group(second_object_index, second_states[version], version),
		                             make_group(third_object_index, owned_state(0), version) })
		{
			if (group)
				groups.push_back(*group);
		}
		if (version % 2 == 1)
			std::reverse(groups.begin(), groups.end());

		add_version(cell_case, { {}, groups });
	}
	for (const auto object_index : { first_object_index, second_object_index, third_object_index })
	{
		auto check = owner_check(object_index, expectation_t::truth_table);
		check.detail += " first=" + describe_states(first_states) + " second=" + describe_states(second_states);
		const auto & winner_states = object_index == first_object_index ? first_states : (object_index == second_object_index ? second_states : std::vector<reference_state_t> { owned_state(0) });
		apply_absence_rule(check, winner_states.back());
		check.invariant_label = independence_label;
		cell_case.checks.push_back(check);
	}
	return cell_case;
}
std::optional<std::string> header_payload(int symbol)
{
	if (symbol == merge_matrix_patterns::absent_symbol)
		return std::nullopt;

	return merge_matrix_record_builder::unit_payload(merge_matrix_cell_builder::header_unit("DATA"), symbol);
}
cell_case_t group_and_header_case(const merge_matrix_patterns::pattern_t & pattern, size_t owner_sequence)
{
	const auto states = decode_states(owner_alphabets(), { pattern.size(), owner_sequence });
	cell_case_t cell_case;
	cell_case.level = std::string(merge_matrix_levels::cell_group_and_header);
	for (size_t version = 0; version < pattern.size(); ++version)
	{
		cell_version_t cell_version;
		cell_version.header["DATA"] = header_payload(pattern[version]);
		const auto group = make_group(first_object_index, states[version], version);
		if (group)
			cell_version.groups.push_back(*group);

		add_version(cell_case, cell_version);
	}
	auto owner = owner_check(first_object_index, expectation_t::truth_table);
	owner.detail += " states=" + describe_states(states);
	apply_absence_rule(owner, states.back());
	owner.invariant_label = independence_label;
	auto data = make_check("DATA", 12, "sub_record=DATA");
	data.extract = merge_matrix_cell_effective::header_extractor("DATA");
	data.invariant_label = independence_label;
	cell_case.checks = { owner, data };
	return cell_case;
}
} // namespace
case_list_t owner_cases()
{
	return single_reference_cases({ merge_matrix_levels::cell_group_owner,
	                                owner_alphabets(),
	                                { owner_check(first_object_index, expectation_t::truth_table), whole_reference_check(first_object_index) } });
}
case_list_t added_cases()
{
	return single_reference_cases({ merge_matrix_levels::cell_group_added,
	                                added_alphabets(),
	                                { owner_check(first_object_index, expectation_t::winner_value), whole_reference_check(first_object_index) } });
}
case_list_t deleted_cases()
{
	return single_reference_cases({ merge_matrix_levels::cell_group_deleted, deleted_alphabets(), { deleted_check(first_object_index) } });
}
case_list_t marker_cases()
{
	return single_reference_cases({ merge_matrix_levels::cell_group_marker,
	                                marker_alphabets(),
	                                { owner_check(first_object_index, expectation_t::truth_table),
	                                  marker_check(first_object_index),
	                                  orphan_check() } });
}
case_list_t independent_reference_cases()
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto count = sequence_count(owner_alphabets(), version_count);
		for (size_t first = 0; first < count; ++first)
		{
			if (version_count <= full_pair_version_limit)
			{
				for (size_t second = 0; second < count; ++second)
					cases.push_back(independent_reference_case({ version_count, first, second }));

				continue;
			}
			cases.push_back(independent_reference_case({ version_count, first, (first * pair_stride + pair_offset) % count }));
		}
	}
	return cases;
}
case_list_t group_and_header_cases()
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto count = sequence_count(owner_alphabets(), version_count);
		const auto patterns = merge_matrix_patterns::enumerate_patterns(version_count, true);
		const auto data_unit = merge_matrix_cell_builder::header_unit("DATA");
		for (const auto & pattern : merge_matrix_required_sub_records::allowed_patterns(data_unit, patterns))
		{
			for (size_t sequence = 0; sequence < count; ++sequence)
				cases.push_back(group_and_header_case(pattern, sequence));
		}
	}
	return cases;
}
} // namespace merge_matrix_cell_group_cases

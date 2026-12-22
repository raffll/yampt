#include "merge_matrix/merge_matrix_dialogue_cases.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <algorithm>
#include <optional>
namespace merge_matrix_dialogue_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_patterns::pattern_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr size_t word_size = 4;
const std::string condition_sub_type = "SCVR";
const std::string integer_sub_type = "INTV";
const std::string float_sub_type = "FLTV";
const std::string response_sub_type = "NAME";
struct condition_t
{
	std::string text;
	std::string value_sub_type;
	uint32_t value;
};
using condition_list_t = std::vector<condition_t>;
const condition_t first_integer { "condition_first", "INTV", 1 };
const condition_t second_integer { "condition_first", "INTV", 2 };
const condition_t second_float { "condition_second", "FLTV", 3 };
const std::vector<condition_list_t> & condition_states()
{
	static const std::vector<condition_list_t> states = {
		{}, { first_integer }, { second_integer }, { first_integer, second_float }, { second_float },
	};
	return states;
}
std::string insert_after_response(const std::string & content, const sub_record_sequence_t & conditions)
{
	sub_record_sequence_t output;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
	{
		output.push_back(entry);
		if (entry.type == response_sub_type)
			output.insert(output.end(), conditions.begin(), conditions.end());
	}
	return sub_record_merge_t::reconstruct_record(content, output);
}
std::string build_info(const std::string & record_type, const condition_list_t & conditions)
{
	const auto unit = merge_matrix_list_support::list_unit(record_type, condition_sub_type, 0);
	const merge_matrix_record_builder::build_request_t request {
		unit, { { condition_sub_type, std::nullopt }, { integer_sub_type, std::nullopt }, { float_sub_type, std::nullopt } }
	};
	sub_record_sequence_t entries;
	for (const auto & condition : conditions)
	{
		entries.push_back({ condition_sub_type, merge_matrix_list_support::make_text(condition.text) });
		entries.push_back({ condition.value_sub_type, merge_matrix_list_support::little_endian(condition.value, word_size) });
	}
	return insert_after_response(merge_matrix_record_builder::build_with_payloads(request), entries);
}
std::optional<std::string> conditions_of(const std::string & content)
{
	std::string text;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
	{
		const bool is_condition = entry.type == condition_sub_type || entry.type == integer_sub_type || entry.type == float_sub_type;
		if (is_condition)
			text += sub_record_merge_t::serialize_sub_record(entry);
	}
	return text.empty() ? std::nullopt : std::optional<std::string>(text);
}
pattern_t pattern_of(const std::vector<size_t> & state_indices)
{
	pattern_t pattern;
	std::vector<size_t> distinct;
	for (const auto state_index : state_indices)
	{
		if (state_index == 0)
		{
			pattern.push_back(merge_matrix_patterns::absent_symbol);

			continue;
		}
		auto found = std::find(distinct.begin(), distinct.end(), state_index);
		pattern.push_back(static_cast<int>(found - distinct.begin()));
		if (found == distinct.end())
			distinct.push_back(state_index);
	}
	return pattern;
}
std::vector<size_t> decode_sequence(size_t version_count, size_t sequence)
{
	std::vector<size_t> state_indices;
	for (size_t version = 0; version < version_count; ++version)
	{
		state_indices.push_back(sequence % condition_states().size());
		sequence /= condition_states().size();
	}
	return state_indices;
}
merge_matrix_value_case::value_case_t condition_case(const std::string & record_type, const std::vector<size_t> & state_indices)
{
	merge_matrix_list_support::case_request_t request { record_type,
		                                                merge_matrix_levels::dialogue_conditions,
		                                                state_indices.size(),
		                                                nullptr,
		                                                {} };
	request.build_version = [&record_type, &state_indices](size_t version)
	{ return build_info(record_type, condition_states()[state_indices[version]]); };
	merge_matrix_list_support::check_request_t check_request { merge_matrix_list_support::list_unit(record_type, condition_sub_type, 0),
		                                                       "conditions",
		                                                       pattern_of(state_indices),
		                                                       conditions_of,
		                                                       "" };
	request.checks.push_back(merge_matrix_list_support::make_check(check_request));
	return merge_matrix_list_support::make_case(request);
}
} // namespace
case_list_t condition_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		size_t sequence_count = 1;
		for (size_t version = 0; version < version_count; ++version)
			sequence_count *= condition_states().size();

		for (size_t sequence = 0; sequence < sequence_count; ++sequence)
			cases.push_back(condition_case(record_type, decode_sequence(version_count, sequence)));
	}
	return cases;
}
} // namespace merge_matrix_dialogue_cases

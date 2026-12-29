#include "merge_matrix/merge_matrix_region_cases.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <decoder/sub_record_schema.hpp>
#include <algorithm>
#include <optional>
namespace merge_matrix_region_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr int second_occurrence_symbol_offset = 10;
const std::string weather_sub_type = "WEAT";
const std::string sound_sub_type = "SNAM";
const char * const independence_label = "I6";
std::vector<merge_unit_t> units_of_sub_type(const std::string & record_type, const std::string & sub_type)
{
	std::vector<merge_unit_t> units;
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (unit.sub_type == sub_type)
			units.push_back(unit);
	}
	return units;
}
merge_matrix_value_case::value_extractor_t occurrence_extractor(const std::string & sub_type, size_t occurrence)
{
	return [sub_type, occurrence](const std::string & content) -> std::optional<std::string>
	{
		size_t seen = 0;
		for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
		{
			if (entry.type == sub_type && seen++ == occurrence)
				return entry.data;
		}
		return std::nullopt;
	};
}
struct size_assignment_t
{
	std::vector<merge_unit_t> sizes;
	pattern_t pattern;
	size_t assignment;
};
std::vector<size_t> size_choices(const size_assignment_t & request)
{
	const auto symbol_count = static_cast<size_t>(*std::max_element(request.pattern.begin(), request.pattern.end())) + 1;
	std::vector<size_t> choices;
	auto remaining = request.assignment;
	for (size_t symbol = 0; symbol < symbol_count; ++symbol)
	{
		choices.push_back(remaining % request.sizes.size());
		remaining /= request.sizes.size();
	}
	return choices;
}
bool uses_one_size_only(const std::vector<size_t> & choices)
{
	return std::all_of(choices.begin(), choices.end(), [&choices](size_t choice) { return choice == choices.front(); });
}
merge_matrix_value_case::value_case_t weather_case(const size_assignment_t & request, const std::vector<size_t> & choices)
{
	const auto & checked_unit = request.sizes.back();
	merge_matrix_list_support::case_request_t case_request { checked_unit.record_type,
		                                                     merge_matrix_levels::region_weather_size,
		                                                     request.pattern.size(),
		                                                     nullptr,
		                                                     {} };
	std::string sizes_text;
	for (const auto symbol : request.pattern)
		sizes_text += (sizes_text.empty() ? "" : ",") + std::to_string(request.sizes[choices[static_cast<size_t>(symbol)]].payload_size);

	case_request.build_version = [&request, &choices, &checked_unit](size_t version)
	{
		const auto symbol = request.pattern[version];
		const auto & unit = request.sizes[choices[static_cast<size_t>(symbol)]];
		const auto payload = merge_matrix_record_builder::unit_payload(unit, symbol);
		return merge_matrix_record_builder::build_with_payloads({ checked_unit, { { weather_sub_type, payload } } });
	};
	case_request.checks.push_back(merge_matrix_list_support::make_check(
	    { checked_unit, "sizes=" + sizes_text, request.pattern, occurrence_extractor(weather_sub_type, 0), "" }));
	return merge_matrix_list_support::make_case(case_request);
}
void append_weather_cases(const std::vector<merge_unit_t> & sizes, case_list_t & cases)
{
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		for (const auto & pattern : merge_matrix_patterns::enumerate_patterns(version_count, false))
		{
			const auto symbol_count = static_cast<size_t>(*std::max_element(pattern.begin(), pattern.end())) + 1;
			size_t assignments = 1;
			for (size_t symbol = 0; symbol < symbol_count; ++symbol)
				assignments *= sizes.size();

			for (size_t assignment = 0; assignment < assignments; ++assignment)
			{
				const size_assignment_t request { sizes, pattern, assignment };
				const auto choices = size_choices(request);
				if (!uses_one_size_only(choices))
					cases.push_back(weather_case(request, choices));
			}
		}
	}
}
struct sound_pair_t
{
	merge_unit_t unit;
	pattern_t first_pattern;
	pattern_t second_pattern;
};
const std::string first_sound_name = "sound_first";
const std::string second_sound_name = "sound_second";
std::string sound_payload(const std::string & name, int symbol)
{
	return merge_matrix_list_support::fixed_text(name, sound_chance_layout::name_length) +
	       std::string(1, static_cast<char>(symbol + 1));
}
std::string build_sounds(const sound_pair_t & pair, size_t version)
{
	const merge_matrix_record_builder::build_request_t request { pair.unit, { { sound_sub_type, std::nullopt } } };
	sub_record_sequence_t entries { { sound_sub_type, sound_payload(first_sound_name, pair.first_pattern[version]) } };
	const auto second_symbol = pair.second_pattern[version];
	if (second_symbol != merge_matrix_patterns::absent_symbol)
		entries.push_back({ sound_sub_type, sound_payload(second_sound_name, second_symbol + second_occurrence_symbol_offset) });

	return merge_matrix_list_support::append_sub_records(merge_matrix_record_builder::build_with_payloads(request), entries);
}
merge_matrix_value_case::value_case_t sound_case(const sound_pair_t & pair)
{
	merge_matrix_list_support::case_request_t request { pair.unit.record_type,
		                                                merge_matrix_levels::region_sound_occurrence,
		                                                pair.first_pattern.size(),
		                                                nullptr,
		                                                {} };
	request.build_version = [&pair](size_t version) { return build_sounds(pair, version); };
	const merge_matrix_list_support::check_request_t first_request {
		pair.unit, "occurrence=0", pair.first_pattern, occurrence_extractor(sound_sub_type, 0), independence_label
	};
	const merge_matrix_list_support::check_request_t second_request {
		pair.unit, "occurrence=1", pair.second_pattern, occurrence_extractor(sound_sub_type, 1), independence_label
	};
	request.checks = { merge_matrix_list_support::make_check(first_request), merge_matrix_list_support::make_check(second_request) };
	return merge_matrix_list_support::make_case(request);
}
} // namespace
case_list_t weather_size_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto sizes = units_of_sub_type(record_type, weather_sub_type);
	if (sizes.size() >= 2)
		append_weather_cases(sizes, cases);

	return cases;
}
case_list_t sound_occurrence_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_list_support::list_unit(record_type, sound_sub_type, sound_chance_layout::record_size);
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		for (const auto & first : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::value_only))
		{
			for (const auto & second : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
				cases.push_back(sound_case({ unit, first, second }));
		}
	}
	return cases;
}
} // namespace merge_matrix_region_cases

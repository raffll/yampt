#include "merge_matrix/merge_matrix_list_support.hpp"
#include <algorithm>
#include <cstring>
namespace merge_matrix_list_support {
namespace {
constexpr size_t record_header_size = 16;
constexpr size_t size_field_length = 4;
constexpr size_t flags_offset = 12;
constexpr int one_value_limit = 1;
bool uses_only_first_value(const merge_matrix_patterns::pattern_t & pattern)
{
	return std::all_of(pattern.begin(), pattern.end(), [](int symbol) { return symbol < one_value_limit; });
}
pattern_list_t presence_only_patterns(size_t version_count)
{
	pattern_list_t result;
	for (const auto & pattern : merge_matrix_patterns::enumerate_patterns(version_count, true))
	{
		if (uses_only_first_value(pattern))
			result.push_back(pattern);
	}
	return result;
}
} // namespace
pattern_list_t patterns_for(size_t version_count, pattern_set_t set)
{
	switch (set)
	{
	case pattern_set_t::with_absence:
		return merge_matrix_patterns::enumerate_patterns(version_count, true);

	case pattern_set_t::value_only:
		return merge_matrix_patterns::enumerate_patterns(version_count, false);

	case pattern_set_t::presence_only:
		return presence_only_patterns(version_count);
	}

	return {};
}
std::vector<pattern_pair_t> pattern_pairs(size_t version_count, pattern_set_t set)
{
	const auto patterns = patterns_for(version_count, set);
	std::vector<pattern_pair_t> pairs;
	for (const auto & left_pattern : patterns)
	{
		for (const auto & right_pattern : patterns)
			pairs.push_back({ left_pattern, right_pattern });
	}
	return pairs;
}
merge_matrix_unit_list::merge_unit_t list_unit(
    const std::string & record_type,
    const std::string & sub_type,
    size_t payload_size)
{
	const auto kind = payload_size == 0 ? merge_matrix_unit_list::payload_kind_t::text
	                                    : merge_matrix_unit_list::payload_kind_t::bytes;
	return { record_type, sub_type, kind, payload_size };
}
merge_matrix_value_case::value_check_t make_check(const check_request_t & request)
{
	return { request.unit, request.detail, request.pattern, request.extract, request.invariant_label, false };
}
merge_matrix_value_case::value_case_t make_case(const case_request_t & request)
{
	merge_matrix_value_case::value_case_t value_case;
	value_case.record_type = request.record_type;
	value_case.level = std::string(request.level);
	value_case.checks = request.checks;
	value_case.seam = request.seam;
	for (size_t version = 0; version < request.version_count; ++version)
		value_case.contents.push_back(request.build_version(version));
	return value_case;
}
merge_matrix_value_case::value_case_t make_independent_case(const independent_request_t & request)
{
	const auto & pair = request.pair;
	const auto version_count = pair.left_pattern.size();
	merge_matrix_value_case::value_case_t value_case;
	value_case.record_type = request.record_type;
	value_case.level = std::string(request.level);
	value_case.seam = request.seam;
	auto left_check = make_check(request.left_check);
	auto right_check = make_check(request.right_check);
	left_check.pattern = pair.left_pattern;
	right_check.pattern = pair.right_pattern;
	for (size_t version = 0; version < version_count; ++version)
	{
		const auto left_symbol = pair.left_pattern[version];
		const auto right_symbol = pair.right_pattern[version];
		value_case.contents.push_back(request.build_version({ left_symbol, right_symbol }));
		left_check.solo_contents.push_back(request.build_version({ left_symbol, request.right_solo_symbol }));
		right_check.solo_contents.push_back(request.build_version({ request.left_solo_symbol, right_symbol }));
	}
	left_check.invariant_label = independence_label;
	right_check.invariant_label = independence_label;
	value_case.checks = { left_check, right_check };
	return value_case;
}
std::string make_sub(const std::string & type, const std::string & data)
{
	return type + little_endian(static_cast<uint32_t>(data.size()), size_field_length) + data;
}
std::string append_sub_records(const std::string & content, const sub_record_sequence_t & entries)
{
	auto combined = sub_record_merge_t::parse_sub_records(content);
	combined.insert(combined.end(), entries.begin(), entries.end());
	return sub_record_merge_t::reconstruct_record(content, combined);
}
std::string make_record(const std::string & record_type, const std::string & body, uint32_t record_flags)
{
	auto header = record_type + little_endian(static_cast<uint32_t>(body.size()), size_field_length);
	header.resize(record_header_size, '\0');
	std::memcpy(header.data() + flags_offset, &record_flags, sizeof(record_flags));
	return header + body;
}
std::string make_text(const std::string & text)
{
	return text + std::string(1, '\0');
}
std::string fixed_text(const std::string & text, size_t length)
{
	auto result = text;
	result.resize(length, '\0');
	return result;
}
std::string little_endian(uint32_t value, size_t byte_count)
{
	std::string bytes(byte_count, '\0');
	std::memcpy(bytes.data(), &value, byte_count);
	return bytes;
}
std::string trim_at_null(const std::string & text)
{
	return text.substr(0, text.find('\0'));
}
std::string value_name(const std::string & prefix, int symbol)
{
	return prefix + "_" + std::to_string(symbol);
}
bool is_present(int symbol)
{
	return symbol != merge_matrix_patterns::absent_symbol;
}
} // namespace merge_matrix_list_support

#include "merge_matrix/merge_matrix_case_support.hpp"
#include <decoder/record_header_flags.hpp>
namespace merge_matrix_case_support {
using merge_matrix_value_case::value_extractor_t;
namespace {
const std::string bit_set_text = "1";
const std::string bit_clear_text = "0";
std::optional<std::string> bit_text(bool bit_on)
{
	return bit_on ? bit_set_text : bit_clear_text;
}
} // namespace
std::vector<bit_combo_t> bit_combos(size_t version_count)
{
	std::vector<bit_combo_t> combos;
	for (const auto & pattern : merge_matrix_patterns::enumerate_two_value_patterns(version_count))
	{
		combos.push_back({ pattern, false });
		combos.push_back({ pattern, true });
	}
	return combos;
}
bool bit_in_version(const bit_combo_t & combo, size_t version)
{
	const bool differs_from_base = combo.pattern[version] != 0;
	return combo.base_bit != differs_from_base;
}
std::string describe_base_bit(const bit_combo_t & combo)
{
	return combo.base_bit ? "base=1" : "base=0";
}
value_extractor_t field_extractor(const std::string & sub_type, size_t offset, size_t length)
{
	return [sub_type, offset, length](const std::string & content) -> std::optional<std::string>
	{
		const auto payload = merge_matrix_value_case::sub_record_value(content, sub_type);
		if (!payload)
			return std::nullopt;

		return payload->substr(offset, length);
	};
}
value_extractor_t bit_extractor(const std::string & sub_type, size_t offset, unsigned bit_index)
{
	return [sub_type, offset, bit_index](const std::string & content) -> std::optional<std::string>
	{
		const auto payload = merge_matrix_value_case::sub_record_value(content, sub_type);
		if (!payload)
			return std::nullopt;

		const auto byte_value = static_cast<unsigned char>((*payload)[offset]);
		return bit_text(((byte_value >> bit_index) & 1u) != 0);
	};
}
bool is_winner_only_header_bit(unsigned bit_index)
{
	const uint32_t mask = 1u << bit_index;
	return (mask & (record_header_flags::independent_bits | record_header_flags::presence_bits)) == 0;
}
bool is_presence_header_bit(unsigned bit_index)
{
	return ((1u << bit_index) & record_header_flags::presence_bits) != 0;
}
value_extractor_t header_bit_extractor(unsigned bit_index)
{
	return [bit_index](const std::string & content) -> std::optional<std::string>
	{
		const auto flags = record_header_flags::read_flags(content);
		return bit_text(((flags >> bit_index) & 1u) != 0);
	};
}
} // namespace merge_matrix_case_support

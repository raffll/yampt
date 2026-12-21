#pragma once
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <cstdint>
#include <map>
#include <optional>
#include <string>
namespace merge_matrix_record_builder {
using payload_overrides_t = std::map<std::string, std::optional<std::string>>;
struct build_request_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	payload_overrides_t overrides;
};
struct field_variant_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	size_t offset;
	size_t length;
	int symbol;
};
struct bit_variant_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	size_t offset;
	unsigned bit_index;
	bool bit_on;
};
std::string unit_payload(const merge_matrix_unit_list::merge_unit_t & unit, int symbol);
std::string base_payload(const merge_matrix_unit_list::merge_unit_t & unit);
std::string build_version(const merge_matrix_unit_list::merge_unit_t & unit, int symbol);
std::string build_with_payloads(const build_request_t & request);
void apply_field_symbol(std::string & payload, const field_variant_t & variant);
void apply_bit_value(std::string & payload, const bit_variant_t & variant);
std::string field_variant_payload(const field_variant_t & variant);
std::string splice_variant_payload(const field_variant_t & variant);
std::string bit_variant_payload(const bit_variant_t & variant);
std::string version_with_flags(const merge_matrix_unit_list::merge_unit_t & unit, uint32_t flags);
bool is_linked_flag_unit(const merge_matrix_unit_list::merge_unit_t & unit);
} // namespace merge_matrix_record_builder

#pragma once
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace merge_matrix_cell_builder {
struct group_spec_t
{
	uint64_t identity = 0;
	uint32_t raw_reference = 0;
	std::optional<int> owner_symbol;
	int scale_symbol = 0;
	bool deleted = false;
	std::optional<int> marker_symbol;
};
struct cell_version_t
{
	merge_matrix_record_builder::payload_overrides_t header;
	std::vector<group_spec_t> groups;
};
struct built_version_t
{
	std::string content;
	std::vector<uint64_t> identities;
};
constexpr uint32_t override_high_byte_shift = 24;
std::vector<merge_matrix_unit_list::merge_unit_t> header_units();
merge_matrix_unit_list::merge_unit_t header_unit(const std::string & sub_type);
built_version_t build_version(const cell_version_t & version);
uint32_t override_reference(uint32_t object_index, uint32_t master_byte);
std::string owner_payload(int symbol);
} // namespace merge_matrix_cell_builder

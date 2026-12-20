#pragma once
#include <string>
#include <vector>
namespace merge_matrix_unit_list {
enum class payload_kind_t
{
	text,
	bytes
};
struct merge_unit_t
{
	std::string record_type;
	std::string sub_type;
	payload_kind_t kind;
	size_t payload_size;
};
std::vector<merge_unit_t> list_units(const std::string & record_type);
merge_unit_t bystander_unit(const std::string & record_type, const std::string & sub_type);
std::string describe_unit(const merge_unit_t & unit);
} // namespace merge_matrix_unit_list

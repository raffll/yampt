#pragma once
#include "sub_record_order/sub_record_order_types.hpp"
#include <map>
#include <set>
#include <string>
#include <vector>
namespace sub_record_order_cases {
struct group_member_t
{
	std::string sub_type;
	int binary_idx;
};
struct copy_case_t
{
	std::string record_type;
	std::string label;
	std::string source_content;
	std::string target_content;
	std::vector<group_member_t> members;
};
using failure_groups_t = std::map<std::string, std::set<std::string>>;
std::vector<const sub_record_order::record_order_t *> sweep_orders();
std::string build_full_record(const sub_record_order::record_order_t & order);
std::vector<std::string> sub_type_sequence(const std::string & content);
std::vector<copy_case_t> build_single_cases(const sub_record_order::record_order_t & order);
std::vector<copy_case_t> build_group_cases(const sub_record_order::record_order_t & order);
std::vector<std::string> order_failures(const std::string & record_type, const std::string & content);
std::string describe_failure(const copy_case_t & copy_case, const std::string & failure);
void print_failure_groups(const failure_groups_t & groups);
} // namespace sub_record_order_cases

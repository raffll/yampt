#pragma once
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>
namespace merge_matrix_invariants {
constexpr const char * nobody_changed = "I1";
constexpr const char * winner_changed = "I2";
constexpr const char * intermediate_changed = "I3";
constexpr const char * changed_flag = "I4";
constexpr const char * output_order = "I10";
constexpr const char * condition_block = "I11";
constexpr const char * table_order = "I12";
constexpr const char * append_order_group = "append-order bug";
constexpr const char * two_versions = "two_versions";
struct case_run_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	merge_matrix_patterns::pattern_t pattern;
	std::string winner_content;
	merge_result_t result;
};
struct invariant_failure_t
{
	std::string invariant;
	std::string expected;
	std::string actual;
};
int expected_symbol(const merge_matrix_patterns::pattern_t & pattern);
std::vector<invariant_failure_t> check_invariants(const case_run_t & run);
std::vector<invariant_failure_t> check_table_order(const case_run_t & run);
std::vector<invariant_failure_t> check_condition_block(const std::string & record_type, const std::string & content);
} // namespace merge_matrix_invariants

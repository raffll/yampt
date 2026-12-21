#pragma once
#include "merge_matrix/merge_matrix_cell_effective.hpp"
#include "merge_matrix/merge_matrix_runner.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace merge_matrix_cell_runner {
enum class compare_mode_t
{
	exact,
	trailing_nulls_ignored
};
enum class expectation_t
{
	truth_table,
	winner_value,
	water_group
};
struct cell_check_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string detail;
	merge_matrix_cell_effective::extractor_t extract;
	std::string invariant_label;
	compare_mode_t mode = compare_mode_t::exact;
	expectation_t expectation = expectation_t::truth_table;
};
struct cell_case_t
{
	std::string level;
	std::vector<std::string> contents;
	std::vector<std::vector<uint64_t>> identities;
	std::vector<cell_check_t> checks;
};
void run_cell_case(const cell_case_t & cell_case, merge_matrix_runner::matrix_outcome_t & outcome);
} // namespace merge_matrix_cell_runner

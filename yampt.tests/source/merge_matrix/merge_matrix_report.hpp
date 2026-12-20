#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include <string>
#include <vector>
namespace merge_matrix_report {
constexpr size_t line_cap = 200;
struct matrix_report_t
{
	size_t total = 0;
	size_t failed = 0;
	size_t known = 0;
	size_t stale = 0;
	size_t unexpected = 0;
	std::vector<std::string> lines;
};
std::string format_failure_line(const merge_matrix_runner::matrix_failure_t & failure);
std::string format_summary(const matrix_report_t & report);
matrix_report_t build_report(const merge_matrix_runner::matrix_outcome_t & outcome, const std::string & record_type);
} // namespace merge_matrix_report

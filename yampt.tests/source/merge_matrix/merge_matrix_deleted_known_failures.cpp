#include "merge_matrix/merge_matrix_deleted_known_failures.hpp"
namespace merge_matrix_deleted_known_failures {
void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries)
{
	append_part_1(entries);
	append_part_2(entries);
	append_part_3(entries);
	append_part_4(entries);
}
} // namespace merge_matrix_deleted_known_failures

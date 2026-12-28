#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_deleted_known_failures.hpp"
#include "merge_matrix/merge_matrix_guard_known_failures.hpp"
namespace merge_matrix_known_failures {
const std::vector<known_failure_t> & known_failures()
{
	static const auto entries = []
	{
	std::vector<known_failure_t> list = {
	};
	merge_matrix_deleted_known_failures::append_all(list);
	merge_matrix_guard_known_failures::append_all(list);
	return list;
	}();
	return entries;
}
bool matches_failure(const known_failure_t & known, const merge_matrix_runner::matrix_failure_t & failure)
{
const auto & unit = failure.unit;
if (known.record_type != unit.record_type || known.sub_type != unit.sub_type)
return false;
if (known.payload_size != unit.payload_size || known.invariant != failure.failure.invariant)
return false;
if (known.level != failure.level || known.detail != failure.detail)
return false;
return known.row_id == failure.row_id && known.pattern_text == failure.pattern_text;
}
bool is_well_formed(const known_failure_t & known)
{
const bool has_reference = !known.todo_reference.empty();
const bool names_unit = !known.record_type.empty() && !known.sub_type.empty();
const bool names_case = !known.row_id.empty() && !known.pattern_text.empty();
const bool names_level =
    !known.level.empty() && (known.level == merge_matrix_levels::sub_record || !known.detail.empty());
return has_reference && names_unit && names_case && names_level && !known.invariant.empty();
}
} // namespace merge_matrix_known_failures

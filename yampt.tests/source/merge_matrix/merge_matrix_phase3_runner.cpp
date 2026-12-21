#include "merge_matrix/merge_matrix_phase3_runner.hpp"
#include "merge_matrix/merge_matrix_field_cases.hpp"
#include "merge_matrix/merge_matrix_record_cases.hpp"
#include <array>
#include <stdexcept>
namespace merge_matrix_phase3_runner {
namespace {
using case_factory_t = merge_matrix_case_support::case_list_t (*)(const std::string & record_type);
struct level_factory_t
{
	std::string_view level;
	case_factory_t factory;
};
constexpr std::array<level_factory_t, 12> level_factories { {
    { merge_matrix_levels::field, merge_matrix_field_cases::field_cases },
    { merge_matrix_levels::byte_splice, merge_matrix_field_cases::byte_splice_cases },
    { merge_matrix_levels::bit, merge_matrix_field_cases::bit_cases },
    { merge_matrix_levels::header_bit, merge_matrix_record_cases::header_bit_cases },
    { merge_matrix_levels::independent_sub_record, merge_matrix_record_cases::independent_sub_record_cases },
    { merge_matrix_levels::independent_field, merge_matrix_field_cases::independent_field_cases },
    { merge_matrix_levels::independent_bit, merge_matrix_field_cases::independent_bit_cases },
    { merge_matrix_levels::independent_header_bit, merge_matrix_record_cases::independent_header_bit_cases },
    { merge_matrix_levels::trailing_null, merge_matrix_record_cases::trailing_null_cases },
    { merge_matrix_levels::empty_value, merge_matrix_record_cases::empty_value_cases },
    { merge_matrix_levels::empty_sub_record, merge_matrix_record_cases::empty_sub_record_cases },
    { merge_matrix_levels::size_change, merge_matrix_record_cases::size_change_cases },
} };
case_factory_t factory_for_level(std::string_view level)
{
	for (const auto & entry : level_factories)
	{
		if (entry.level == level)
			return entry.factory;
	}
	throw std::invalid_argument("unknown matrix level " + std::string(level));
}
} // namespace
const std::vector<std::string> & generic_path_record_types()
{
	static const std::vector<std::string> record_types = {
		"ACTI", "ALCH", "APPA", "BODY", "BOOK", "BSGN", "CLAS", "CONT", "CREA", "DOOR",
		"ENCH", "GLOB", "GMST", "INGR", "LIGH", "LOCK", "LTEX", "MGEF", "MISC", "NPC_",
		"PROB", "RACE", "REPA", "SKIL", "SNDG", "SOUN", "SPEL", "SSCR", "STAT", "WEAP",
	};
	return record_types;
}
merge_matrix_runner::matrix_outcome_t run_level(const std::string & record_type, std::string_view level)
{
	merge_matrix_runner::matrix_outcome_t outcome;
	outcome.level = std::string(level);
	for (const auto & value_case : factory_for_level(level)(record_type))
		merge_matrix_value_case::run_value_case(value_case, outcome);

	return outcome;
}
} // namespace merge_matrix_phase3_runner

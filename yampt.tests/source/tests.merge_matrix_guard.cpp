#include "merge_matrix/merge_matrix_catch_report.hpp"
#include "merge_matrix/merge_matrix_deleted_cases.hpp"
#include "merge_matrix/merge_matrix_field_cases.hpp"
#include "merge_matrix/merge_matrix_guard_cases.hpp"
#include "merge_matrix/merge_matrix_guard_examples.hpp"
#include "merge_matrix/merge_matrix_keyed_cases.hpp"
#include "merge_matrix/merge_matrix_leveled_cases.hpp"
#include <catch2/catch_all.hpp>
#include <iostream>
namespace {
const std::vector<std::string> field_record_types = { "ALCH", "CONT", "NPC_", "SPEL", "WEAP" };
const std::vector<std::string> keyed_record_types = { "CONT", "NPC_" };
const std::vector<std::string> leveled_record_types = { "LEVC", "LEVI" };
using case_factory_t = merge_matrix_guard_cases::case_list_t (*)(const std::string & record_type);
struct sweep_request_t
{
	std::vector<std::string> record_types;
	case_factory_t factory;
	std::string_view level;
};
void run_sweep(const sweep_request_t & request)
{
	size_t level_total = 0;
	for (const auto & record_type : request.record_types)
	{
		merge_matrix_runner::matrix_outcome_t outcome;
		merge_matrix_guard_cases::run_guard_sweep({ request.factory(record_type), std::string(request.level) }, outcome);
		merge_matrix_catch_report::report_outcome(outcome, record_type);
		level_total += outcome.total_cases;
	}
	std::cout << "[matrix] level=" << request.level << " cases=" << level_total << '\n';
	REQUIRE(level_total > 0);
}
} // namespace
TEST_CASE("auto_merge_t::execute, guard matrix, fields", "[i][matrix][matrix_guard]")
{
	run_sweep({ field_record_types, merge_matrix_field_cases::field_cases, merge_matrix_levels::guard_field });
}
TEST_CASE("auto_merge_t::execute, guard matrix, flag bits", "[i][matrix][matrix_guard]")
{
	run_sweep({ field_record_types, merge_matrix_field_cases::bit_cases, merge_matrix_levels::guard_bit });
}
TEST_CASE("auto_merge_t::execute, guard matrix, whole record presence", "[i][matrix][matrix_guard]")
{
	run_sweep({ field_record_types, merge_matrix_deleted_cases::deleted_record_cases, merge_matrix_levels::guard_deleted_record });
}
TEST_CASE("auto_merge_t::execute, guard matrix, leveled list entries", "[i][matrix][matrix_guard]")
{
	run_sweep({ leveled_record_types, merge_matrix_leveled_cases::item_cases, merge_matrix_levels::guard_leveled_item });
}
TEST_CASE("auto_merge_t::execute, guard matrix, container and npc item entries", "[i][matrix][matrix_guard]")
{
	run_sweep({ keyed_record_types, merge_matrix_keyed_cases::key_cases, merge_matrix_levels::guard_keyed_entry });
}
TEST_CASE("auto_merge_t::execute, guard matrix, shockball example", "[i][matrix][matrix_guard]")
{
	merge_matrix_runner::matrix_outcome_t outcome;
	merge_matrix_guard_examples::run_shockball_example(outcome);
	merge_matrix_catch_report::report_outcome(outcome, "SPEL");
	REQUIRE(outcome.total_cases > 0);
}
TEST_CASE("auto_merge_t::execute, guard matrix, Com_Chest_11_k01 example", "[i][matrix][matrix_guard]")
{
	merge_matrix_runner::matrix_outcome_t outcome;
	merge_matrix_guard_examples::run_chest_example(outcome);
	merge_matrix_catch_report::report_outcome(outcome, "CONT");
	REQUIRE(outcome.total_cases > 0);
}

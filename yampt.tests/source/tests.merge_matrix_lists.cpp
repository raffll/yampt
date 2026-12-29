#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_list_runner.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "merge_matrix/merge_matrix_phase3_runner.hpp"
#include "merge_matrix/merge_matrix_report.hpp"
#include "merge_matrix/merge_matrix_runner.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <array>
#include <iostream>
namespace {
void report_outcome(const merge_matrix_runner::matrix_outcome_t & outcome, const std::string & record_type)
{
	const auto report = merge_matrix_report::build_report(outcome, record_type);
	for (const auto & line : report.lines)
		std::cout << line << '\n';
	std::cout << record_type << " level=" << outcome.level << " " << merge_matrix_report::format_summary(report) << '\n';
	INFO(record_type + " " + outcome.level);
	CHECK(report.unexpected == 0);
	CHECK(report.stale == 0);
}
void run_mechanism(const merge_matrix_list_runner::mechanism_t & mechanism)
{
	size_t mechanism_total = 0;
	for (const auto & record_type : mechanism.record_types)
	{
		for (const auto & level_factory : mechanism.levels)
		{
			const auto outcome = merge_matrix_list_runner::run_level(record_type, level_factory);
			report_outcome(outcome, record_type);
			mechanism_total += outcome.total_cases;
		}
	}
	std::cout << "[matrix] list mechanism cases=" << mechanism_total << '\n';
	REQUIRE(mechanism_total > 0);
}
constexpr std::array<std::string_view, 11> generic_levels = {
	merge_matrix_levels::field,
	merge_matrix_levels::byte_splice,
	merge_matrix_levels::bit,
	merge_matrix_levels::header_bit,
	merge_matrix_levels::independent_sub_record,
	merge_matrix_levels::independent_field,
	merge_matrix_levels::independent_bit,
	merge_matrix_levels::independent_header_bit,
	merge_matrix_levels::trailing_null,
	merge_matrix_levels::empty_value,
	merge_matrix_levels::empty_sub_record,
};
void run_generic_levels_for(const std::string & record_type)
{
	size_t record_total = 0;
	const auto sub_record_outcome = merge_matrix_runner::run_record_type(record_type);
	report_outcome(sub_record_outcome, record_type);
	record_total += sub_record_outcome.total_cases;
	for (const auto level : generic_levels)
	{
		const auto outcome = merge_matrix_phase3_runner::run_level(record_type, level);
		report_outcome(outcome, record_type);
		record_total += outcome.total_cases;
	}
	std::cout << "[matrix] " << record_type << " unit levels cases=" << record_total << '\n';
	REQUIRE(record_total > 0);
}
constexpr size_t extractor_sample_stride = 7;
size_t count_extractor_mismatches(const merge_matrix_list_support::case_list_t & cases)
{
size_t mismatches = 0;
for (size_t case_index = 0; case_index < cases.size(); case_index += extractor_sample_stride)
{
const auto & value_case = cases[case_index];
for (const auto & check : value_case.checks)
{
for (size_t version = 0; version < value_case.contents.size(); ++version)
{
const bool has_value = check.extract(value_case.contents[version]).has_value();
const bool pattern_present = merge_matrix_list_support::is_present(check.pattern[version]);
mismatches += has_value == pattern_present ? 0 : 1;
}
}
}
return mismatches;
}
void check_extractors(const merge_matrix_list_runner::mechanism_t & mechanism)
{
for (const auto & record_type : mechanism.record_types)
{
for (const auto & level_factory : mechanism.levels)
{
const auto cases = level_factory.factory(record_type);
INFO(record_type + " " + std::string(level_factory.level));
CHECK(count_extractor_mismatches(cases) == 0);
}
}
}bool has_keyed_spec(const std::string & record_type, const std::string & sub_type)
{
	size_t spec_count = 0;
	const auto * specs = keyed_list_specs_for(record_type, spec_count);
	for (size_t spec_index = 0; spec_index < spec_count; ++spec_index)
	{
		if (sub_type == specs[spec_index].sub_type)
			return true;
	}
	return false;
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, presence only pattern counts", "[u][matrix][matrix_lists]")
{
	using merge_matrix_list_support::pattern_set_t;
	CHECK(merge_matrix_list_support::patterns_for(2, pattern_set_t::presence_only).size() == 4);
	CHECK(merge_matrix_list_support::patterns_for(3, pattern_set_t::presence_only).size() == 8);
	CHECK(merge_matrix_list_support::patterns_for(4, pattern_set_t::presence_only).size() == 16);
	CHECK(merge_matrix_list_support::patterns_for(3, pattern_set_t::with_absence).size() == 15);
	CHECK(merge_matrix_list_support::patterns_for(4, pattern_set_t::value_only).size() == 15);
	CHECK(merge_matrix_list_support::pattern_pairs(3, pattern_set_t::with_absence).size() == 225);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, list mechanisms come from the behavior table", "[u][matrix][matrix_lists]")
{
	for (const auto & record_type : merge_matrix_list_runner::leveled_lists().record_types)
		CHECK(decode_mode_for(record_type) == decode_mode_t::leveled);
	for (const auto & record_type : merge_matrix_list_runner::enam_slots().record_types)
		CHECK(is_enam_effect_list(record_type));
	for (const auto & record_type : merge_matrix_list_runner::armor_parts().record_types)
		CHECK(merge_strategy_for(record_type) == merge_strategy_t::armor_parts);
	for (const auto & record_type : merge_matrix_list_runner::faction_reactions().record_types)
		CHECK(reaction_pair_for(record_type) != nullptr);
	CHECK(has_keyed_spec("CONT", "NPCO"));
	CHECK(has_keyed_spec("RACE", "NPCS"));
	CHECK(has_keyed_spec("NPC_", "NPCO"));
	CHECK(has_keyed_spec("NPC_", "NPCS"));
	CHECK(has_keyed_spec("CREA", "NPCO"));
	CHECK(has_keyed_spec("CREA", "NPCS"));
	CHECK(has_keyed_spec("REGN", "SNAM"));
	CHECK_FALSE(has_keyed_spec("BSGN", "NPCS"));
}
TEST_CASE("leveled_list_merge_t::merge, truth table matrix, leveled lists LEVI and LEVC", "[u][matrix][matrix_lists]")
{
	run_mechanism(merge_matrix_list_runner::leveled_lists());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, keyed lists NPCO, NPCS and SNAM", "[u][matrix][matrix_lists]")
{
	run_mechanism(merge_matrix_list_runner::keyed_lists());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, FACT reactions", "[u][matrix][matrix_lists]")
{
	run_mechanism(merge_matrix_list_runner::faction_reactions());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ENAM slots", "[u][matrix][matrix_lists]")
{
	run_mechanism(merge_matrix_list_runner::enam_slots());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ARMO and CLOT parts", "[u][matrix][matrix_lists]")
{
	run_mechanism(merge_matrix_list_runner::armor_parts());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ARMO unit levels", "[u][matrix][matrix_lists]")
{
	run_generic_levels_for("ARMO");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CLOT unit levels", "[u][matrix][matrix_lists]")
{
	run_generic_levels_for("CLOT");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, FACT unit levels", "[u][matrix][matrix_lists]")
{
	run_generic_levels_for("FACT");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, list extractors read the built versions", "[u][matrix][matrix_lists]")
{
check_extractors(merge_matrix_list_runner::leveled_lists());
check_extractors(merge_matrix_list_runner::keyed_lists());
check_extractors(merge_matrix_list_runner::faction_reactions());
check_extractors(merge_matrix_list_runner::enam_slots());
check_extractors(merge_matrix_list_runner::armor_parts());
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, FACT reactions are written after every other sub-record", "[u][matrix][matrix_lists]")
{
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
const auto faction = [](bool with_data)
{
std::string body = make_sub("NAME", make_text("matrix_record")) + make_sub("FNAM", make_text("matrix faction"));
if (with_data)
body += make_sub("FADT", std::string(240, '\x01'));
body += make_sub("ANAM", make_text("other_faction")) + make_sub("INTV", merge_matrix_list_support::little_endian(5, 4));
return merge_matrix_list_support::make_record("FACT", body);
};
merge_input_t input;
input.rec_type = "FACT";
input.record_id = "matrix_record";
input.version_contents = { faction(false), faction(true), faction(false) };
const auto result = sub_record_merge_t::merge(input);
REQUIRE(result.changed);
const auto sub_records = sub_record_merge_t::parse_sub_records(result.content);
REQUIRE(sub_records.size() == 5);
CHECK(sub_records[2].type == "FADT");
CHECK(sub_records[3].type == "ANAM");
CHECK(sub_records[4].type == "INTV");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ARMO parts are written after the header sub-records", "[u][matrix][matrix_lists]")
{
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
const auto armor = [](bool with_model)
{
std::string body = make_sub("NAME", make_text("matrix_record"));
if (with_model)
body += make_sub("MODL", make_text("matrix.nif"));
body += make_sub("INDX", std::string(1, '\x05')) + make_sub("BNAM", make_text("male_part"));
return merge_matrix_list_support::make_record("ARMO", body);
};
merge_input_t input;
input.rec_type = "ARMO";
input.record_id = "matrix_record";
input.version_contents = { armor(false), armor(true), armor(false) };
const auto result = sub_record_merge_t::merge(input);
REQUIRE(result.changed);
const auto sub_records = sub_record_merge_t::parse_sub_records(result.content);
REQUIRE(sub_records.size() == 4);
CHECK(sub_records[1].type == "MODL");
CHECK(sub_records[2].type == "INDX");
CHECK(sub_records[3].type == "BNAM");
}

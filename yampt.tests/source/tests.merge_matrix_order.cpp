#include "merge_matrix/merge_matrix_invariants.hpp"
#include "merge_matrix/merge_matrix_runner.hpp"
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <iostream>
#include <map>
#include <set>

namespace {
using merge_matrix_invariants::case_run_t;
constexpr size_t unit_line_cap = 2;
constexpr size_t size_field_bytes = 4;
constexpr size_t record_header_padding = 8;
const std::vector<std::string> matrix_record_types = { "DOOR", "MISC", "WEAP", "ALCH", "NPC_", "ACTI", "APPA", "BODY",
	                                                   "BOOK", "BSGN", "CLAS", "CONT", "CREA", "ENCH", "GLOB", "GMST",
	                                                   "INGR", "LIGH", "LOCK", "LTEX", "MGEF", "PROB", "RACE", "REPA",
	                                                   "SKIL", "SNDG", "SOUN", "SPEL", "SSCR", "STAT", "ARMO", "CLOT",
	                                                   "DIAL", "FACT", "INFO", "REGN" };

std::string make_sub_record(const std::string & type, const std::string & payload)
{
	std::string result = type;
	const auto size_value = static_cast<uint32_t>(payload.size());
	result.append(reinterpret_cast<const char *>(&size_value), size_field_bytes);
	return result + payload;
}

std::string make_content(const std::vector<std::string> & types)
{
	std::string content;
	for (const auto & type : types)
		content += make_sub_record(type, "x");
	std::string header = "DOOR";
	const auto body_size = static_cast<uint32_t>(content.size());
	header.append(reinterpret_cast<const char *>(&body_size), size_field_bytes);
	header.append(record_header_padding, '\0');
	return header + content;
}

case_run_t make_run(
    const std::string & record_type,
    const std::vector<std::string> & winner,
    const std::vector<std::string> & merged)
{
	const merge_matrix_unit_list::merge_unit_t unit {
		record_type, "SNAM", merge_matrix_unit_list::payload_kind_t::text, 0
	};
	return { unit, { 0, 0, 1 }, make_content(winner), { true, make_content(merged) } };
}

std::string describe_failure(const merge_matrix_runner::matrix_failure_t & failure)
{
	return failure.unit.record_type + " " + failure.unit.sub_type + " " + failure.row_id + " " + failure.pattern_text +
	       " " + failure.failure.actual;
}

void print_group(const std::string & group, const std::set<std::string> & lines)
{
	std::map<std::string, size_t> counts;
	for (const auto & line : lines)
		++counts[line.substr(0, line.find(' '))];
	std::map<std::string, size_t> printed_per_unit;
	std::cout << "group " << group << ": distinct=" << lines.size() << '\n';
	for (const auto & [record_type, count] : counts)
		std::cout << "  " << record_type << "=" << count;
	std::cout << '\n';
	for (const auto & line : lines)
	{
		const auto unit_end = line.find(' ', line.find(' ') + 1);
		if (++printed_per_unit[line.substr(0, unit_end)] > unit_line_cap)
			continue;

		std::cout << "  " << line << '\n';
	}
}
} // namespace

TEST_CASE("sub_record_merge_t::merge, matrix invariant I12 accepts a merge in table order", "[u][matrix]")
{
	const auto failures = merge_matrix_invariants::check_table_order(
	    make_run("DOOR", { "NAME", "MODL", "SNAM" }, { "NAME", "MODL", "FNAM", "SNAM" }));
	CHECK(failures.empty());
}

TEST_CASE(
    "sub_record_merge_t::merge, matrix invariant I12 groups an appended sub-record as the append-order bug",
    "[u][matrix]")
{
	const auto failures = merge_matrix_invariants::check_table_order(
	    make_run("DOOR", { "NAME", "MODL", "SNAM" }, { "NAME", "MODL", "SNAM", "FNAM" }));
	REQUIRE(failures.size() == 1);
	CHECK(failures[0].invariant == merge_matrix_invariants::table_order);
	CHECK(failures[0].expected == merge_matrix_invariants::append_order_group);
	CHECK(failures[0].actual == "out_of_order FNAM");
}

TEST_CASE("sub_record_merge_t::merge, matrix invariant I12 reports a split bound group", "[u][matrix]")
{
	const auto failures = merge_matrix_invariants::check_table_order(
	    make_run("ALCH", { "NAME", "MODL", "ALDT", "ENAM" }, { "NAME", "MODL", "ALDT", "ENAM", "FNAM", "ENAM" }));
	REQUIRE_FALSE(failures.empty());
	CHECK(
	    std::any_of(failures.begin(), failures.end(), [](const merge_matrix_invariants::invariant_failure_t & failure) {
		return failure.actual.starts_with("split_bound_group");
	}));
	for (const auto & failure : failures)
		CHECK(failure.expected == merge_matrix_invariants::append_order_group);
}

TEST_CASE("sub_record_merge_t::merge, matrix invariant I12 groups a violating winner under its M id", "[u][matrix]")
{
	const auto failures = merge_matrix_invariants::check_table_order(
	    make_run("DOOR", { "NAME", "SNAM", "MODL" }, { "NAME", "SNAM", "MODL" }));
	REQUIRE_FALSE(failures.empty());
	for (const auto & failure : failures)
		CHECK(failure.expected == "M05");
}

TEST_CASE("sub_record_merge_t::merge, matrix invariant I12 is off by default", "[u][matrix]")
{
	const auto outcome = merge_matrix_runner::run_record_type("DOOR");
	for (const auto & failure : outcome.failures)
		CHECK(failure.failure.invariant != merge_matrix_invariants::table_order);
}

TEST_CASE("sub_record_merge_t::merge, order coverage I12 failures grouped by bug", "[u][.order_coverage]")
{
	std::map<std::string, std::set<std::string>> groups;
	size_t total_cases = 0;
	size_t total_failures = 0;
	for (const auto & record_type : matrix_record_types)
	{
		const auto outcome = merge_matrix_runner::run_record_type(record_type, { true });
		total_cases += outcome.total_cases;
		for (const auto & failure : outcome.failures)
		{
			if (failure.failure.invariant != merge_matrix_invariants::table_order)
				continue;
			++total_failures;
			groups[failure.failure.expected].insert(describe_failure(failure));
		}
	}
	for (const auto & [group, lines] : groups)
		print_group(group, lines);
	std::cout << "I12: cases=" << total_cases << ", failures=" << total_failures << ", groups=" << groups.size()
	          << '\n';
}
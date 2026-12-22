#include "sub_record_order/sub_record_order_checker.hpp"
#include "sub_record_order/sub_record_order_comparison.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <algorithm>
#include <catch2/catch_all.hpp>
#include <iostream>
#include <utility/record_types.hpp>
namespace {
using namespace sub_record_order;

const std::vector<std::string> handled_record_types = {
	"ACTI", "ALCH", "APPA", "ARMO", "BODY", "BOOK", "BSGN", "CLAS", "CLOT", "CONT", "CREA", "DOOR", "ENCH", "GLOB", "GMST",
	"INGR", "LIGH", "LOCK", "MGEF", "MISC", "NPC_", "PROB", "RACE", "REPA", "SKIL", "SNDG", "SOUN", "SPEL", "SSCR", "STAT",
	"WEAP", "DIAL", "INFO", "FACT", "LEVI", "LEVC", "REGN", "SCPT", "PGRD", "LAND", "CELL", "CELL@ref", "LTEX", "TES3"
};

bool has_violation(const std::vector<violation_t> & violations, violation_kind_t kind)
{
	return std::any_of(violations.begin(), violations.end(), [&](const violation_t & violation) { return violation.kind == kind; });
}

std::vector<violation_t> check_sequence(std::string_view record_type, const std::vector<std::string> & sequence)
{
	return check_order({ record_type, sequence });
}

bool has_disagreement(const std::vector<disagreement_t> & disagreements, disagreement_kind_t kind, const std::string & sub_type)
{
	return std::any_of(disagreements.begin(), disagreements.end(), [&](const disagreement_t & disagreement) {
		return disagreement.kind == kind && disagreement.sub_type == sub_type;
	});
}

const record_order_t sample_order = {
	"SAMP",
	{
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "INDX" }, occurrence_t::optional_repeats, bound_group_t::armor_part, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::armor_part, false },
	    { { "ENAM" }, occurrence_t::optional, bound_group_t::none, false },
	}
};
} // namespace

TEST_CASE("sub_record_schema_t::record_composition, order table has an entry for every handled record type", "[u]")
{
	for (const auto & record_type : handled_record_types)
	{
		INFO("record type without order table entry: " << record_type);
		REQUIRE(find_record_order(record_type) != nullptr);
	}
	REQUIRE(all_record_orders().size() == handled_record_types.size());
}

TEST_CASE("sub_record_schema_t::record_composition, order table has an entry for every name-bearing record type", "[u]")
{
	for (const auto & name_record : record_types::fnam_records)
	{
		INFO("record type without order table entry: " << name_record.record_id);
		REQUIRE(find_record_order(name_record.record_id) != nullptr);
	}
}

TEST_CASE("sub_record_schema_t::record_composition, order table rows are non-empty and use known sub-record names", "[u]")
{
	for (const auto & order : all_record_orders())
	{
		INFO("record type: " << order.record_type);
		REQUIRE_FALSE(order.rows.empty());
		for (const auto & row : order.rows)
		{
			REQUIRE_FALSE(row.sub_types.empty());
			for (const auto & sub_type : row.sub_types)
				REQUIRE(sub_type.size() == 4);
		}
	}
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker accepts a correct sequence", "[u]")
{
	REQUIRE(check_sequence("ACTI", { "NAME", "MODL", "FNAM", "SCRI" }).empty());
	REQUIRE(check_sequence("ARMO", { "NAME", "MODL", "AODT", "ITEX", "INDX", "BNAM", "CNAM", "INDX", "BNAM", "ENAM" }).empty());
	REQUIRE(check_sequence("INFO", { "INAM", "PNAM", "NNAM", "DATA", "NAME", "SCVR", "INTV", "SCVR", "FLTV", "BNAM" }).empty());
	REQUIRE(check_sequence("CREA", { "NAME", "MODL", "NPDT", "FLAG", "AIDT", "DODT", "DNAM", "AI_F", "CNDT", "AI_W" }).empty());
	REQUIRE(check_sequence("TES3", { "HEDR", "MAST", "DATA", "MAST", "DATA" }).empty());
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports a misordered sequence", "[u]")
{
	const auto violations = check_sequence("ACTI", { "NAME", "FNAM", "MODL" });
	REQUIRE(violations.size() == 1);
	REQUIRE(violations.front().kind == violation_kind_t::out_of_order);
	REQUIRE(violations.front().position == 2);
	REQUIRE(violations.front().sub_type == "MODL");
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports a split bound group", "[u]")
{
	const auto violations = check_sequence("ARMO", { "NAME", "MODL", "AODT", "ITEX", "INDX", "ENAM", "BNAM" });
	REQUIRE(has_violation(violations, violation_kind_t::split_bound_group));
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports SCVR without a value", "[u]")
{
	const auto last_condition = check_sequence("INFO", { "INAM", "PNAM", "NNAM", "DATA", "SCVR" });
	REQUIRE(has_violation(last_condition, violation_kind_t::condition_without_value));

	const auto before_script = check_sequence("INFO", { "INAM", "PNAM", "NNAM", "DATA", "SCVR", "BNAM" });
	REQUIRE(has_violation(before_script, violation_kind_t::condition_without_value));

	const auto orphan_value = check_sequence("INFO", { "INAM", "PNAM", "NNAM", "DATA", "INTV" });
	REQUIRE(has_violation(orphan_value, violation_kind_t::condition_without_value));
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports DELE that is not last", "[u]")
{
	REQUIRE(check_sequence("LTEX", { "NAME", "INTV", "DATA", "DELE" }).empty());
	REQUIRE(check_sequence("CELL@ref", { "FRMR", "NAME", "DELE" }).empty());
	const auto violations = check_sequence("CELL@ref", { "FRMR", "NAME", "DELE", "DATA" });
	REQUIRE(has_violation(violations, violation_kind_t::delete_not_last));
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports duplicates and one-of conflicts", "[u]")
{
	const auto duplicate = check_sequence("ACTI", { "NAME", "MODL", "MODL" });
	REQUIRE(has_violation(duplicate, violation_kind_t::duplicate_sub_record));

	const auto both_water = check_sequence("CELL", { "NAME", "DATA", "INTV", "WHGT" });
	REQUIRE(has_violation(both_water, violation_kind_t::one_of_conflict));

	const auto both_flags = check_sequence("INFO", { "INAM", "PNAM", "NNAM", "DATA", "QSTN", "QSTF" });
	REQUIRE(has_violation(both_flags, violation_kind_t::duplicate_sub_record));
}

TEST_CASE("sub_record_merge_t::apply_intermediate, order checker reports an unknown record type", "[u]")
{
	const auto violations = check_sequence("ZZZZ", { "NAME" });
	REQUIRE(violations.size() == 1);
	REQUIRE(violations.front().kind == violation_kind_t::unknown_record_type);
}

TEST_CASE("sub_record_merge_t::apply_intermediate, mismatch classification maps type and kind to M ids", "[u]")
{
	const auto classify = [](std::string_view record_type, disagreement_kind_t kind, std::string_view sub_type) {
		return classify_mismatch({ record_type, kind, sub_type });
	};
	REQUIRE(classify("APPA", disagreement_kind_t::relative_order, "AADT") == mismatch_id_t::mismatch_01);
	REQUIRE(classify("CELL@ref", disagreement_kind_t::relative_order, "XSOL") == mismatch_id_t::mismatch_12);
	REQUIRE(classify("CELL@ref", disagreement_kind_t::relative_order, "MVRF") == mismatch_id_t::mismatch_11);
	REQUIRE(classify("TES3", disagreement_kind_t::composition_missing, "") == mismatch_id_t::mismatch_14);
	REQUIRE(classify("LAND", disagreement_kind_t::bound_group_unexpressed, "VNML") == mismatch_id_t::mismatch_15);
	REQUIRE_FALSE(classify("ACTI", disagreement_kind_t::relative_order, "MODL").has_value());
	REQUIRE(mismatch_label(mismatch_id_t::mismatch_01) == "M01");
	REQUIRE(mismatch_label(mismatch_id_t::mismatch_15) == "M15");
}

TEST_CASE("sub_record_schema_t::record_composition, comparison reports only the bound group for a matching composition", "[u]")
{
	const std::vector<record_sub_record_t> composition = {
		{ "NAME", "ID", sub_record_kind_t::single_value },    { "FNAM", "Name", sub_record_kind_t::single_value },
		{ "MODL", "Model", sub_record_kind_t::single_value }, { "INDX", "Index", sub_record_kind_t::repeatable },
		{ "BNAM", "Male", sub_record_kind_t::repeatable },    { "ENAM", "Enchantment", sub_record_kind_t::single_value },
	};
	const auto disagreements = compare_record({ sample_order, composition });
	REQUIRE(disagreements.size() == 1);
	REQUIRE(disagreements.front().kind == disagreement_kind_t::bound_group_unexpressed);
	REQUIRE(disagreements.front().mismatch == mismatch_id_t::mismatch_15);
}

TEST_CASE("sub_record_schema_t::record_composition, comparison reports order, set and repeat differences", "[u]")
{
	const std::vector<record_sub_record_t> composition = {
		{ "NAME", "ID", sub_record_kind_t::single_value },
		{ "MODL", "Model", sub_record_kind_t::single_value },
		{ "FNAM", "Name", sub_record_kind_t::single_value },
		{ "INDX", "Index", sub_record_kind_t::single_value },
		{ "ZZZZ", "Extra", sub_record_kind_t::single_value },
	};
	const auto disagreements = compare_record({ sample_order, composition });
	REQUIRE(has_disagreement(disagreements, disagreement_kind_t::relative_order, "FNAM"));
	REQUIRE(has_disagreement(disagreements, disagreement_kind_t::absent_in_composition, "BNAM"));
	REQUIRE(has_disagreement(disagreements, disagreement_kind_t::absent_in_composition, "ENAM"));
	REQUIRE(has_disagreement(disagreements, disagreement_kind_t::absent_in_table, "ZZZZ"));
	REQUIRE(has_disagreement(disagreements, disagreement_kind_t::repeat_kind, "INDX"));
}

TEST_CASE("sub_record_schema_t::record_composition, comparison reports a record without composition", "[u]")
{
	const std::vector<record_sub_record_t> composition;
	const auto disagreements = compare_record({ sample_order, composition });
	REQUIRE(disagreements.size() == 1);
	REQUIRE(disagreements.front().kind == disagreement_kind_t::composition_missing);
}

TEST_CASE("sub_record_schema_t::record_composition, composition disagreements with M ids", "[u][.order_coverage]")
{
	const auto disagreements = compare_all_records();
	for (const auto & disagreement : disagreements)
		std::cout << describe_disagreement(disagreement) << '\n';

	const auto unclassified = std::count_if(disagreements.begin(), disagreements.end(), [](const disagreement_t & disagreement) {
		return !disagreement.mismatch.has_value();
	});
	std::cout << "disagreements=" << disagreements.size() << ", unclassified=" << unclassified << '\n';
}

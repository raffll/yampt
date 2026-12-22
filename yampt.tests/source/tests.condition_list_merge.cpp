#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/condition_list_merge.hpp>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>

namespace {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;

struct condition_t
{
	std::string text;
	std::string value_sub_type;
	uint32_t value;
};

using condition_list_t = std::vector<condition_t>;
constexpr size_t word_size = 4;

std::string condition_sub_records(const condition_list_t & conditions)
{
	std::string body;
	for (const auto & condition : conditions)
	{
		body += make_sub("SCVR", make_text(condition.text));
		body += make_sub(condition.value_sub_type, little_endian(condition.value, word_size));
	}
	return body;
}

std::string response_head()
{
	return make_sub("INAM", make_text("info_fixture")) + make_sub("NAME", make_text("hello"));
}

std::string response(const condition_list_t & conditions)
{
	return make_record(
	    "INFO", response_head() + condition_sub_records(conditions) + make_sub("BNAM", make_text("result_script")));
}


merge_result_t merge_responses(const std::vector<condition_list_t> & versions)
{
	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_fixture";
	for (const auto & conditions : versions)
		input.version_contents.push_back(response(conditions));
	return sub_record_merge_t::merge(input);
}

condition_list_merge::condition_list_t conditions_of(const condition_list_t & conditions)
{
	return condition_list_merge::collect_conditions(
	    sub_record_merge_t::parse_sub_records(response(conditions)), "INFO");
}

const condition_t base_condition { "condition_first", "INTV", 1 };
const condition_t changed_condition { "condition_first", "INTV", 2 };
const condition_t float_condition { "condition_second", "FLTV", 3 };
} // namespace

TEST_CASE("sub_record_merge_t::merge, conditions changed by an intermediate under an unchanged winner", "[u]")
{
	const auto result = merge_responses({ { base_condition }, { changed_condition }, { base_condition } });
	REQUIRE(result.changed);
	CHECK(result.content == response({ changed_condition }));
}

TEST_CASE("sub_record_merge_t::merge, conditions added by an intermediate are placed before the result script", "[u]")
{
	const auto result = merge_responses({ {}, { base_condition, float_condition }, {} });
	REQUIRE(result.changed);
	CHECK(result.content == response({ base_condition, float_condition }));
}

TEST_CASE("sub_record_merge_t::merge, conditions added by an intermediate are placed before the quest name", "[u]")
{
	const auto quest_name = make_sub("QSTN", std::string(1, '\1'));
	const auto without_conditions = make_record("INFO", response_head() + quest_name);
	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_fixture";
	input.version_contents = { without_conditions,
		                       make_record("INFO", response_head() + condition_sub_records({ base_condition }) + quest_name),
		                       without_conditions };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	CHECK(result.content == input.version_contents[1]);
}

TEST_CASE("sub_record_merge_t::merge, conditions added by an intermediate are appended when nothing follows them", "[u]")
{
	const auto without_conditions = make_record("INFO", response_head());
	const auto with_conditions = make_record("INFO", response_head() + condition_sub_records({ base_condition }));
	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_fixture";
	input.version_contents = { without_conditions, with_conditions, without_conditions };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	CHECK(result.content == with_conditions);
}

TEST_CASE("sub_record_merge_t::merge, conditions removed by an intermediate under an unchanged winner", "[u]")
{
	const auto result = merge_responses({ { base_condition }, {}, { base_condition } });
	REQUIRE(result.changed);
	CHECK(result.content == response({}));
}

TEST_CASE("sub_record_merge_t::merge, conditions changed by the winner take the whole winner list", "[u]")
{
	const auto result = merge_responses({ { base_condition }, { changed_condition }, { base_condition, float_condition } });
	CHECK_FALSE(result.changed);
	CHECK(result.content == response({ base_condition, float_condition }));
}

TEST_CASE("sub_record_merge_t::merge, conditions unchanged by every plugin are not written", "[u]")
{
	const auto result = merge_responses({ { base_condition }, { base_condition }, { base_condition } });
	CHECK_FALSE(result.changed);
}

TEST_CASE("condition_list_merge::select_condition_list, last version that differs from the first wins", "[u]")
{
	const auto base = conditions_of({ base_condition });
	const auto first_change = conditions_of({ changed_condition });
	const auto second_change = conditions_of({ float_condition });
	CHECK(condition_list_merge::select_condition_list({ base, first_change, base }).entries == first_change.entries);
	CHECK(
	    condition_list_merge::select_condition_list({ base, first_change, second_change, base }).entries ==
	    second_change.entries);
	CHECK(condition_list_merge::select_condition_list({ base, base, base }).entries == base.entries);
}

TEST_CASE("condition_list_merge::condition_lists_equal, trailing nulls of the condition text are ignored", "[u]")
{
	const auto plain = conditions_of({ base_condition });
	auto padded = plain;
	padded.entries.front().data += '\0';
	CHECK(condition_list_merge::condition_lists_equal({ plain, padded }));
	CHECK_FALSE(condition_list_merge::condition_lists_equal({ plain, conditions_of({ changed_condition }) }));
}

TEST_CASE("condition_list_merge::collect_conditions, records the position among the other sub-records", "[u]")
{
	const auto list = conditions_of({ base_condition, float_condition });
	CHECK(list.entries.size() == 4);
	CHECK(list.insert_position == 2);
}

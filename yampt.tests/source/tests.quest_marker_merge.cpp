#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>
namespace {
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
std::string response(const std::string & marker)
{
	auto body = make_sub("INAM", make_text("info_fixture")) + make_sub("NAME", make_text("hello")) +
	            make_sub("BNAM", make_text("result_script"));
	if (!marker.empty())
		body += make_sub(marker, std::string(1, '\1'));
	return make_record("INFO", body);
}
merge_result_t merge_responses(const std::vector<std::string> & markers)
{
	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_fixture";
	for (const auto & marker : markers)
		input.version_contents.push_back(response(marker));
	return sub_record_merge_t::merge(input);
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, quest marker of the winner replaces an intermediate marker", "[u]")
{
	const auto result = merge_responses({ "", "QSTF", "QSTN" });
	CHECK(result.content == response("QSTN"));
}
TEST_CASE("sub_record_merge_t::merge, quest marker changed by an intermediate under an unchanged winner", "[u]")
{
	const auto result = merge_responses({ "QSTN", "QSTF", "QSTN" });
	REQUIRE(result.changed);
	CHECK(result.content == response("QSTF"));
}
TEST_CASE("sub_record_merge_t::merge, quest marker removed by the winner stays removed", "[u]")
{
	const auto result = merge_responses({ "QSTN", "QSTR", "" });
	CHECK(result.content == response(""));
}
TEST_CASE("sub_record_merge_t::merge, quest marker removed by an intermediate under an unchanged winner", "[u]")
{
	const auto result = merge_responses({ "QSTF", "", "QSTF" });
	REQUIRE(result.changed);
	CHECK(result.content == response(""));
}
TEST_CASE("sub_record_merge_t::merge, quest marker added by an intermediate is placed after the result script", "[u]")
{
	const auto result = merge_responses({ "", "QSTR", "" });
	REQUIRE(result.changed);
	CHECK(result.content == response("QSTR"));
}
TEST_CASE("sub_record_merge_t::merge, latest of two intermediate quest markers wins", "[u]")
{
	const auto result = merge_responses({ "", "QSTN", "QSTF", "" });
	REQUIRE(result.changed);
	CHECK(result.content == response("QSTF"));
}

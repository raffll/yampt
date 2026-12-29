#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/record_header_flags.hpp>
#include <scanner/leveled_list_merge.hpp>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>
namespace {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
constexpr uint32_t deleted_bit = 0x20;
constexpr uint32_t ignored_bit = 0x1000;
std::string item(const std::string & name, uint32_t flags = 0)
{
	return make_record("MISC", make_sub("NAME", make_text("misc_fixture")) + make_sub("FNAM", make_text(name)), flags);
}
uint32_t merged_flags(const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = "MISC";
	input.record_id = "misc_fixture";
	input.version_contents = versions;
	return record_header_flags::read_flags(sub_record_merge_t::merge(input).content);
}
std::string leveled(const std::vector<std::string> & items, uint32_t flags = 0)
{
	auto body = make_sub("NAME", make_text("list_fixture")) + make_sub("DATA", little_endian(0, 4)) +
	            make_sub("NNAM", std::string(1, '\0')) + make_sub("INDX", little_endian(static_cast<uint32_t>(items.size()), 4));
	for (const auto & name : items)
		body += make_sub("INAM", make_text(name)) + make_sub("INTV", little_endian(1, 2));
	return make_record("LEVI", body, flags);
}
} // namespace
TEST_CASE("record_header_flags::merge_flags, intermediate does not set a bit outside persistent and blocked", "[u]")
{
	const auto base = item("one");
	CHECK(record_header_flags::merge_flags({ base, item("one", 0x1), base }) == 0);
	CHECK(record_header_flags::merge_flags({ base, item("one", deleted_bit), base }) == 0);
	CHECK(record_header_flags::merge_flags({ base, item("one", ignored_bit), base }) == 0);
}
TEST_CASE("sub_record_merge_t::merge, ignored flag of an intermediate is dropped when the winner changes the record", "[u]")
{
	CHECK(merged_flags({ item("one"), item("one", ignored_bit), item("two") }) == 0);
}
TEST_CASE("sub_record_merge_t::merge, deleted header flag of an intermediate is dropped when the winner changes the record", "[u]")
{
	CHECK(merged_flags({ item("one"), item("one", deleted_bit), item("two") }) == 0);
}
TEST_CASE("sub_record_merge_t::merge, ignored flag of the latest changer is kept", "[u]")
{
	CHECK(merged_flags({ item("one"), item("one", ignored_bit), item("one") }) == ignored_bit);
}
TEST_CASE("sub_record_merge_t::merge, ignored flag cleared by the latest changer stays cleared", "[u]")
{
	CHECK(merged_flags({ item("one", ignored_bit), item("two"), item("one", ignored_bit) }) == 0);
}
TEST_CASE("sub_record_merge_t::merge, unknown header bit of an intermediate is not merged", "[u]")
{
	CHECK(merged_flags({ item("one"), item("one", 0x1), item("two") }) == 0);
}
TEST_CASE("sub_record_merge_t::merge, persistent flag of an intermediate is still merged", "[u]")
{
	CHECK(merged_flags({ item("one"), item("one", record_header_flags::persistent), item("two") }) ==
	      record_header_flags::persistent);
}
TEST_CASE("leveled_list_merge_t::merge, ignored flag of an intermediate is dropped when the winner changes the list", "[u]")
{
	merge_input_t input;
	input.rec_type = "LEVI";
	input.record_id = "list_fixture";
	input.version_contents = { leveled({ "a" }), leveled({ "a" }, ignored_bit), leveled({ "a", "b" }) };
	const auto result = leveled_list_merge_t::merge(input);
	CHECK(record_header_flags::read_flags(result.content) == 0);
}

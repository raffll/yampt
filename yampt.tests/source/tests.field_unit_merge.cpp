#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/sub_record_merge.hpp>
#include <cstring>
#include <string>
#include <vector>
namespace {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
constexpr size_t word_size = 4;
std::string with_word(std::string data, size_t offset, uint32_t value)
{
	data.replace(offset, word_size, little_endian(value, word_size));
	return data;
}
std::string with_byte(std::string data, size_t offset, uint8_t value)
{
	data[offset] = static_cast<char>(value);
	return data;
}
std::string record(const std::string & type, const std::string & sub_type, const std::string & data)
{
	return make_record(type, make_sub("NAME", make_text("fixture")) + make_sub(sub_type, data));
}
std::string merged_data(const std::string & type, const std::string & sub_type, const std::vector<std::string> & datas)
{
	merge_input_t input;
	input.rec_type = type;
	input.record_id = "fixture";
	for (const auto & data : datas)
		input.version_contents.push_back(record(type, sub_type, data));
	const auto result = sub_record_merge_t::merge(input);
	for (const auto & entry : sub_record_merge_t::parse_sub_records(result.content))
	{
		if (entry.type == sub_type)
			return entry.data;
	}
	return {};
}
} // namespace
TEST_CASE("sub_record_merge_t::merge_fields_three_way, ingredient effect slot merges as one unit", "[u]")
{
	const auto base = with_word(with_word(std::string(56, '\0'), 8, 10), 24, 5);
	const auto intermediate = with_word(base, 8, 11);
	const auto winner = with_word(base, 24, 7);
	CHECK(merged_data("INGR", "IRDT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, ingredient effect slots changed by different versions both stand", "[u]")
{
	const auto base = std::string(56, '\0');
	const auto intermediate = with_word(base, 8, 11);
	const auto winner = with_word(base, 12, 7);
	CHECK(merged_data("INGR", "IRDT", { base, intermediate, winner }) == with_word(winner, 8, 11));
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, class major skills merge as one set", "[u]")
{
	auto base = std::string(60, '\0');
	const size_t majors[] = { 16, 24, 32, 40, 48 };
	for (size_t i = 0; i < 5; ++i)
		base = with_word(base, majors[i], static_cast<uint32_t>(i));
	const auto intermediate = with_word(base, majors[0], 5);
	const auto winner = with_word(base, majors[1], 5);
	CHECK(merged_data("CLAS", "CLDT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, class minor skills and major skills merge separately", "[u]")
{
	const auto base = std::string(60, '\0');
	const auto intermediate = with_word(base, 16, 6);
	const auto winner = with_word(base, 12, 7);
	CHECK(merged_data("CLAS", "CLDT", { base, intermediate, winner }) == with_word(winner, 16, 6));
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, race skill bonus pair merges as one unit", "[u]")
{
	const auto base = with_word(with_word(std::string(140, '\0'), 0, 3), 4, 5);
	const auto intermediate = with_word(base, 0, 4);
	const auto winner = with_word(base, 4, 10);
	CHECK(merged_data("RACE", "RADT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, region color merges as one unit", "[u]")
{
	const std::string base("\x0a\x14\x1e\x00", 4);
	CHECK(merged_data("REGN", "CNAM", { base, with_byte(base, 0, 200), with_byte(base, 1, 201) }) == with_byte(base, 1, 201));
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, light color merges as one unit", "[u]")
{
	const auto base = std::string(24, '\0');
	const auto intermediate = with_byte(base, 16, 200);
	const auto winner = with_byte(with_byte(base, 17, 201), 0, 1);
	CHECK(merged_data("LIGH", "LHDT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, magic effect color merges as one unit", "[u]")
{
	const auto base = std::string(36, '\0');
	const auto intermediate = with_word(base, 12, 200);
	const auto winner = with_word(base, 16, 201);
	CHECK(merged_data("MGEF", "MEDT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, faction rank requirement merges as one unit", "[u]")
{
	const auto base = with_word(with_word(std::string(240, '\0'), 8, 10), 12, 10);
	const auto intermediate = with_word(base, 8, 20);
	const auto winner = with_word(base, 12, 30);
	CHECK(merged_data("FACT", "FADT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, faction ranks changed by different versions both stand", "[u]")
{
	const auto base = std::string(240, '\0');
	const auto intermediate = with_word(base, 8, 20);
	const auto winner = with_word(base, 28, 30);
	CHECK(merged_data("FACT", "FADT", { base, intermediate, winner }) == with_word(winner, 8, 20));
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, region weather chances merge as one unit", "[u]")
{
	const std::string base("\x0a\x0a\x0a\x0a\x0a\x0a\x0a\x1e", 8);
	const auto intermediate = with_byte(with_byte(base, 0, 20), 1, 0);
	const auto winner = with_byte(with_byte(base, 1, 20), 2, 0);
	CHECK(merged_data("REGN", "WEAT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, region weather of ten chances merges as one unit", "[u]")
{
	const std::string base("\x0a\x0a\x0a\x0a\x0a\x0a\x0a\x0a\x0a\x0a", 10);
	const auto intermediate = with_byte(with_byte(base, 8, 20), 0, 0);
	const auto winner = with_byte(with_byte(base, 9, 20), 1, 0);
	CHECK(merged_data("REGN", "WEAT", { base, intermediate, winner }) == winner);
}
TEST_CASE("sub_record_merge_t::merge_fields_three_way, region weather changed by an intermediate under an unchanged winner", "[u]")
{
	const std::string base("\x0a\x0a\x0a\x0a\x0a\x0a\x0a\x1e", 8);
	const auto intermediate = with_byte(with_byte(base, 0, 20), 1, 0);
	CHECK(merged_data("REGN", "WEAT", { base, intermediate, base }) == intermediate);
}

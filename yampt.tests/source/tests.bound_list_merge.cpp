#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>
namespace {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
using subs_t = std::vector<std::string>;
constexpr size_t word_size = 4;
constexpr size_t sound_name_size = 32;
std::string with_name(const std::string & type, const subs_t & subs)
{
	std::string body = make_sub("NAME", make_text("fixture"));
	for (const auto & sub : subs)
		body += sub;
	return make_record(type, body);
}
merge_result_t merge_versions(const std::string & type, const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = type;
	input.record_id = "fixture";
	input.version_contents = versions;
	return sub_record_merge_t::merge(input);
}
std::string sound(const std::string & name, char chance)
{
	std::string data = name;
	data.resize(sound_name_size, '\0');
	return make_sub("SNAM", data + std::string(1, chance));
}
std::string travel(uint32_t x)
{
	return make_sub("AI_T", little_endian(x, word_size) + std::string(12, '\0'));
}
std::string escort(char fill)
{
	return make_sub("AI_E", std::string(48, fill));
}
std::string package_cell(const std::string & name)
{
	return make_sub("CNDT", make_text(name));
}
std::string door(uint32_t x, uint32_t y = 0)
{
	return make_sub("DODT", little_endian(x, word_size) + little_endian(y, word_size) + std::string(16, '\0'));
}
std::string door_cell(const std::string & name)
{
	return make_sub("DNAM", make_text(name));
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, region sound removed by an intermediate is not duplicated", "[u]")
{
	const auto base = with_name("REGN", { sound("sound_a", 10), sound("sound_b", 20), sound("sound_c", 30) });
	const auto without_b = with_name("REGN", { sound("sound_a", 10), sound("sound_c", 30) });
	const auto winner = with_name("REGN", { sound("sound_a", 10), sound("sound_b", 20), sound("sound_c", 40) });
	const auto result = merge_versions("REGN", { base, without_b, winner });
	REQUIRE(result.changed);
	CHECK(result.content == with_name("REGN", { sound("sound_a", 10), sound("sound_c", 40) }));
}
TEST_CASE("sub_record_merge_t::merge, region sound added by an intermediate keeps its own chance", "[u]")
{
	const auto base = with_name("REGN", { sound("sound_a", 10), sound("sound_c", 30) });
	const auto with_b = with_name("REGN", { sound("sound_a", 10), sound("sound_b", 20), sound("sound_c", 30) });
	const auto winner = with_name("REGN", { sound("sound_a", 10), sound("sound_c", 40) });
	const auto result = merge_versions("REGN", { base, with_b, winner });
	REQUIRE(result.changed);
	CHECK(result.content == with_name("REGN", { sound("sound_a", 10), sound("sound_c", 40), sound("sound_b", 20) }));
}
TEST_CASE("sub_record_merge_t::merge, AI packages come whole from the winner that changed them", "[u]")
{
	const auto base = with_name("NPC_", { escort('\1'), package_cell("cell_one") });
	const auto inserted = with_name("NPC_", { travel(2), escort('\1'), package_cell("cell_one") });
	const auto winner = with_name("NPC_", { escort('\1'), package_cell("cell_one_b") });
	const auto result = merge_versions("NPC_", { base, inserted, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, AI packages inserted by an intermediate keep their cells", "[u]")
{
	const auto base = with_name("NPC_", { escort('\1'), package_cell("cell_one") });
	const auto inserted = with_name("NPC_", { escort('\2'), package_cell("cell_two"), escort('\1'), package_cell("cell_one") });
	const auto result = merge_versions("NPC_", { base, inserted, base });
	REQUIRE(result.changed);
	CHECK(result.content == inserted);
}
TEST_CASE("sub_record_merge_t::merge, creature AI packages come whole from the last changer", "[u]")
{
	const auto base = with_name("CREA", { travel(1) });
	const auto first = with_name("CREA", { travel(1), travel(2) });
	const auto second = with_name("CREA", { travel(3) });
	const auto result = merge_versions("CREA", { base, first, second, base });
	REQUIRE(result.changed);
	CHECK(result.content == second);
}
TEST_CASE("sub_record_merge_t::merge, travel destination inserted by an intermediate keeps its cell", "[u]")
{
	const auto base = with_name("NPC_", { door(1), door(2), door_cell("cell_two") });
	const auto inserted = with_name("NPC_", { door(0), door_cell("cell_zero"), door(1), door(2), door_cell("cell_two") });
	const auto result = merge_versions("NPC_", { base, inserted, base });
	REQUIRE(result.changed);
	CHECK(result.content == inserted);
}
TEST_CASE("sub_record_merge_t::merge, travel destination changed in two fields comes whole from the winner", "[u]")
{
	const auto base = with_name("NPC_", { door(1, 1) });
	const auto intermediate = with_name("NPC_", { door(5, 1) });
	const auto winner = with_name("NPC_", { door(1, 7) });
	const auto result = merge_versions("NPC_", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, travel destinations added by an intermediate go after the AI data", "[u]")
{
	const auto ai_data = make_sub("AIDT", std::string(12, '\0'));
	const auto base = with_name("NPC_", { ai_data, travel(1) });
	const auto with_door = with_name("NPC_", { ai_data, door(1), door_cell("cell_one"), travel(1) });
	const auto result = merge_versions("NPC_", { base, with_door, base });
	REQUIRE(result.changed);
	CHECK(result.content == with_door);
}

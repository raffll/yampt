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
constexpr size_t word_size = 4;
constexpr uint32_t female_bit = 0x1;
constexpr uint32_t essential_bit = 0x2;
struct look_t
{
	std::string race;
	std::string head;
	std::string hair;
	uint32_t flags;
};
std::string npc(const look_t & look)
{
	return make_record("NPC_",
	                   make_sub("NAME", make_text("fixture")) + make_sub("RNAM", make_text(look.race)) +
	                       make_sub("BNAM", make_text(look.head)) + make_sub("KNAM", make_text(look.hair)) +
	                       make_sub("FLAG", little_endian(look.flags, word_size)));
}
merge_result_t merge_versions(const std::string & type, const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = type;
	input.record_id = "fixture";
	input.version_contents = versions;
	return sub_record_merge_t::merge(input);
}
std::string effect(uint32_t magnitude)
{
	return make_sub("ENAM", std::string(12, '\0') + little_endian(1, word_size) + little_endian(magnitude, word_size) +
	                            little_endian(magnitude, word_size));
}
std::string with_cost(const std::string & type, const std::string & data_sub_type, uint32_t cost, const std::vector<uint32_t> & magnitudes)
{
	const size_t data_size = data_sub_type == "ENDT" ? 16 : 12;
	std::string data(data_size, '\0');
	data.replace(4, word_size, little_endian(cost, word_size));
	std::string body = make_sub("NAME", make_text("fixture")) + make_sub(data_sub_type, data);
	for (const auto magnitude : magnitudes)
		body += effect(magnitude);
	return make_record(type, body);
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, NPC race, head and hair come together from the last changer", "[u]")
{
	const auto base = npc({ "Dark Elf", "b_n_dark elf_m_head_01", "b_n_dark elf_m_hair01", 0 });
	const auto intermediate = npc({ "Nord", "b_n_nord_m_head_01", "b_n_nord_m_hair01", 0 });
	const auto winner = npc({ "Dark Elf", "b_n_dark elf_m_head_02", "b_n_dark elf_m_hair01", 0 });
	const auto result = merge_versions("NPC_", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, NPC female flag comes with the race and head of the last changer", "[u]")
{
	const auto base = npc({ "Dark Elf", "b_n_dark elf_m_head_01", "hair", 0 });
	const auto intermediate = npc({ "Dark Elf", "b_n_dark elf_f_head_01", "hair", female_bit });
	const auto winner = npc({ "Nord", "b_n_nord_m_head_01", "hair", 0 });
	const auto result = merge_versions("NPC_", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, NPC appearance from an intermediate under an unchanged winner", "[u]")
{
	const auto base = npc({ "Dark Elf", "b_n_dark elf_m_head_01", "hair", 0 });
	const auto intermediate = npc({ "Nord", "b_n_nord_f_head_01", "nord_hair", female_bit });
	const auto result = merge_versions("NPC_", { base, intermediate, base });
	REQUIRE(result.changed);
	CHECK(result.content == intermediate);
}
TEST_CASE("sub_record_merge_t::merge, NPC flag bits outside the appearance still merge per bit", "[u]")
{
	const auto base = npc({ "Dark Elf", "head_01", "hair", 0 });
	const auto intermediate = npc({ "Dark Elf", "head_01", "hair", essential_bit });
	const auto winner = npc({ "Nord", "nord_head", "nord_hair", 0 });
	const auto result = merge_versions("NPC_", { base, intermediate, winner });
	REQUIRE(result.changed);
	CHECK(result.content == npc({ "Nord", "nord_head", "nord_hair", essential_bit }));
}
TEST_CASE("sub_record_merge_t::merge, spell cost comes with the effect list of the winner", "[u]")
{
	const auto base = with_cost("SPEL", "SPDT", 5, { 5 });
	const auto intermediate = with_cost("SPEL", "SPDT", 15, { 5, 10 });
	const auto winner = with_cost("SPEL", "SPDT", 5, { 7 });
	const auto result = merge_versions("SPEL", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, enchantment cost comes with the effect list of the winner", "[u]")
{
	const auto base = with_cost("ENCH", "ENDT", 5, { 5 });
	const auto intermediate = with_cost("ENCH", "ENDT", 15, { 5, 10 });
	const auto winner = with_cost("ENCH", "ENDT", 5, { 7 });
	const auto result = merge_versions("ENCH", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, potion value comes with the effect list of the winner", "[u]")
{
	const auto base = with_cost("ALCH", "ALDT", 5, { 5 });
	const auto intermediate = with_cost("ALCH", "ALDT", 15, { 5, 10 });
	const auto winner = with_cost("ALCH", "ALDT", 5, { 7 });
	const auto result = merge_versions("ALCH", { base, intermediate, winner });
	CHECK_FALSE(result.changed);
	CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, spell cost comes with the effect list of an intermediate", "[u]")
{
	const auto base = with_cost("SPEL", "SPDT", 5, { 5 });
	const auto intermediate = with_cost("SPEL", "SPDT", 15, { 5, 10 });
	const auto winner = with_cost("SPEL", "SPDT", 8, { 5 });
	const auto result = merge_versions("SPEL", { base, intermediate, winner });
	REQUIRE(result.changed);
	CHECK(result.content == intermediate);
}
TEST_CASE("sub_record_merge_t::merge, spell cost alone merges as a field when no version changes the effects", "[u]")
{
	const auto base = with_cost("SPEL", "SPDT", 5, { 5 });
	const auto intermediate = with_cost("SPEL", "SPDT", 15, { 5 });
	const auto result = merge_versions("SPEL", { base, intermediate, base });
	REQUIRE(result.changed);
	CHECK(result.content == intermediate);
}

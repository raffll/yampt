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
constexpr size_t wander_size = 14;
constexpr size_t follow_size = 48;
std::string joined(const subs_t & subs)
{
	std::string body = make_sub("NAME", make_text("npc_fixture"));
	for (const auto & sub : subs)
		body += sub;
	return body;
}
std::string npc(const subs_t & subs)
{
	return make_record("NPC_", joined(subs));
}
std::string creature(const subs_t & subs)
{
	return make_record("CREA", joined(subs));
}
merge_result_t merge_versions(const std::string & type, const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = type;
	input.record_id = "npc_fixture";
	input.version_contents = versions;
	return sub_record_merge_t::merge(input);
}
std::string wander(char fill)
{
	return make_sub("AI_W", std::string(wander_size, fill));
}
std::string travel(uint32_t x)
{
	return make_sub("AI_T", little_endian(x, word_size) + std::string(12, '\0'));
}
std::string follow(char fill)
{
	return make_sub("AI_F", std::string(follow_size, fill));
}
std::string package_cell(const std::string & name)
{
	return make_sub("CNDT", make_text(name));
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, travel package kept before a wander added after it", "[u]")
{
	const auto base = npc({ travel(1) });
	const auto with_wander = npc({ travel(1), wander('\1') });
	const auto result = merge_versions("NPC_", { base, with_wander, base });
	REQUIRE(result.changed);
	CHECK(result.content == with_wander);
}
TEST_CASE("sub_record_merge_t::merge, package order is kept when a wander is added after a travel", "[u]")
{
	const auto base = npc({ wander('\1'), travel(1) });
	const auto with_wander = npc({ wander('\1'), travel(1), wander('\2') });
	const auto result = merge_versions("NPC_", { base, with_wander, base });
	REQUIRE(result.changed);
	CHECK(result.content == with_wander);
}
TEST_CASE("sub_record_merge_t::merge, creature package order is kept when a travel is added after a wander", "[u]")
{
	const auto base = creature({ travel(1), wander('\1') });
	const auto with_travel = creature({ travel(1), wander('\1'), travel(2) });
	const auto result = merge_versions("CREA", { base, with_travel, base });
	REQUIRE(result.changed);
	CHECK(result.content == with_travel);
}
TEST_CASE("sub_record_merge_t::merge, follow package with its cell is added after the packages", "[u]")
{
	const auto base = npc({ wander('\1'), travel(1) });
	const auto with_follow = npc({ wander('\1'), travel(1), follow('\3'), package_cell("cell_one") });
	const auto result = merge_versions("NPC_", { base, with_follow, base });
	REQUIRE(result.changed);
	CHECK(result.content == with_follow);
}

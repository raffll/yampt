#include "merge_matrix/merge_matrix_list_support.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>

namespace {
using effect_list_t = std::vector<std::string>;
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_record;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;

std::string effect(uint16_t effect_id, uint32_t magnitude_minimum = 0)
{
	std::string effect_slot = little_endian(effect_id, 2);
	effect_slot.resize(enam_layout::magnitude_min_offset, '\0');
	effect_slot += little_endian(magnitude_minimum, 4);
	effect_slot.resize(enam_layout::slot_size, '\0');
	return effect_slot;
}

std::string spell(const effect_list_t & effects)
{
	std::string body = make_sub("NAME", make_text("spell_fixture"));
	for (const auto & effect_slot : effects)
		body += make_sub("ENAM", effect_slot);
	return make_record("SPEL", body);
}

merge_result_t merge_spells(const std::vector<effect_list_t> & versions)
{
	merge_input_t input;
	input.rec_type = "SPEL";
	input.record_id = "spell_fixture";
	for (const auto & effects : versions)
		input.version_contents.push_back(spell(effects));
	return sub_record_merge_t::merge(input);
}

effect_list_t effects_of(const std::string & content)
{
	return sub_record_merge_t::collect_enam_data(sub_record_merge_t::parse_sub_records(content));
}

} // namespace

TEST_CASE("sub_record_merge_t::merge, effect list shifted by a middle removal keeps the intermediate list", "[u]")
{
	const auto effect_a = effect(1);
	const auto effect_b = effect(2);
	const auto effect_c = effect(3);
	const auto result = merge_spells({ { effect_a, effect_b, effect_c }, { effect_a, effect_c }, { effect_a, effect_b, effect_c } });
	REQUIRE(result.changed);
	CHECK(effects_of(result.content) == effect_list_t { effect_a, effect_c });
}

TEST_CASE("sub_record_merge_t::merge, effect list removal by a lower plugin loses to a later changed effect", "[u]")
{
	const auto effect_a = effect(1);
	const auto effect_b = effect(2);
	const auto effect_c = effect(3);
	const auto changed_b = effect(2, 7);
	const auto result = merge_spells({ { effect_a, effect_b, effect_c }, { effect_a, effect_c }, { effect_a, changed_b, effect_c } });
	CHECK_FALSE(result.changed);
	CHECK(effects_of(result.content) == effect_list_t { effect_a, changed_b, effect_c });
}

TEST_CASE("sub_record_merge_t::merge, effect list changed by the winner takes the winner list", "[u]")
{
	const auto effect_a = effect(1);
	const auto result = merge_spells({ { effect_a, effect(2) }, { effect_a, effect(2, 5) }, { effect_a, effect(2, 9) } });
	CHECK_FALSE(result.changed);
	CHECK(effects_of(result.content) == effect_list_t { effect_a, effect(2, 9) });
}

TEST_CASE("sub_record_merge_t::merge, effect list added by an intermediate under an unchanged winner", "[u]")
{
	const auto effect_a = effect(1);
	const auto effect_b = effect(2);
	const auto result = merge_spells({ { effect_a }, { effect_a, effect_b }, { effect_a } });
	REQUIRE(result.changed);
	CHECK(effects_of(result.content) == effect_list_t { effect_a, effect_b });
}

TEST_CASE("sub_record_merge_t::merge, effect lists from two plugins are not combined", "[u]")
{
	const auto effect_a = effect(1);
	const auto result = merge_spells({ { effect_a }, { effect_a, effect(2) }, { effect_a, effect(3) } });
	CHECK_FALSE(result.changed);
	CHECK(effects_of(result.content) == effect_list_t { effect_a, effect(3) });
}

TEST_CASE("sub_record_merge_t::merge, effect list unchanged by every plugin is not written", "[u]")
{
	const auto effect_a = effect(1);
	const auto result = merge_spells({ { effect_a, effect(2) }, { effect_a, effect(2) }, { effect_a, effect(2) } });
	CHECK_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::select_effect_list, last version that differs from the first wins", "[u]")
{
	const effect_list_t base { effect(1), effect(2) };
	const effect_list_t first_change { effect(1) };
	const effect_list_t second_change { effect(2) };
	CHECK(sub_record_merge_t::select_effect_list({ base, first_change, base }) == first_change);
	CHECK(sub_record_merge_t::select_effect_list({ base, first_change, second_change, base }) == second_change);
	CHECK(sub_record_merge_t::select_effect_list({ base, base, base }) == base);
}

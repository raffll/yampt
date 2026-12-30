#include "record_behavior.hpp"
#include "../decoder/sub_record_schema.hpp"
#include <cstring>
#include <iterator>
#include <map>
#include <set>

using enum sub_rule_flag_t;

static constexpr sub_record_rule_t cell_wildcard = { "*", 0, skip_non_existent };

static constexpr sub_record_rule_t cell_sub_rules[] = {
	{ "NAM0", 0, skip_emit },
	{ "INTV", 0, carry_over, "water" },
	{ "WHGT", 0, carry_over, "water" },
	{ "AMBI", 0, carry_over, "AMBI" },
	{ "RGNN", 0, carry_over, "RGNN" },
	{ "NAM5", 0, carry_over, "NAM5" },
	{ "MVRF", 0, merge_boundary },
	{ "FRMR", 0, merge_boundary },
};

static constexpr frmr_group_merge_rule_t cell_frmr_group_merge = { "FRMR", "ANAM" };

static constexpr sub_record_rule_t ltex_sub_rules[] = {
	{ "INTV", 0, skip_merge },
};

static constexpr field_pair_rule_t crea_npdt_attack_pairs[] = {
	{ 68, 72, 4 },
	{ 76, 80, 4 },
	{ 84, 88, 4 },
};

static constexpr paired_merge_rule_t crea_paired_rules[] = {
	{ "NPDT", 96, crea_npdt_attack_pairs, 3 },
};

static constexpr field_pair_rule_t weap_wpdt_damage_pairs[] = {
	{ 22, 23, 1 },
	{ 24, 25, 1 },
	{ 26, 27, 1 },
};

static constexpr paired_merge_rule_t weap_paired_rules[] = {
	{ "WPDT", 32, weap_wpdt_damage_pairs, 3 },
};

static constexpr field_pair_rule_t enam_magnitude_pairs[] = {
	{ 16, 20, 4 },
};

static constexpr paired_merge_rule_t enam_paired_rules[] = {
	{ "ENAM", 24, enam_magnitude_pairs, 1 },
};

static constexpr sub_record_rule_t npc_sub_rules[] = {
	{ "NPDT", 52, skip_if_size_differs | element_wise_merge },
	{ "NPDT", 12, skip_if_size_differs | element_wise_merge },
	{ "AIDT", 12, element_wise_merge },
	{ "FLAG", 4, element_wise_merge },
};

static constexpr size_linked_bit_rule_t npc_autocalc_rule = { "NPDT", 12, 52, "FLAG", 0x10 };
// Race, head, hair and the Female bit describe one look: they come together from the last version that changed any.
static constexpr const char * npc_appearance_sub_types[] = { "RNAM", "BNAM", "KNAM" };
static constexpr coupled_unit_t npc_appearance_unit = { npc_appearance_sub_types, std::size(npc_appearance_sub_types), "FLAG", 0x1 };
static constexpr effect_cost_field_t spel_cost_field = { "SPDT", 4, 4 };
static constexpr effect_cost_field_t ench_cost_field = { "ENDT", 4, 4 };
static constexpr effect_cost_field_t alch_value_field = { "ALDT", 4, 4 };

static constexpr const char * ai_package_sub_types[] = { "AI_W", "AI_T", "AI_F", "AI_E", "AI_A", "CNDT" };
static constexpr const char * travel_destination_sub_types[] = { "DODT", "DNAM" };
// AI packages (priority order, each AI_E/AI_F with its CNDT) and travel destinations (DODT with its optional DNAM)
// have no stable key: each list is taken whole from the last version that changed it.
static constexpr whole_list_group_t actor_whole_list_groups[] = {
	{ ai_package_sub_types, std::size(ai_package_sub_types) },
	{ travel_destination_sub_types, std::size(travel_destination_sub_types) },
};
static constexpr keyed_list_spec_t regn_sound_keyed_list_spec[] = {
	{ "SNAM", 0, sound_chance_layout::name_length, sound_chance_layout::record_size, true },
};
static constexpr sub_record_rule_t crea_sub_rules[] = {
	{ "NPDT", 96, element_wise_merge },
	{ "AIDT", 12, element_wise_merge },
	{ "FLAG", 4, element_wise_merge },
};

static constexpr sub_record_rule_t cont_sub_rules[] = {
	{ "FLAG", 4, element_wise_merge },
};

static constexpr sub_record_rule_t levi_sub_rules[] = {
	{ "DATA", 4, element_wise_merge },
};

static constexpr sub_record_rule_t weap_sub_rules[] = {
	{ "WPDT", 32, element_wise_merge },
};

static constexpr sub_record_rule_t armo_sub_rules[] = {
	{ "AODT", 24, element_wise_merge },
};

static constexpr sub_record_rule_t fact_sub_rules[] = {
	{ "FADT", 240, element_wise_merge },
};

static constexpr const char * fact_keyed_list_sub_types[] = { "ANAM", "INTV" };

static constexpr reaction_pair_t fact_reaction_pair = { "ANAM", "INTV" };

static constexpr keyed_list_spec_t npco_keyed_list_spec[] = {
	{ "NPCO", npco_layout::item_id_offset, npco_layout::item_id_length, npco_layout::record_size, true },
};

static constexpr keyed_list_spec_t npcs_keyed_list_spec[] = {
	{ "NPCS", 0, 0, 0 },
};

static constexpr keyed_list_spec_t inventory_and_spell_keyed_list_specs[] = {
	{ "NPCO", npco_layout::item_id_offset, npco_layout::item_id_length, npco_layout::record_size, true },
	{ "NPCS", 0, 0, 0 },
};

static constexpr const char * armor_part_sub_types[] = { "BNAM", "CNAM" };

static constexpr sub_record_rule_t race_sub_rules[] = {
	{ "RADT", 140, element_wise_merge },
};

static constexpr const char * info_condition_list_sub_types[] = { "SCVR", "INTV", "FLTV" };

static constexpr sub_record_rule_t info_sub_rules[] = {
	{ "PNAM", 0, skip_merge },
	{ "NNAM", 0, skip_merge },
	// Conditions are one unit resolved by the condition list phase, not per sub-record.
	{ "SCVR", 0, skip_merge },
	{ "INTV", 0, skip_merge },
	{ "FLTV", 0, skip_merge },
	// The quest marker is one choice resolved by the single choice phase, not per sub-record.
	{ "QSTN", 0, skip_merge },
	{ "QSTF", 0, skip_merge },
	{ "QSTR", 0, skip_merge },
};
static constexpr const char * info_quest_marker_sub_types[] = { "QSTN", "QSTF", "QSTR" };

static constexpr sub_record_rule_t generic_sub_rules[] = {
	{ "AIDT", 12, element_wise_merge },
};

static constexpr record_behavior_t behavior_table[] = {
	{ .record_type = "CELL",
	  .decode_mode = decode_mode_t::cell,
	  .copy_strategy = copy_strategy_t::header_and_selected_group,
	  .sub_rules = cell_sub_rules,
	  .sub_rule_count = std::size(cell_sub_rules),
	  .wildcard_rule = &cell_wildcard,
	  .frmr_group_merge_rule = &cell_frmr_group_merge },
	{ .record_type = "LEVI",
	  .decode_mode = decode_mode_t::leveled,
	  .sub_rules = levi_sub_rules,
	  .sub_rule_count = 1,
	  .leveled_item_sub_type = "INAM",
	  .leveled_level_sub_type = "INTV" },
	{ .record_type = "LEVC",
	  .decode_mode = decode_mode_t::leveled,
	  .sub_rules = levi_sub_rules,
	  .sub_rule_count = 1,
	  .leveled_item_sub_type = "CNAM",
	  .leveled_level_sub_type = "INTV" },
	{ .record_type = "FACT",
	  .decode_mode = decode_mode_t::faction,
	  .sub_rules = fact_sub_rules,
	  .sub_rule_count = 1,
	  .keyed_list_sub_types = fact_keyed_list_sub_types,
	  .keyed_list_sub_type_count = 2,
	  .reaction_pair = &fact_reaction_pair },
	{ .record_type = "CONT",
	  .decode_mode = decode_mode_t::container,
	  .sub_rules = cont_sub_rules,
	  .sub_rule_count = 1,
	  .keyed_list_specs = npco_keyed_list_spec,
	  .keyed_list_spec_count = 1 },
	{ .record_type = "BSGN", .decode_mode = decode_mode_t::container },
	{ .record_type = "RACE",
	  .decode_mode = decode_mode_t::container,
	  .sub_rules = race_sub_rules,
	  .sub_rule_count = 1,
	  .keyed_list_specs = npcs_keyed_list_spec,
	  .keyed_list_spec_count = 1 },
	{ .record_type = "NPC_",
	  .decode_mode = decode_mode_t::container,
	  .sub_rules = npc_sub_rules,
	  .sub_rule_count = 4,
	  .keyed_list_specs = inventory_and_spell_keyed_list_specs,
	  .keyed_list_spec_count = 2,
	  .whole_list_groups = actor_whole_list_groups,
	  .whole_list_group_count = std::size(actor_whole_list_groups),
	  .size_linked_bit_rule = &npc_autocalc_rule,
	  .coupled_unit = &npc_appearance_unit },
	{ .record_type = "CREA",
	  .decode_mode = decode_mode_t::container,
	  .sub_rules = crea_sub_rules,
	  .sub_rule_count = std::size(crea_sub_rules),
	  .paired_rules = crea_paired_rules,
	  .paired_rule_count = 1,
	  .keyed_list_specs = inventory_and_spell_keyed_list_specs,
	  .keyed_list_spec_count = 2,
	  .whole_list_groups = actor_whole_list_groups,
	  .whole_list_group_count = std::size(actor_whole_list_groups) },
	{ .record_type = "WEAP",
	  .sub_rules = weap_sub_rules,
	  .sub_rule_count = 1,
	  .paired_rules = weap_paired_rules,
	  .paired_rule_count = 1 },
	{ .record_type = "ARMO",
	  .decode_mode = decode_mode_t::armor,
	  .sub_rules = armo_sub_rules,
	  .sub_rule_count = 1,
	  .merge_strategy = merge_strategy_t::armor_parts,
	  .armor_part_sub_types = armor_part_sub_types,
	  .armor_part_sub_type_count = 2 },
	{ .record_type = "CLOT",
	  .decode_mode = decode_mode_t::armor,
	  .merge_strategy = merge_strategy_t::armor_parts,
	  .armor_part_sub_types = armor_part_sub_types,
	  .armor_part_sub_type_count = 2 },
	{ .record_type = "SCPT", .merge_excluded = true },
	{ .record_type = "ENCH",
	  .paired_rules = enam_paired_rules,
	  .paired_rule_count = 1,
	  .enam_effect_list = true,
	  .effect_cost_field = &ench_cost_field },
	{ .record_type = "SPEL",
	  .paired_rules = enam_paired_rules,
	  .paired_rule_count = 1,
	  .enam_effect_list = true,
	  .effect_cost_field = &spel_cost_field },
	{ .record_type = "ALCH",
	  .paired_rules = enam_paired_rules,
	  .paired_rule_count = 1,
	  .enam_effect_list = true,
	  .effect_cost_field = &alch_value_field },
	{ .record_type = "INGR", .paired_rules = enam_paired_rules, .paired_rule_count = 1 },
	{ .record_type = "LTEX", .sub_rules = ltex_sub_rules, .sub_rule_count = 1 },
	{ .record_type = "LAND", .merge_excluded = true },
	{ .record_type = "PGRD", .merge_excluded = true },
	{ .record_type = "REGN", .keyed_list_specs = regn_sound_keyed_list_spec, .keyed_list_spec_count = 1 },
	{ .record_type = "DIAL", .decode_mode = decode_mode_t::dial },
	{ .record_type = "INFO",
	  .decode_mode = decode_mode_t::info,
	  .sub_rules = info_sub_rules,
	  .sub_rule_count = std::size(info_sub_rules),
	  .condition_list_sub_types = info_condition_list_sub_types,
	  .condition_list_sub_type_count = std::size(info_condition_list_sub_types),
	  .condition_list_text_sub_type = "SCVR",
	  .single_choice_sub_types = info_quest_marker_sub_types,
	  .single_choice_sub_type_count = std::size(info_quest_marker_sub_types),
	  .record_id_sub_type = "INAM" },
};

static constexpr record_behavior_t generic_behavior = { .record_type = "*",
	                                                    .sub_rules = generic_sub_rules,
	                                                    .sub_rule_count = 1 };

const record_behavior_t * find_record_behavior(const std::string & record_type)
{
	for (const auto & entry : behavior_table)
	{
		if (record_type == entry.record_type)
			return &entry;
	}

	return &generic_behavior;
}

bool is_keyed_list_sub_type(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	for (size_t i = 0; i < behavior->keyed_list_sub_type_count; ++i)
	{
		if (sub_type == behavior->keyed_list_sub_types[i])
			return true;
	}

	return false;
}

bool has_condition_list(const std::string & record_type)
{
	return find_record_behavior(record_type)->condition_list_sub_type_count > 0;
}

bool is_condition_list_sub_type(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	for (size_t i = 0; i < behavior->condition_list_sub_type_count; ++i)
	{
		if (sub_type == behavior->condition_list_sub_types[i])
			return true;
	}
	return false;
}

bool is_condition_list_text_sub_type(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	return behavior->condition_list_text_sub_type != nullptr && sub_type == behavior->condition_list_text_sub_type;
}

bool has_single_choice(const std::string & record_type)
{
	return find_record_behavior(record_type)->single_choice_sub_type_count > 0;
}
bool is_single_choice_sub_type(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	for (size_t i = 0; i < behavior->single_choice_sub_type_count; ++i)
	{
		if (sub_type == behavior->single_choice_sub_types[i])
			return true;
	}
	return false;
}
const whole_list_group_t * whole_list_groups_for(const std::string & record_type, size_t & group_count)
{
	const auto * behavior = find_record_behavior(record_type);
	group_count = behavior->whole_list_group_count;
	return behavior->whole_list_groups;
}
const whole_list_group_t * whole_list_group_of(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	for (size_t group_idx = 0; group_idx < behavior->whole_list_group_count; ++group_idx)
	{
		const auto & group = behavior->whole_list_groups[group_idx];
		for (size_t i = 0; i < group.sub_type_count; ++i)
		{
			if (sub_type == group.sub_types[i])
				return &group;
		}
	}
	return nullptr;
}
const keyed_list_spec_t * keyed_list_specs_for(const std::string & record_type, size_t & spec_count)
{
	const auto * behavior = find_record_behavior(record_type);
	spec_count = behavior->keyed_list_spec_count;
	return behavior->keyed_list_specs;
}

const reaction_pair_t * reaction_pair_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->reaction_pair;
}

const size_linked_bit_rule_t * size_linked_bit_rule_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->size_linked_bit_rule;
}
const coupled_unit_t * coupled_unit_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->coupled_unit;
}
const effect_cost_field_t * effect_cost_field_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->effect_cost_field;
}

bool is_armor_part_sub_type(const std::string & record_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(record_type);
	for (size_t i = 0; i < behavior->armor_part_sub_type_count; ++i)
	{
		if (sub_type == behavior->armor_part_sub_types[i])
			return true;
	}

	return false;
}

merge_strategy_t merge_strategy_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->merge_strategy;
}

bool is_enam_effect_list(const std::string & record_type)
{
	return find_record_behavior(record_type)->enam_effect_list;
}

bool is_merge_excluded(const std::string & record_type)
{
	return find_record_behavior(record_type)->merge_excluded;
}

decode_mode_t decode_mode_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->decode_mode;
}

const char * record_type_for_decode_mode(decode_mode_t decode_mode)
{
	for (const auto & entry : behavior_table)
	{
		if (entry.decode_mode == decode_mode)
			return entry.record_type;
	}

	return nullptr;
}

const char * leveled_item_sub_type_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->leveled_item_sub_type;
}

const char * leveled_level_sub_type_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->leveled_level_sub_type;
}

const char * record_id_sub_type_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->record_id_sub_type;
}

read_only_reason_t read_only_reason_for(const std::string & record_type)
{
	return find_record_behavior(record_type)->read_only_reason;
}

bool record_allows_copy(const std::string & record_type)
{
	return find_record_behavior(record_type)->allows_copy;
}

bool record_allows_lock(const std::string & record_type)
{
	return find_record_behavior(record_type)->allows_lock;
}

bool record_allows_exclude(const std::string & record_type)
{
	return find_record_behavior(record_type)->allows_exclude;
}

const frmr_group_merge_rule_t * frmr_group_merge_rule_for(const std::string & record_type)
{
	const auto * behavior = find_record_behavior(record_type);
	if (!behavior)
		return nullptr;

	return behavior->frmr_group_merge_rule;
}

const sub_record_rule_t * find_sub_record_rule(
    const record_behavior_t * behavior,
    const std::string & sub_type,
    size_t data_size)
{
	if (!behavior)
		return nullptr;

	for (size_t i = 0; i < behavior->sub_rule_count; ++i)
	{
		const auto & rule = behavior->sub_rules[i];
		if (sub_type != rule.sub_type)
			continue;

		if (rule.expected_size != 0 && data_size != 0 && rule.expected_size != data_size)
			continue;

		return &rule;
	}

	return behavior->wildcard_rule;
}

field_pair_role_t find_field_pair_role(
    const std::string & record_type,
    const std::string & sub_type,
    size_t field_offset)
{
	const auto * behavior = find_record_behavior(record_type);
	if (!behavior)
		return field_pair_role_t::none;

	for (size_t rule_idx = 0; rule_idx < behavior->paired_rule_count; ++rule_idx)
	{
		const auto & rule = behavior->paired_rules[rule_idx];
		if (sub_type != rule.sub_type)
			continue;

		for (size_t pair_idx = 0; pair_idx < rule.pair_count; ++pair_idx)
		{
			const auto & pair = rule.pairs[pair_idx];
			if (field_offset == pair.min_offset)
				return field_pair_role_t::min_bound;

			if (field_offset == pair.max_offset)
				return field_pair_role_t::max_bound;
		}
	}

	return field_pair_role_t::none;
}

bool is_repeatable_sub_record(const std::string & record_type, const std::string & sub_type)
{
	for (const auto & entry : record_composition(record_type))
	{
		if (sub_type == entry.sub_type)
			return entry.kind == sub_record_kind_t::repeatable;
	}

	return false;
}

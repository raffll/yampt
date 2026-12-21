#include "merge_matrix/merge_matrix_list_runner.hpp"
#include "merge_matrix/merge_matrix_armor_cases.hpp"
#include "merge_matrix/merge_matrix_enam_cases.hpp"
#include "merge_matrix/merge_matrix_faction_cases.hpp"
#include "merge_matrix/merge_matrix_keyed_cases.hpp"
#include "merge_matrix/merge_matrix_leveled_cases.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
namespace merge_matrix_list_runner {
const mechanism_t & leveled_lists()
{
	static const mechanism_t mechanism = {
		{ "LEVC", "LEVI" },
		{
		    { merge_matrix_levels::leveled_item, merge_matrix_leveled_cases::item_cases },
		    { merge_matrix_levels::leveled_occurrence, merge_matrix_leveled_cases::occurrence_cases },
		    { merge_matrix_levels::leveled_independent_items, merge_matrix_leveled_cases::independent_item_cases },
		    { merge_matrix_levels::leveled_header_value, merge_matrix_leveled_cases::header_value_cases },
		    { merge_matrix_levels::leveled_header_bit, merge_matrix_leveled_cases::header_bit_cases },
		    { merge_matrix_levels::leveled_header_flags, merge_matrix_leveled_cases::header_flag_cases },
		    { merge_matrix_levels::leveled_fixture_remove_wins, merge_matrix_leveled_cases::fixture_remove_wins_cases },
		},
	};
	return mechanism;
}
const mechanism_t & keyed_lists()
{
	static const mechanism_t mechanism = {
		{ "CONT", "CREA", "NPC_", "RACE" },
		{
		    { merge_matrix_levels::keyed_key, merge_matrix_keyed_cases::key_cases },
		    { merge_matrix_levels::keyed_independent, merge_matrix_keyed_cases::independent_key_cases },
		    { merge_matrix_levels::keyed_duplicate, merge_matrix_keyed_cases::duplicate_key_cases },
		},
	};
	return mechanism;
}
const mechanism_t & faction_reactions()
{
	static const mechanism_t mechanism = {
		{ "FACT" },
		{
		    { merge_matrix_levels::faction_reaction, merge_matrix_faction_cases::reaction_cases },
		    { merge_matrix_levels::faction_independent, merge_matrix_faction_cases::independent_reaction_cases },
		},
	};
	return mechanism;
}
const mechanism_t & enam_slots()
{
	static const mechanism_t mechanism = {
		{ "ALCH", "ENCH", "SPEL" },
		{
		    { merge_matrix_levels::enam_slot_first, merge_matrix_enam_cases::first_slot_cases },
		    { merge_matrix_levels::enam_slot_last, merge_matrix_enam_cases::last_slot_cases },
		    { merge_matrix_levels::enam_independent_slots, merge_matrix_enam_cases::independent_slot_cases },
		    { merge_matrix_levels::enam_slot_field, merge_matrix_enam_cases::slot_field_cases },
		},
	};
	return mechanism;
}
const mechanism_t & armor_parts()
{
	static const mechanism_t mechanism = {
		{ "ARMO", "CLOT" },
		{
		    { merge_matrix_levels::armor_part_group, merge_matrix_armor_cases::part_group_cases },
		    { merge_matrix_levels::armor_part_male, merge_matrix_armor_cases::male_name_cases },
		    { merge_matrix_levels::armor_part_female, merge_matrix_armor_cases::female_name_cases },
		    { merge_matrix_levels::armor_independent_parts, merge_matrix_armor_cases::independent_part_cases },
		    { merge_matrix_levels::armor_independent_names, merge_matrix_armor_cases::independent_name_cases },
		    { merge_matrix_levels::armor_header_value, merge_matrix_armor_cases::header_value_cases },
		    { merge_matrix_levels::armor_header_flags, merge_matrix_armor_cases::header_flag_cases },
		},
	};
	return mechanism;
}
merge_matrix_runner::matrix_outcome_t run_level(const std::string & record_type, const level_factory_t & level_factory)
{
	merge_matrix_runner::matrix_outcome_t outcome;
	outcome.level = std::string(level_factory.level);
	for (const auto & value_case : level_factory.factory(record_type))
		merge_matrix_value_case::run_value_case(value_case, outcome);
	return outcome;
}
} // namespace merge_matrix_list_runner

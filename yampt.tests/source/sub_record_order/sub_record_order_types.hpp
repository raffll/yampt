#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace sub_record_order {
enum class occurrence_t
{
	required,
	optional,
	repeats,
	optional_repeats
};
enum class bound_group_t
{
	none,
	ai_package_list,
	armor_part,
	clothing_part,
	condition,
	deletion,
	effect_list,
	inventory,
	journal_flag,
	list_entry,
	lock,
	master,
	moved_reference,
	owner_faction,
	rank_list,
	reaction,
	sound_list,
	spell_list,
	teleport,
	travel_service,
	value,
	water_level
};
struct order_row_t
{
	std::vector<std::string_view> sub_types;
	occurrence_t occurrence;
	bound_group_t group;
	bool one_of;
};
struct record_order_t
{
	std::string_view record_type;
	std::vector<order_row_t> rows;
};
enum class violation_kind_t
{
	unknown_record_type,
	out_of_order,
	duplicate_sub_record,
	split_bound_group,
	one_of_conflict,
	condition_without_value,
	delete_not_last
};
struct violation_t
{
	violation_kind_t kind;
	size_t position;
	std::string sub_type;
};
struct order_request_t
{
	std::string_view record_type;
	const std::vector<std::string> & sequence;
};
enum class disagreement_kind_t
{
	composition_missing,
	absent_in_composition,
	absent_in_table,
	relative_order,
	repeat_kind,
	shared_slot_split,
	bound_group_unexpressed
};
enum class mismatch_id_t
{
	mismatch_01,
	mismatch_02,
	mismatch_03,
	mismatch_04,
	mismatch_05,
	mismatch_06,
	mismatch_07,
	mismatch_08,
	mismatch_09,
	mismatch_10,
	mismatch_11,
	mismatch_12,
	mismatch_13,
	mismatch_14,
	mismatch_15
};
struct mismatch_key_t
{
	std::string_view record_type;
	disagreement_kind_t kind;
	std::string_view sub_type;
};
struct disagreement_t
{
	std::string record_type;
	disagreement_kind_t kind;
	std::string sub_type;
	std::optional<mismatch_id_t> mismatch;
};
} // namespace sub_record_order

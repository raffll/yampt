#pragma once
#include <cstddef>
#include <set>
#include <string>
#include <vector>

enum class sub_rule_flag_t : unsigned
{
	none = 0,
	skip_non_existent = 1 << 1,
	skip_if_size_differs = 1 << 3,
	element_wise_merge = 1 << 4,
	skip_emit = 1 << 5,
	merge_boundary = 1 << 6,
	skip_merge = 1 << 8,
	carry_over = 1 << 9,
};

inline constexpr sub_rule_flag_t operator|(sub_rule_flag_t left, sub_rule_flag_t right)
{
	return static_cast<sub_rule_flag_t>(static_cast<unsigned>(left) | static_cast<unsigned>(right));
}

inline constexpr bool has_flag(sub_rule_flag_t value, sub_rule_flag_t flag)
{
	return (static_cast<unsigned>(value) & static_cast<unsigned>(flag)) != 0;
}

struct sub_record_rule_t
{
	const char * sub_type;
	size_t expected_size;
	sub_rule_flag_t flags;
	const char * carry_group = nullptr;
};

struct field_pair_rule_t
{
	size_t min_offset;
	size_t max_offset;
	size_t field_size;
};

struct paired_merge_rule_t
{
	const char * sub_type;
	size_t expected_size;
	const field_pair_rule_t * pairs;
	size_t pair_count;
};

struct frmr_group_merge_rule_t
{
	const char * group_anchor;
	const char * key_sub_type;
};

struct keyed_list_spec_t
{
	const char * sub_type;
	size_t key_offset;
	size_t key_length;
	size_t minimum_record_size;
	bool key_by_occurrence = false;
};

struct size_linked_bit_rule_t
{
	const char * size_sub_type;
	size_t bit_set_size;
	size_t bit_clear_size;
	const char * flag_sub_type;
	unsigned bit_mask;
};

struct whole_list_group_t
{
	const char * const * sub_types;
	size_t sub_type_count;
};
struct coupled_unit_t
{
	const char * const * sub_types;
	size_t sub_type_count;
	const char * flag_sub_type;
	unsigned flag_mask;
};
struct effect_cost_field_t
{
	const char * sub_type;
	size_t offset;
	size_t size;
};
struct reaction_pair_t
{
	const char * key_sub_type;
	const char * value_sub_type;
};

enum class decode_mode_t
{
	generic,
	cell,
	leveled,
	faction,
	container,
	armor,
	info,
	dial
};

enum class copy_strategy_t
{
	whole_record,
	header_and_selected_group
};

enum class merge_strategy_t
{
	generic,
	armor_parts
};

enum class read_only_reason_t
{
	editable,
	landscape_data
};

struct record_behavior_t
{
	const char * record_type = "*";
	decode_mode_t decode_mode = decode_mode_t::generic;
	copy_strategy_t copy_strategy = copy_strategy_t::whole_record;
	const sub_record_rule_t * sub_rules = nullptr;
	size_t sub_rule_count = 0;
	const sub_record_rule_t * wildcard_rule = nullptr;
	const paired_merge_rule_t * paired_rules = nullptr;
	size_t paired_rule_count = 0;
	const frmr_group_merge_rule_t * frmr_group_merge_rule = nullptr;
	merge_strategy_t merge_strategy = merge_strategy_t::generic;
	bool enam_effect_list = false;
	bool merge_excluded = false;
	const char * leveled_item_sub_type = nullptr;
	const char * leveled_level_sub_type = nullptr;
	const char * const * keyed_list_sub_types = nullptr;
	size_t keyed_list_sub_type_count = 0;
	const char * const * condition_list_sub_types = nullptr;
	size_t condition_list_sub_type_count = 0;
	const char * condition_list_text_sub_type = nullptr;
	const char * const * single_choice_sub_types = nullptr;
	size_t single_choice_sub_type_count = 0;
	const keyed_list_spec_t * keyed_list_specs = nullptr;
	size_t keyed_list_spec_count = 0;
	const whole_list_group_t * whole_list_groups = nullptr;
	size_t whole_list_group_count = 0;
	const reaction_pair_t * reaction_pair = nullptr;
	const size_linked_bit_rule_t * size_linked_bit_rule = nullptr;
	const coupled_unit_t * coupled_unit = nullptr;
	const effect_cost_field_t * effect_cost_field = nullptr;
	const char * const * armor_part_sub_types = nullptr;
	size_t armor_part_sub_type_count = 0;
	const char * record_id_sub_type = "NAME";
	read_only_reason_t read_only_reason = read_only_reason_t::editable;
	bool allows_copy = true;
	bool allows_lock = true;
	bool allows_exclude = true;
};

enum class field_pair_role_t
{
	none,
	min_bound,
	max_bound
};

const record_behavior_t * find_record_behavior(const std::string & record_type);
const sub_record_rule_t * find_sub_record_rule(
    const record_behavior_t * behavior,
    const std::string & sub_type,
    size_t data_size);
field_pair_role_t find_field_pair_role(
    const std::string & record_type,
    const std::string & sub_type,
    size_t field_offset);

bool is_repeatable_sub_record(const std::string & record_type, const std::string & sub_type);

bool is_keyed_list_sub_type(const std::string & record_type, const std::string & sub_type);
bool has_condition_list(const std::string & record_type);
bool is_condition_list_sub_type(const std::string & record_type, const std::string & sub_type);
bool is_condition_list_text_sub_type(const std::string & record_type, const std::string & sub_type);
bool has_single_choice(const std::string & record_type);
bool is_single_choice_sub_type(const std::string & record_type, const std::string & sub_type);
const keyed_list_spec_t * keyed_list_specs_for(const std::string & record_type, size_t & spec_count);
const whole_list_group_t * whole_list_groups_for(const std::string & record_type, size_t & group_count);
const whole_list_group_t * whole_list_group_of(const std::string & record_type, const std::string & sub_type);
const reaction_pair_t * reaction_pair_for(const std::string & record_type);
const size_linked_bit_rule_t * size_linked_bit_rule_for(const std::string & record_type);
const coupled_unit_t * coupled_unit_for(const std::string & record_type);
const effect_cost_field_t * effect_cost_field_for(const std::string & record_type);
bool is_armor_part_sub_type(const std::string & record_type, const std::string & sub_type);
merge_strategy_t merge_strategy_for(const std::string & record_type);
bool is_enam_effect_list(const std::string & record_type);
bool is_merge_excluded(const std::string & record_type);
decode_mode_t decode_mode_for(const std::string & record_type);
const char * record_type_for_decode_mode(decode_mode_t decode_mode);
const char * leveled_item_sub_type_for(const std::string & record_type);
const char * leveled_level_sub_type_for(const std::string & record_type);
const char * record_id_sub_type_for(const std::string & record_type);
read_only_reason_t read_only_reason_for(const std::string & record_type);
bool record_allows_copy(const std::string & record_type);
bool record_allows_lock(const std::string & record_type);
bool record_allows_exclude(const std::string & record_type);
const frmr_group_merge_rule_t * frmr_group_merge_rule_for(const std::string & record_type);

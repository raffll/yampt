#pragma once
#include <string>
#include <QString>

namespace menu_eligibility {
enum class disabled_reason_t
{
	none,
	no_active_plugin,
	already_in_active_plugin,
	record_type_forbids,
	row_shape_forbids,
	not_merged_patch,
	merged_patch_not_active
};

struct copy_inputs_t
{
	bool has_active_plugin = false;
	bool record_in_active_plugin = false;
	bool record_type_allows = false;
	bool row_shape_allows = false;
};

struct lock_inputs_t
{
	bool on_merged_patch = false;
	bool merged_patch_is_active = false;
	bool record_type_allows = false;
	bool row_shape_allows = false;
};
enum class view_copy_menu_t
{
	none,
	whole_record,
	row_level
};

struct view_menu_inputs_t
{
	bool clicked_plugin_is_active = false;
	bool clicked_plugin_is_merged_patch = false;
	bool record_in_active_plugin = false;
};

struct view_menu_plan_t
{
	bool lock_menu = false;
	view_copy_menu_t copy_menu = view_copy_menu_t::none;
};

view_menu_plan_t plan_view_menu(const view_menu_inputs_t & inputs);

struct whole_record_inputs_t
{
	bool has_active_plugin = false;
	bool record_in_active_plugin = false;
	bool record_type_allows = false;
};

copy_inputs_t whole_record_copy_inputs(const whole_record_inputs_t & inputs);
disabled_reason_t copy_disabled_reason(const copy_inputs_t & inputs);
disabled_reason_t lock_disabled_reason(const lock_inputs_t & inputs);
QString tooltip_for(disabled_reason_t reason);
QString copy_block_tooltip(disabled_reason_t reason, const std::string & refusal);
QString copy_block_tooltip(disabled_reason_t reason, const std::string & refusal);
} // namespace menu_eligibility
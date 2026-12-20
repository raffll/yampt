#include "menu_eligibility.hpp"
#include "copy_refusal.hpp"
#include <QCoreApplication>

namespace menu_eligibility {
view_menu_plan_t plan_view_menu(const view_menu_inputs_t & inputs)
{
	view_menu_plan_t plan;
	plan.lock_menu = inputs.clicked_plugin_is_active || inputs.clicked_plugin_is_merged_patch;
	if (inputs.clicked_plugin_is_active && inputs.clicked_plugin_is_merged_patch)
		return plan;

	if (!inputs.record_in_active_plugin)
	{
		plan.copy_menu = view_copy_menu_t::whole_record;
		return plan;
	}

	if (inputs.row_has_copy_target)
		plan.copy_menu = view_copy_menu_t::row_level;

	return plan;
}

copy_inputs_t whole_record_copy_inputs(const whole_record_inputs_t & inputs)
{
	return { .has_active_plugin = inputs.has_active_plugin,
		     .record_in_active_plugin = inputs.record_in_active_plugin,
		     .record_type_allows = inputs.record_type_allows,
		     .row_shape_allows = true };
}

disabled_reason_t copy_disabled_reason(const copy_inputs_t & inputs)
{
	if (!inputs.has_active_plugin)
		return disabled_reason_t::no_active_plugin;

	if (inputs.record_in_active_plugin)
		return disabled_reason_t::already_in_active_plugin;

	if (!inputs.record_type_allows)
		return disabled_reason_t::record_type_forbids;

	if (!inputs.row_shape_allows)
		return disabled_reason_t::row_shape_forbids;

	return disabled_reason_t::none;
}

disabled_reason_t lock_disabled_reason(const lock_inputs_t & inputs)
{
	if (!inputs.on_merged_patch)
		return disabled_reason_t::not_merged_patch;
	if (!inputs.merged_patch_is_active)
		return disabled_reason_t::merged_patch_not_active;

	if (!inputs.record_type_allows)
		return disabled_reason_t::record_type_forbids;

	if (!inputs.row_shape_allows)
		return disabled_reason_t::row_shape_forbids;

	return disabled_reason_t::none;
}

QString tooltip_for(disabled_reason_t reason)
{
	switch (reason)
	{
	case disabled_reason_t::no_active_plugin:
		return QCoreApplication::translate("yEditor", "No active plugin");
	case disabled_reason_t::already_in_active_plugin:
		return QCoreApplication::translate("yEditor", "Record is already in the active plugin");
	case disabled_reason_t::record_type_forbids:
		return QCoreApplication::translate("yEditor", "Not available for this record type");
	case disabled_reason_t::row_shape_forbids:
		return QCoreApplication::translate("yEditor", "Not available for this row");
	case disabled_reason_t::not_merged_patch:
		return QCoreApplication::translate("yEditor", "Only available in the Merged Patch");
	case disabled_reason_t::merged_patch_not_active:
		return QCoreApplication::translate("yEditor", "The Merged Patch is not the active plugin");
	case disabled_reason_t::none:
		return {};
	}
	return {};
}

QString copy_block_tooltip(disabled_reason_t reason, const std::string & refusal)
{
	if (reason != disabled_reason_t::none)
		return tooltip_for(reason);

	return copy_refusal::action_state(refusal).tooltip;
}
} // namespace menu_eligibility

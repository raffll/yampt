#include "menu_eligibility.hpp"
#include <QCoreApplication>
namespace menu_eligibility {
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
case disabled_reason_t::none:
return {};
}
return {};
}
}
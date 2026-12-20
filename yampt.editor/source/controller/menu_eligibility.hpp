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
not_merged_patch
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
bool record_type_allows = false;
bool row_shape_allows = false;
};
disabled_reason_t copy_disabled_reason(const copy_inputs_t & inputs);
disabled_reason_t lock_disabled_reason(const lock_inputs_t & inputs);
QString tooltip_for(disabled_reason_t reason);
}
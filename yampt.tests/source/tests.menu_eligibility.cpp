#include <controller/menu_eligibility.hpp>
#include <catch2/catch_all.hpp>
using menu_eligibility::copy_inputs_t;
using menu_eligibility::disabled_reason_t;
using menu_eligibility::lock_inputs_t;
TEST_CASE("menu_eligibility::copy_disabled_reason, all conditions met is enabled", "[u]")
{
const copy_inputs_t inputs { .has_active_plugin = true, .record_type_allows = true, .row_shape_allows = true };
CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::none);
}
TEST_CASE("menu_eligibility::copy_disabled_reason, no active plugin", "[u]")
{
const copy_inputs_t inputs { .record_type_allows = true, .row_shape_allows = true };
CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::no_active_plugin);
}
TEST_CASE("menu_eligibility::copy_disabled_reason, record already in the active plugin", "[u]")
{
const copy_inputs_t inputs { .has_active_plugin = true,
                         .record_in_active_plugin = true,
                         .record_type_allows = true,
                         .row_shape_allows = true };
CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::already_in_active_plugin);
}
TEST_CASE("menu_eligibility::copy_disabled_reason, record type forbids copy", "[u]")
{
const copy_inputs_t inputs { .has_active_plugin = true, .row_shape_allows = true };
CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::record_type_forbids);
}
TEST_CASE("menu_eligibility::copy_disabled_reason, row shape forbids copy", "[u]")
{
const copy_inputs_t inputs { .has_active_plugin = true, .record_type_allows = true };
CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::row_shape_forbids);
}
TEST_CASE("menu_eligibility::lock_disabled_reason, merged patch and both tables allow is enabled", "[u]")
{
const lock_inputs_t inputs { .on_merged_patch = true, .record_type_allows = true, .row_shape_allows = true };
CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::none);
}
TEST_CASE("menu_eligibility::lock_disabled_reason, not the merged patch", "[u]")
{
const lock_inputs_t inputs { .record_type_allows = true, .row_shape_allows = true };
CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::not_merged_patch);
}
TEST_CASE("menu_eligibility::lock_disabled_reason, record type forbids lock", "[u]")
{
const lock_inputs_t inputs { .on_merged_patch = true, .row_shape_allows = true };
CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::record_type_forbids);
}
TEST_CASE("menu_eligibility::lock_disabled_reason, row shape forbids lock", "[u]")
{
const lock_inputs_t inputs { .on_merged_patch = true, .record_type_allows = true };
CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::row_shape_forbids);
}
TEST_CASE("menu_eligibility::tooltip_for, every refusal has a text and none has none", "[u]")
{
CHECK(menu_eligibility::tooltip_for(disabled_reason_t::none).isEmpty());
CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::no_active_plugin).isEmpty());
CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::already_in_active_plugin).isEmpty());
CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::record_type_forbids).isEmpty());
CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::row_shape_forbids).isEmpty());
CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::not_merged_patch).isEmpty());
}
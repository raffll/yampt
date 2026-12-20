#include <catch2/catch_all.hpp>
#include <controller/menu_eligibility.hpp>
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
	const copy_inputs_t inputs {
		.has_active_plugin = true, .record_in_active_plugin = true, .record_type_allows = true, .row_shape_allows = true
	};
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
	const lock_inputs_t inputs {
		.on_merged_patch = true, .merged_patch_is_active = true, .record_type_allows = true, .row_shape_allows = true
	};
	CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::none);
}

TEST_CASE("menu_eligibility::lock_disabled_reason, not the merged patch", "[u]")
{
	const lock_inputs_t inputs { .record_type_allows = true, .row_shape_allows = true };
	CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::not_merged_patch);
}

TEST_CASE("menu_eligibility::lock_disabled_reason, merged patch that is not the active plugin", "[u]")
{
	const lock_inputs_t inputs { .on_merged_patch = true, .record_type_allows = true, .row_shape_allows = true };
	CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::merged_patch_not_active);
}

TEST_CASE("menu_eligibility::lock_disabled_reason, record type forbids lock", "[u]")
{
	const lock_inputs_t inputs { .on_merged_patch = true, .merged_patch_is_active = true, .row_shape_allows = true };
	CHECK(menu_eligibility::lock_disabled_reason(inputs) == disabled_reason_t::record_type_forbids);
}

TEST_CASE("menu_eligibility::lock_disabled_reason, row shape forbids lock", "[u]")
{
	const lock_inputs_t inputs { .on_merged_patch = true, .merged_patch_is_active = true, .record_type_allows = true };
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
	CHECK_FALSE(menu_eligibility::tooltip_for(disabled_reason_t::merged_patch_not_active).isEmpty());
}

using menu_eligibility::view_copy_menu_t;
using menu_eligibility::view_menu_inputs_t;

TEST_CASE("menu_eligibility::plan_view_menu, active merged patch column offers lock and leaves out copy", "[u]")
{
	const auto plan = menu_eligibility::plan_view_menu(
	    { .clicked_plugin_is_active = true, .clicked_plugin_is_merged_patch = true, .record_in_active_plugin = true });
	CHECK(plan.lock_menu);
	CHECK(plan.copy_menu == view_copy_menu_t::none);
}

TEST_CASE("menu_eligibility::plan_view_menu, row without a copy target leaves out row copy", "[u]")
{
	const auto plan =
	    menu_eligibility::plan_view_menu({ .record_in_active_plugin = true, .row_has_copy_target = false });
	CHECK(plan.copy_menu == view_copy_menu_t::none);
}

TEST_CASE("menu_eligibility::plan_view_menu, row without a copy target keeps whole record copy", "[u]")
{
	const auto plan =
	    menu_eligibility::plan_view_menu({ .record_in_active_plugin = false, .row_has_copy_target = false });
	CHECK(plan.copy_menu == view_copy_menu_t::whole_record);
}

TEST_CASE("menu_eligibility::plan_view_menu, inactive merged patch column keeps greyed lock and row copy", "[u]")
{
	const auto plan = menu_eligibility::plan_view_menu(
	    { .clicked_plugin_is_active = false, .clicked_plugin_is_merged_patch = true, .record_in_active_plugin = true });
	CHECK(plan.lock_menu);
	CHECK(plan.copy_menu == view_copy_menu_t::row_level);
}

TEST_CASE("menu_eligibility::plan_view_menu, active hand-made plugin keeps greyed lock and row copy", "[u]")
{
	const auto plan = menu_eligibility::plan_view_menu(
	    { .clicked_plugin_is_active = true, .clicked_plugin_is_merged_patch = false, .record_in_active_plugin = true });
	CHECK(plan.lock_menu);
	CHECK(plan.copy_menu == view_copy_menu_t::row_level);
}

TEST_CASE("menu_eligibility::plan_view_menu, source column without the record offers whole record copy", "[u]")
{
	const auto plan = menu_eligibility::plan_view_menu({ .record_in_active_plugin = false });
	CHECK_FALSE(plan.lock_menu);
	CHECK(plan.copy_menu == view_copy_menu_t::whole_record);
}

TEST_CASE("menu_eligibility::plan_view_menu, source column with the record offers row copy", "[u]")
{
	const auto plan = menu_eligibility::plan_view_menu({ .record_in_active_plugin = true });
	CHECK_FALSE(plan.lock_menu);
	CHECK(plan.copy_menu == view_copy_menu_t::row_level);
}

TEST_CASE("menu_eligibility::whole_record_copy_inputs, row shape never blocks whole record copy", "[u]")
{
	const auto inputs =
	    menu_eligibility::whole_record_copy_inputs({ .has_active_plugin = true, .record_type_allows = true });
	CHECK(inputs.row_shape_allows);
	CHECK(menu_eligibility::copy_disabled_reason(inputs) == disabled_reason_t::none);
}

TEST_CASE("menu_eligibility::whole_record_copy_inputs, passes the other conditions through", "[u]")
{
	CHECK(
	    menu_eligibility::copy_disabled_reason(
	        menu_eligibility::whole_record_copy_inputs({ .record_type_allows = true })) ==
	    disabled_reason_t::no_active_plugin);
	CHECK(
	    menu_eligibility::copy_disabled_reason(
	        menu_eligibility::whole_record_copy_inputs(
	            { .has_active_plugin = true, .record_in_active_plugin = true, .record_type_allows = true })) ==
	    disabled_reason_t::already_in_active_plugin);
	CHECK(
	    menu_eligibility::copy_disabled_reason(
	        menu_eligibility::whole_record_copy_inputs({ .has_active_plugin = true })) ==
	    disabled_reason_t::record_type_forbids);
}

TEST_CASE("menu_eligibility::copy_block_tooltip, eligibility reason wins over the cell refusal", "[u]")
{
	const auto tooltip =
	    menu_eligibility::copy_block_tooltip(disabled_reason_t::no_active_plugin, "reference 3 of Late.esp");
	CHECK(tooltip == menu_eligibility::tooltip_for(disabled_reason_t::no_active_plugin));
}

TEST_CASE("menu_eligibility::copy_block_tooltip, cell refusal is used when eligible", "[u]")
{
	const auto tooltip = menu_eligibility::copy_block_tooltip(disabled_reason_t::none, "reference 3 of Late.esp");
	CHECK(tooltip.contains(QString("reference 3 of Late.esp")));
}

#include <catch2/catch_all.hpp>
#include <view/retired_model_view.hpp>
#include <string>
#include <vector>

TEST_CASE("retired_model_view_t::show_for_model, model missing from offered list shows the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({"alpha", "beta"});
	view.show_for_model("gone");
	REQUIRE_FALSE(view.isHidden());
	REQUIRE(view.text().contains("gone"));
}

TEST_CASE("retired_model_view_t::show_for_model, listed model hides the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({"alpha", "beta"});
	view.show_for_model("gone");
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
}

TEST_CASE("retired_model_view_t::set_offered_models, refreshed list containing the saved model hides the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({"alpha"});
	view.show_for_model("beta");
	REQUIRE_FALSE(view.isHidden());
	view.set_offered_models({"alpha", "beta"});
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
}

TEST_CASE("retired_model_view_t::set_offered_models, refreshed list dropping the saved model shows the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({"alpha", "beta"});
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
	view.set_offered_models({"alpha"});
	view.show_for_model("beta");
	REQUIRE_FALSE(view.isHidden());
}
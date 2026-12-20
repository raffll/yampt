#include <catch2/catch_all.hpp>
#include <view/retired_model_view.hpp>
#include <string>
#include <vector>
#include <QComboBox>

TEST_CASE("retired_model_view_t::show_for_model, model missing from offered list shows the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({ "alpha", "beta" });
	view.show_for_model("gone");
	REQUIRE_FALSE(view.isHidden());
	REQUIRE(view.text().contains("gone"));
}

TEST_CASE("retired_model_view_t::show_for_model, listed model hides the label", "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({ "alpha", "beta" });
	view.show_for_model("gone");
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
}

TEST_CASE(
    "retired_model_view_t::set_offered_models, refreshed list containing the saved model hides the label",
    "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({ "alpha" });
	view.show_for_model("beta");
	REQUIRE_FALSE(view.isHidden());
	view.set_offered_models({ "alpha", "beta" });
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
}

TEST_CASE(
    "retired_model_view_t::set_offered_models, refreshed list dropping the saved model shows the label",
    "[i][gui]")
{
	retired_model_view_t view;
	view.set_offered_models({ "alpha", "beta" });
	view.show_for_model("beta");
	REQUIRE(view.isHidden());
	view.set_offered_models({ "alpha" });
	view.show_for_model("beta");
	REQUIRE_FALSE(view.isHidden());
}

TEST_CASE(
    "retired_model_view_t::show_models, refreshed list dropping the saved model keeps it listed first and selected",
    "[i][gui]")
{
	retired_model_view_t view;
	QComboBox combo;
	view.show_models(combo, { { "alpha", "beta" }, "beta" });
	REQUIRE(combo.currentText() == "beta");
	view.show_models(combo, { { "alpha", "gamma" }, "beta" });
	REQUIRE(combo.itemText(0) == "beta");
	REQUIRE(combo.count() == 3);
	REQUIRE(combo.currentText() == "beta");
	REQUIRE_FALSE(view.isHidden());
	REQUIRE(view.text().contains("beta"));
}

TEST_CASE(
    "retired_model_view_t::show_models, refreshed list containing the saved model selects it and hides the label",
    "[i][gui]")
{
	retired_model_view_t view;
	QComboBox combo;
	view.show_models(combo, { { "alpha" }, "beta" });
	REQUIRE_FALSE(view.isHidden());
	view.show_models(combo, { { "alpha", "beta" }, "beta" });
	REQUIRE(combo.count() == 2);
	REQUIRE(combo.currentText() == "beta");
	REQUIRE(view.isHidden());
}

TEST_CASE("retired_model_view_t::show_models, rebuilding the combo emits no selection change", "[i][gui]")
{
	retired_model_view_t view;
	QComboBox combo;
	int changes = 0;
	QObject::connect(&combo, &QComboBox::currentTextChanged, [&changes](const QString &) { ++changes; });
	view.show_models(combo, { { "alpha" }, "beta" });
	REQUIRE(changes == 0);
}

TEST_CASE("retired_model_view_t::show_fetched_models, refresh keeps the saved model selected and warns", "[i][gui]")
{
	retired_model_view_t view;
	QComboBox combo;
	std::string saved_model = "beta";
	view.bind_model_combo(combo, [&saved_model]() { return saved_model; });
	view.show_fetched_models({ "alpha", "gamma" });
	REQUIRE(combo.itemText(0) == "beta");
	REQUIRE(combo.currentText() == "beta");
	REQUIRE(combo.count() == 3);
	REQUIRE_FALSE(view.isHidden());
	REQUIRE(view.text().contains("beta"));
}

TEST_CASE("retired_model_view_t::show_fetched_models, refresh reads the saved model at refresh time", "[i][gui]")
{
	retired_model_view_t view;
	QComboBox combo;
	std::string saved_model = "beta";
	view.bind_model_combo(combo, [&saved_model]() { return saved_model; });
	view.show_fetched_models({ "alpha", "gamma" });
	saved_model = "gamma";
	view.show_fetched_models({ "alpha", "gamma" });
	REQUIRE(combo.currentText() == "gamma");
	REQUIRE(combo.count() == 2);
	REQUIRE(view.isHidden());
}

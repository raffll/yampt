#include <catch2/catch_all.hpp>
#include <translator/model_list_utils.hpp>
#include <QByteArray>
#include <QJsonDocument>

namespace {

QJsonDocument document_from(const char * json)
{
	return QJsonDocument::fromJson(QByteArray(json));
}

} // namespace

TEST_CASE("model_list_utils::extract_model_list, openai anthropic data array", "[u]")
{
	const auto document = document_from(R"({"data":[{"id":"x"},{"id":"y"}]})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "id" });

	REQUIRE(models.size() == 2);
	REQUIRE(models[0] == "x");
	REQUIRE(models[1] == "y");
}

TEST_CASE("model_list_utils::extract_model_list, missing array yields empty", "[u]")
{
	const auto document = document_from(R"({"other":[{"id":"x"}]})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "id" });

	REQUIRE(models.empty());
}

TEST_CASE("model_list_utils::extract_model_list, empty array yields empty", "[u]")
{
	const auto document = document_from(R"({"data":[]})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "id" });

	REQUIRE(models.empty());
}

TEST_CASE("model_list_utils::extract_model_list, element missing id key skipped", "[u]")
{
	const auto document = document_from(R"({"data":[{"id":"x"},{"name":"y"},{"id":"z"}]})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "id" });

	REQUIRE(models.size() == 2);
	REQUIRE(models[0] == "x");
	REQUIRE(models[1] == "z");
}

TEST_CASE("model_list_utils::extract_model_list, non-array node yields empty", "[u]")
{
	const auto document = document_from(R"({"data":{"id":"x"}})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "id" });

	REQUIRE(models.empty());
}

TEST_CASE("model_list_utils::extract_model_list, custom id key", "[u]")
{
	const auto document = document_from(R"({"data":[{"model_id":"a"},{"model_id":"b"}]})");
	const auto models = model_list_utils::extract_model_list(document, { "data", "model_id" });

	REQUIRE(models.size() == 2);
	REQUIRE(models[0] == "a");
	REQUIRE(models[1] == "b");
}

TEST_CASE("model_list_utils::is_model_listed, retired model is not listed", "[u]")
{
	const std::vector<std::string> choices { "one", "two" };
	REQUIRE(model_list_utils::is_model_listed(choices, "two"));
	REQUIRE_FALSE(model_list_utils::is_model_listed(choices, "retired"));
}

TEST_CASE("model_list_utils::choices_with_saved_model, retired saved model is placed first", "[u]")
{
	const std::vector<std::string> choices { "one", "two" };
	const auto extended = model_list_utils::choices_with_saved_model(choices, "retired");
	REQUIRE(extended.size() == 3);
	REQUIRE(extended[0] == "retired");
	REQUIRE(extended[1] == "one");
}

TEST_CASE("model_list_utils::choices_with_saved_model, listed or empty saved model keeps choices", "[u]")
{
	const std::vector<std::string> choices { "one", "two" };
	REQUIRE(model_list_utils::choices_with_saved_model(choices, "two") == choices);
	REQUIRE(model_list_utils::choices_with_saved_model(choices, std::string()) == choices);
}

TEST_CASE("model_list_utils::is_retired_model, saved model missing from choices is retired", "[u]")
{
	const std::vector<std::string> choices { "one", "two" };
	REQUIRE(model_list_utils::is_retired_model(choices, "gone"));
	REQUIRE_FALSE(model_list_utils::is_retired_model(choices, "two"));
	REQUIRE_FALSE(model_list_utils::is_retired_model(choices, std::string()));
}

TEST_CASE("model_list_utils::saved_or_default_model, empty saved model gives the default", "[u]")
{
	REQUIRE(model_list_utils::saved_or_default_model(std::string(), "default_model") == "default_model");
	REQUIRE(model_list_utils::saved_or_default_model("saved_model", "default_model") == "saved_model");
}

TEST_CASE("model_list_utils::choices_with_saved_model, refreshed list lists the saved model first", "[u]")
{
	const std::vector<std::string> fetched = { "fresh_a", "fresh_b" };
	const auto listed = model_list_utils::choices_with_saved_model(fetched, "retired");
	REQUIRE(listed == std::vector<std::string>({ "retired", "fresh_a", "fresh_b" }));
	REQUIRE(model_list_utils::is_retired_model(fetched, "retired"));
}

TEST_CASE("model_list_utils::is_retired_model, refreshed list containing the saved model is not retired", "[u]")
{
const std::vector<std::string> before_refresh { "alpha" };
const std::vector<std::string> after_refresh { "alpha", "beta" };
REQUIRE(model_list_utils::is_retired_model(before_refresh, "beta"));
REQUIRE_FALSE(model_list_utils::is_retired_model(after_refresh, "beta"));
REQUIRE(model_list_utils::choices_with_saved_model(after_refresh, "beta") == after_refresh);
}

TEST_CASE("model_list_utils::is_retired_model, refreshed list dropping the saved model is retired", "[u]")
{
const std::vector<std::string> before_refresh { "alpha", "beta" };
const std::vector<std::string> after_refresh { "alpha" };
REQUIRE_FALSE(model_list_utils::is_retired_model(before_refresh, "beta"));
REQUIRE(model_list_utils::is_retired_model(after_refresh, "beta"));
REQUIRE(model_list_utils::choices_with_saved_model(after_refresh, "beta").front() == "beta");
}

TEST_CASE("model_list_utils::choices_with_saved_model, saved model changed between refreshes follows the new one", "[u]")
{
const std::vector<std::string> fetched { "alpha", "gamma" };
REQUIRE(model_list_utils::choices_with_saved_model(fetched, "beta").size() == 3);
REQUIRE(model_list_utils::choices_with_saved_model(fetched, "gamma") == fetched);
REQUIRE_FALSE(model_list_utils::is_retired_model(fetched, "gamma"));
}
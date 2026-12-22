#include <catch2/catch_all.hpp>
#include <live_targets.hpp>
#include <translator/translation_engine.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

const std::vector<std::string> model_strings = { "Guild of Mages", "Ald-ruhn, Guild of Mages", "Hall of Centrifuge" };

void write_language_codes(const std::filesystem::path & model_folder)
{
	std::ofstream languages(model_folder / "languages.txt");
	languages << "eng_Latn\ndeu_Latn\n";
}

void check_load(const std::string & model_path)
{
	translation_engine_t engine;
	REQUIRE_FALSE(engine.is_loaded());
	REQUIRE(engine.load(model_path));
	REQUIRE(engine.is_loaded());
	REQUIRE(engine.source_language() == "eng_Latn");
	REQUIRE(engine.target_language() == "deu_Latn");
}

void check_translate(const std::string & model_path)
{
	translation_engine_t engine;
	REQUIRE(engine.load(model_path));
	for (const auto & source : model_strings)
	{
		const auto result = engine.translate(source);
		CAPTURE(source, result.text, result.error);
		REQUIRE(result.success);
		REQUIRE_FALSE(result.text.empty());
	}
	const auto empty_result = engine.translate("");
	CAPTURE(empty_result.text, empty_result.error);
	REQUIRE(empty_result.success);
	REQUIRE(empty_result.text.empty());
	const auto probe_result = engine.translate(live_targets::probe_text());
	CAPTURE(probe_result.text, probe_result.error);
	REQUIRE(probe_result.success);
	REQUIRE_FALSE(probe_result.text.empty());
	REQUIRE(probe_result.text != live_targets::probe_text());
}

void run_model(const std::filesystem::path & model_folder)
{
	write_language_codes(model_folder);
	const auto model_path = model_folder.string();
	SECTION("load")
	{
		check_load(model_path);
	}
	SECTION("translate test strings")
	{
		check_translate(model_path);
	}
}

} // namespace

TEST_CASE("translation_engine_t::translate, live local model", "[i][.real][live_model]")
{
	const auto names = live_targets::model_targets();
	if (names.empty())
		SKIP("no local model installed in " << live_targets::models_directory().string());

	for (const auto & name : names)
	{
		DYNAMIC_SECTION(name)
		{
			run_model(live_targets::models_directory() / name);
		}
	}
}

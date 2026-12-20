#include <catch2/catch_all.hpp>
#include <utility/language_config.hpp>
#include <algorithm>
#include <filesystem>

namespace {

std::vector<language_entry_t> make_languages()
{
	return {
		{ "EN", "English", "eng_Latn", "en_US", codepage_t::windows_1252 },
		{ "ES", "Spanish", "spa_Latn", "es_ES", codepage_t::windows_1252 },
		{ "PT", "Portuguese", "por_Latn", "pt_PT", codepage_t::windows_1252 },
		{ "CS", "Czech", "ces_Latn", "cs_CZ", codepage_t::windows_1250 },
		{ "UK", "Ukrainian", "ukr_Cyrl", "uk_UA", codepage_t::windows_1251 },
		{ "NL", "Dutch", "nld_Latn", "nl_NL", codepage_t::windows_1252 },
		{ "FI", "Finnish", "fin_Latn", "fi_FI", codepage_t::windows_1252 },
	};
}

} // namespace

TEST_CASE("language_config::find_by_code, ES and PT resolve", "[u]")
{
	const auto languages = make_languages();

	const auto * spanish = language_config::find_by_code(languages, "ES");
	REQUIRE(spanish != nullptr);
	REQUIRE(spanish->nllb_code == "spa_Latn");
	REQUIRE(spanish->dictionary_prefix == "es_ES");
	REQUIRE(spanish->codepage == codepage_t::windows_1252);

	const auto * portuguese = language_config::find_by_code(languages, "PT");
	REQUIRE(portuguese != nullptr);
	REQUIRE(portuguese->nllb_code == "por_Latn");
	REQUIRE(portuguese->dictionary_prefix == "pt_PT");
	REQUIRE(portuguese->codepage == codepage_t::windows_1252);
}

TEST_CASE("language_config::find_by_code, unknown code returns nullptr", "[u]")
{
	const auto languages = make_languages();

	REQUIRE(language_config::find_by_code(languages, "ZZ") == nullptr);
}

TEST_CASE("language_config::resolve_codepage, across three codepages", "[u]")
{
	const auto languages = make_languages();

	REQUIRE(language_config::resolve_codepage(languages, "ES") == codepage_t::windows_1252);
	REQUIRE(language_config::resolve_codepage(languages, "PT") == codepage_t::windows_1252);
	REQUIRE(language_config::resolve_codepage(languages, "NL") == codepage_t::windows_1252);
	REQUIRE(language_config::resolve_codepage(languages, "CS") == codepage_t::windows_1250);
	REQUIRE(language_config::resolve_codepage(languages, "UK") == codepage_t::windows_1251);
}

TEST_CASE("language_config::resolve_codepage, unknown code falls back to 1252", "[u]")
{
	const auto languages = make_languages();

	REQUIRE(language_config::resolve_codepage(languages, "ZZ") == codepage_t::windows_1252);
}

TEST_CASE("language_config::resolve_dictionary_prefix, new codes resolve", "[u]")
{
	const auto languages = make_languages();

	REQUIRE(language_config::resolve_dictionary_prefix(languages, "ES") == "es_ES");
	REQUIRE(language_config::resolve_dictionary_prefix(languages, "PT") == "pt_PT");
	REQUIRE(language_config::resolve_dictionary_prefix(languages, "CS") == "cs_CZ");
	REQUIRE(language_config::resolve_dictionary_prefix(languages, "UK") == "uk_UA");
	REQUIRE(language_config::resolve_dictionary_prefix(languages, "NL") == "nl_NL");
	REQUIRE(language_config::resolve_dictionary_prefix(languages, "FI") == "fi_FI");
}

TEST_CASE("language_config::resolve_dictionary_prefix, unknown code returns empty", "[u]")
{
	const auto languages = make_languages();

	REQUIRE(language_config::resolve_dictionary_prefix(languages, "ZZ").empty());
}

TEST_CASE("language_config::load, shipped languages split Portuguese and Spanish by region", "[i]")
{
	const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
	const auto languages = language_config::load((repository_root / "languages.json").string());
	const auto * portugal = language_config::find_by_code(languages, "PT");
	const auto * brazil = language_config::find_by_code(languages, "PT-BR");
	const auto * spain = language_config::find_by_code(languages, "ES");
	const auto * latin_america = language_config::find_by_code(languages, "ES-LA");
	REQUIRE(portugal != nullptr);
	REQUIRE(brazil != nullptr);
	REQUIRE(spain != nullptr);
	REQUIRE(latin_america != nullptr);
	CHECK(portugal->display_name == "Portuguese (Portugal)");
	CHECK(brazil->display_name == "Portuguese (Brazil)");
	CHECK(spain->display_name == "Spanish (Spain)");
	CHECK(latin_america->display_name == "Spanish (Latin America)");
	CHECK(portugal->dictionary_prefix == "pt_PT");
	CHECK(brazil->dictionary_prefix == "pt_BR");
	CHECK(spain->dictionary_prefix == "es_ES");
	CHECK(latin_america->dictionary_prefix == "es_MX");
}

TEST_CASE("language_config::translation_model_index, english is listed like every language", "[u]")
{
const auto languages = make_languages();
REQUIRE(language_config::translation_model_index(languages, "EN") == 0);
REQUIRE(language_config::translation_model_index(languages, "ES") == 1);
REQUIRE(language_config::translation_model_index(languages, "FI") == 6);
}

TEST_CASE("language_config::translation_model_index, unknown code has no index", "[u]")
{
const auto languages = make_languages();
REQUIRE(language_config::translation_model_index(languages, "ZZ") == -1);
}

TEST_CASE("language_config::translation_model_index, reordering the list keeps the selected language", "[u]")
{
const auto languages = make_languages();
auto reordered = languages;
std::reverse(reordered.begin(), reordered.end());
const auto reordered_index = language_config::translation_model_index(reordered, "EN");

REQUIRE(reordered_index != language_config::translation_model_index(languages, "EN"));
REQUIRE(reordered[static_cast<size_t>(reordered_index)].nllb_code == "eng_Latn");
}

TEST_CASE("language_config::resolve_codepage, english resolves to its codepage", "[u]")
{
const auto languages = make_languages();
REQUIRE(language_config::resolve_codepage(languages, "EN") == codepage_t::windows_1252);
}

TEST_CASE("language_config::shipped_languages, same list for every caller", "[i]")
{
const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
const auto languages_path = (repository_root / "languages.json").string();
const auto & first_call = language_config::shipped_languages(languages_path);
const auto & second_call = language_config::shipped_languages(languages_path);
const auto * english = language_config::find_by_code(first_call, "EN");

REQUIRE(&first_call == &second_call);
REQUIRE(english != nullptr);
REQUIRE(english->nllb_code == "eng_Latn");
}

TEST_CASE("language_config::load, shipped languages are stored alphabetically by display name", "[i]")
{
const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
const auto languages = language_config::load((repository_root / "languages.json").string());
REQUIRE(languages.size() > 1);
for (size_t position = 1; position < languages.size(); ++position)
CHECK(languages[position - 1].display_name < languages[position].display_name);
}
TEST_CASE("language_config::load, shipped Turkish row uses Turkish dictionary and Windows-1254", "[i]")
{
const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
const auto languages = language_config::load((repository_root / "languages.json").string());
const auto * turkish = language_config::find_by_code(languages, "TR");
REQUIRE(turkish != nullptr);
CHECK(turkish->display_name == "Turkish");
CHECK(turkish->nllb_code == "tur_Latn");
CHECK(turkish->dictionary_prefix == "tr_TR");
CHECK(turkish->codepage == codepage_t::windows_1254);
}
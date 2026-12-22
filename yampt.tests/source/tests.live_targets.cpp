#include <catch2/catch_all.hpp>
#include <live_targets.hpp>
#include <test_temp.hpp>
#include <algorithm>
#include <fstream>

namespace {

const std::string keyed_json = R"({
	"name": "Keyed", "kind": "simple", "endpoint": "https://example.test/{{deepl_api_host}}",
	"headers": {"Authorization": "Key {{api_key}}"}, "body": {"q": "{{text}}", "t": "{{target_lang_code}}"},
	"response_path": "text",
	"languages": {"en": {"source": "EN", "target": "EN"}, "de": {"source": "DE", "target": "DE"}},
	"settings": [{"key": "api_key", "label": "API Key", "type": "password"}]
})";

const std::string chat_json = R"({
	"name": "Chat", "kind": "chat_completion", "endpoint": "https://example.test/chat",
	"headers": {"Authorization": "Bearer {{api_key}}"}, "body": {"model": "{{model}}"},
	"response_path": "text",
	"settings": [
		{"key": "api_key", "label": "API Key", "type": "password"},
		{"key": "model", "label": "Model", "type": "choice", "choices": ["one", "two"], "default": "one"}
	]
})";

const std::string keyless_json = R"({
	"name": "Free", "kind": "simple", "endpoint": "https://example.test/free", "body": {"q": "{{text}}"},
	"response_path": "text", "settings": []
})";

web_translator_config_t parse_config(const std::string & json, const std::string & identifier)
{
	return web_translator_config::parse_string(json, identifier);
}

bool mentions(const std::vector<std::string> & problems, const std::string & fragment)
{
	return std::any_of(
	    problems.begin(),
	    problems.end(),
	    [&fragment](const std::string & problem)
	{
		return problem.find(fragment) != std::string::npos;
	});
}

std::string replace_text(std::string text, const std::string & from, const std::string & to)
{
	const auto position = text.find(from);
	REQUIRE(position != std::string::npos);
	text.replace(position, from.size(), to);
	return text;
}

void touch_file(const std::filesystem::path & path)
{
	std::filesystem::create_directories(path.parent_path());
	std::ofstream(path).put('x');
}

} // namespace

TEST_CASE("web_translator_config::parse_string, key variable follows the identifier", "[u][live_coverage]")
{
	REQUIRE(live_targets::key_variable(parse_config(chat_json, "chatgpt")) == "YAMPT_KEY_CHATGPT");
	REQUIRE(live_targets::key_variable(parse_config(keyed_json, "google_cloud")) == "YAMPT_KEY_GOOGLE_CLOUD");
	REQUIRE_FALSE(live_targets::needs_key(parse_config(keyless_json, "google_free")));
	REQUIRE(live_targets::key_variable(parse_config(keyless_json, "google_free")).empty());
}

TEST_CASE("web_translator_config::parse_string, valid configs have no coverage problem", "[u][live_coverage]")
{
	REQUIRE(live_targets::config_problems(parse_config(keyed_json, "keyed")).empty());
	REQUIRE(live_targets::config_problems(parse_config(chat_json, "chat")).empty());
	REQUIRE(live_targets::config_problems(parse_config(keyless_json, "free")).empty());
}

TEST_CASE("web_translator_config::parse_string, password setting with another key is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(keyed_json, "\"key\": \"api_key\"", "\"key\": \"token\"");
	REQUIRE(mentions(live_targets::config_problems(parse_config(json, "keyed")), "password setting key is 'token'"));
}

TEST_CASE("web_translator_config::parse_string, chat provider without model choice is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(chat_json, "\"key\": \"model\"", "\"key\": \"variant\"");
	const auto problems = live_targets::config_problems(parse_config(json, "chat"));
	REQUIRE(mentions(problems, "chat provider has no model choice list"));
	REQUIRE(mentions(problems, "choice setting 'variant' is never filled"));
}

TEST_CASE("web_translator_config::parse_string, model default outside the choices is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(chat_json, "\"default\": \"one\"", "\"default\": \"three\"");
	REQUIRE(mentions(live_targets::config_problems(parse_config(json, "chat")), "default of 'model' is not in its choices"));
}

TEST_CASE("web_translator_config::parse_string, unknown template variable is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(keyed_json, "{{text}}", "{{missing_variable}}");
	REQUIRE(mentions(live_targets::config_problems(parse_config(json, "keyed")), "{{missing_variable}}"));
}

TEST_CASE("web_translator_config::parse_string, required text setting is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(
	    keyless_json,
	    "\"settings\": []",
	    "\"settings\": [{\"key\": \"region\", \"label\": \"Region\", \"type\": \"text\"}]");
	REQUIRE(mentions(live_targets::config_problems(parse_config(json, "free")), "required text setting 'region'"));
}

TEST_CASE("web_translator_config::parse_string, unresolved target language is a coverage problem", "[u][live_coverage]")
{
	const auto json = replace_text(keyed_json, "\"de\": {\"source\": \"DE\", \"target\": \"DE\"}", "\"fr\": {\"source\": \"FR\", \"target\": \"FR\"}");
	REQUIRE(mentions(live_targets::config_problems(parse_config(json, "keyed")), "target language 'de' does not resolve"));
}

TEST_CASE("web_translator_config::parse_string, empty endpoint and bad identifier are coverage problems", "[u][live_coverage]")
{
	const auto json = replace_text(keyless_json, "https://example.test/free", "");
	const auto problems = live_targets::config_problems(parse_config(json, "Bad-Name"));
	REQUIRE(mentions(problems, "identifier 'Bad-Name'"));
	REQUIRE(mentions(problems, "empty endpoint"));
}

TEST_CASE("web_translator_config::parse_string, model targets come from the choices list", "[u][live_coverage]")
{
	REQUIRE(live_targets::model_choices(parse_config(chat_json, "chat")) == std::vector<std::string>{ "one", "two" });
	REQUIRE(live_targets::model_choices(parse_config(keyed_json, "keyed")).empty());
}

TEST_CASE("web_translator_config::parse_string, placeholder tokens of the Morrowind strings are found", "[u][live_coverage]")
{
REQUIRE(live_targets::morrowind_strings().size() == 10);
REQUIRE(live_targets::placeholder_tokens("Greetings, %PCName. What") == std::vector<std::string>{ "%PCName" });
REQUIRE(live_targets::placeholder_tokens("heard of @Vivec# and @Ordinators#, %PCName.")
        == std::vector<std::string>{ "@Vivec#", "@Ordinators#", "%PCName" });
REQUIRE(live_targets::placeholder_tokens("no tokens here").empty());
}

TEST_CASE("web_translator_config::parse_string, reply problems name each broken reply", "[u][live_coverage]")
{
translation_suggestion_t reply;
reply.success = true;
reply.text = "Hallo %PCName";
REQUIRE(live_targets::reply_problems("Hi %PCName", reply).empty());
REQUIRE(mentions(live_targets::reply_problems("Hi @Vivec#", reply), "placeholder lost: @Vivec#"));
REQUIRE(mentions(live_targets::reply_problems("Hallo %PCName", reply), "reply equals source"));
reply.text.clear();
REQUIRE(mentions(live_targets::reply_problems("Hi", reply), "empty reply"));
reply.success = false;
reply.error = "denied";
REQUIRE(mentions(live_targets::reply_problems("Hi", reply), "request failed: denied"));
}

TEST_CASE("web_translator_config::parse_string, shared key variable is a coverage problem", "[u][live_coverage]")
{
	const auto first = parse_config(keyed_json, "same");
	const auto second = parse_config(chat_json, "same");
	REQUIRE(mentions(live_targets::key_variable_problems({ first, second }), "YAMPT_KEY_SAME is used by same and same"));
	REQUIRE(live_targets::key_variable_problems({ first, parse_config(chat_json, "other") }).empty());
}

TEST_CASE("web_translator_config::load_all, unloaded provider file is a coverage problem", "[u][live_coverage]")
{
	const auto configs = std::vector<web_translator_config_t>{ parse_config(keyed_json, "keyed") };
	REQUIRE(live_targets::enumeration_problems({ "keyed" }, configs).empty());
	REQUIRE(mentions(live_targets::enumeration_problems({ "keyed", "broken" }, configs), "broken.json is not loaded"));
	REQUIRE(mentions(live_targets::enumeration_problems({}, {}), "no provider config file found"));
}

TEST_CASE("translation_engine_t::load, half installed model folder is a coverage problem", "[i][live_coverage]")
{
	const auto models = test_temp::dir() / "live_targets_models";
	std::filesystem::remove_all(models);
	touch_file(models / "complete" / "sentencepiece.bpe.model");
	std::filesystem::create_directories(models / "complete" / "model");
	touch_file(models / "no_directory" / "sentencepiece.bpe.model");
	std::filesystem::create_directories(models / "no_file" / "model");

	REQUIRE(live_targets::model_folder_names(models) == std::vector<std::string>{ "complete" });
	const auto problems = live_targets::model_folder_problems(models);
	REQUIRE(problems.size() == 2);
	REQUIRE(mentions(problems, "no_directory: sentencepiece.bpe.model without a model folder"));
	REQUIRE(mentions(problems, "no_file: model folder without sentencepiece.bpe.model"));
	std::filesystem::remove_all(models);
}

TEST_CASE("web_translator_config::load_all, every provider file is enumerated", "[i][live_coverage]")
{
	const auto files = live_targets::provider_file_identifiers(live_targets::providers_directory());
	const auto configs = live_targets::provider_targets();
	const auto problems = live_targets::enumeration_problems(files, configs);
	INFO(Catch::Detail::stringify(problems));
	REQUIRE(problems.empty());
	REQUIRE(configs.size() == files.size());
}

TEST_CASE("web_translator_config::load_all, every provider has a key rule and known settings", "[i][live_coverage]")
{
	const auto configs = live_targets::provider_targets();
	REQUIRE_FALSE(configs.empty());
	for (const auto & config : configs)
	{
		const auto problems = live_targets::config_problems(config);
		INFO(Catch::Detail::stringify(problems));
		REQUIRE(problems.empty());
	}
	const auto key_problems = live_targets::key_variable_problems(configs);
	INFO(Catch::Detail::stringify(key_problems));
	REQUIRE(key_problems.empty());
}

TEST_CASE("translation_engine_t::load, every model folder is complete", "[i][live_coverage]")
{
	const auto problems = live_targets::model_folder_problems(live_targets::models_directory());
	INFO(Catch::Detail::stringify(problems));
	REQUIRE(problems.empty());
}

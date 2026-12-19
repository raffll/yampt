#include <catch2/catch_all.hpp>
#include <translator/web_translator.hpp>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>
#include <QEventLoop>
#include <QTimer>

// Live check of the shipped providers, hidden from the normal run.
// Sends real requests, so it needs network access and costs about 2 cents.
// API keys come only from environment variables and are never printed:
//   YAMPT_KEY_DEEPL, YAMPT_KEY_GOOGLE, YAMPT_KEY_OPENAI, YAMPT_KEY_CLAUDE
// A provider without its variable is reported as skipped; google_free needs no key.
//   yampt.tests.exe "[.real]" or yampt.tests.exe "[web_translator_live]"
namespace {
constexpr int request_timeout_milliseconds = 60000;
const std::string target_language = "de";
const std::string model_probe_text = "Hello";

struct live_provider_t
{
	std::string file_name;
	std::string key_variable;
};

const std::vector<live_provider_t> live_providers = { { "google_free.json", "" },
	                                                  { "google.json", "YAMPT_KEY_GOOGLE" },
	                                                  { "deepl.json", "YAMPT_KEY_DEEPL" },
	                                                  { "chatgpt.json", "YAMPT_KEY_OPENAI" },
	                                                  { "claude.json", "YAMPT_KEY_CLAUDE" } };

const std::vector<std::string> morrowind_strings = {
	"Greetings, %PCName. What brings you to Balmora?",
	"I have heard of @Vivec# and his @Ordinators#, %PCName.",
	"The guard says you may enter, %PCName.",
	"Bring me five bottles of @comberry brandy# and I will pay you well.",
	"Welcome to my shop. Take a look at my wares.",
	"The Nerevarine has returned to Morrowind.",
	"You have no business here, outlander.",
	"%PCName, the @Tribunal Temple# needs your help.",
	"I cannot talk now. The ash storm is coming.",
	"Muthsera, have you seen my missing silt strider?"
};

std::string environment_value(const std::string & name)
{
	char * buffer = nullptr;
	size_t length = 0;
	if (_dupenv_s(&buffer, &length, name.c_str()) != 0 || buffer == nullptr)
		return {};

	std::string value(buffer);
	std::free(buffer);
	return value;
}

std::filesystem::path shipped_provider_path(const std::string & file_name)
{
	const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
	return repository_root / "providers" / file_name;
}

std::vector<std::string> placeholder_tokens(const std::string & text)
{
	std::vector<std::string> tokens;
	size_t position = 0;
	while ((position = text.find_first_of("%@", position)) != std::string::npos)
	{
		const auto is_percent = (text[position] == '%');
		const auto end = is_percent ? text.find_first_of(" ,.!?", position) : text.find('#', position);
		const auto length = (end == std::string::npos) ? std::string::npos : end - position + (is_percent ? 0 : 1);
		tokens.push_back(text.substr(position, length));
		position += tokens.back().size();
	}
	return tokens;
}

std::vector<std::string> reply_problems(const std::string & source, const translation_suggestion_t & reply)
{
	if (!reply.success)
		return { "request failed: " + reply.error };

	if (reply.text.empty())
		return { "empty reply" };

	std::vector<std::string> problems;
	if (reply.text == source)
		problems.push_back("reply equals source");

	for (const auto & token : placeholder_tokens(source))
	{
		if (reply.text.find(token) == std::string::npos)
			problems.push_back("placeholder lost: " + token);
	}
	return problems;
}

translation_suggestion_t translate_live(web_translator_t & translator, const std::string & text)
{
	translation_suggestion_t reply;
	reply.error = "timeout";
	QEventLoop loop;
	QObject::connect(
	    &translator,
	    &web_translator_t::translation_finished,
	    &loop,
	    [&reply, &loop](translation_suggestion_t result)
	{
		reply = result;
		loop.quit();
	});
	QTimer::singleShot(request_timeout_milliseconds, &loop, &QEventLoop::quit);
	translator.translate(text, target_language);
	loop.exec();
	return reply;
}

std::vector<std::string> model_choices(const web_translator_config_t & config)
{
	for (const auto & setting : config.settings)
	{
		if (setting.type == setting_type_t::choice)
			return setting.choices;
	}
	return {};
}

int count_failed_strings(web_translator_t & translator)
{
	int failed = 0;
	for (const auto & source : morrowind_strings)
	{
		const auto problems = reply_problems(source, translate_live(translator, source));
		for (const auto & problem : problems)
			std::printf("[live] string \"%s\": %s\n", source.c_str(), problem.c_str());

		if (!problems.empty())
			++failed;
	}
	return failed;
}

int count_failed_models(web_translator_t & translator, const std::string & api_key)
{
	int failed = 0;
	for (const auto & model : model_choices(translator.config()))
	{
		translator.set_provider_settings({ { "api_key", api_key }, { "model", model } });
		const auto reply = translate_live(translator, model_probe_text);
		const auto problems = reply_problems(model_probe_text, reply);
		std::printf("[live] %s model %s: %s\n", translator.config().identifier.c_str(), model.c_str(),
		            problems.empty() ? "ok" : problems.front().c_str());
		if (!problems.empty())
			++failed;
	}
	return failed;
}

int run_provider(const live_provider_t & provider)
{
	const auto api_key = environment_value(provider.key_variable);
	const auto config = web_translator_config::load_single(shipped_provider_path(provider.file_name).string());
	web_translator_t translator(config);
	translator.set_provider_settings({ { "api_key", api_key } });
	const auto failed_strings = count_failed_strings(translator);
	const auto failed_models = count_failed_models(translator, api_key);
	std::printf("[live] %s: strings_failed=%d of %zu, models_failed=%d of %zu\n", config.identifier.c_str(),
	            failed_strings, morrowind_strings.size(), failed_models, model_choices(config).size());
	return failed_strings + failed_models;
}
} // namespace

TEST_CASE("web_translator_t::translate, live providers with real requests", "[i][.real][web_translator_live]")
{
	for (const auto & provider : live_providers)
	{
		if (!provider.key_variable.empty() && environment_value(provider.key_variable).empty())
		{
			std::printf("[live] %s: skipped, %s not set\n", provider.file_name.c_str(), provider.key_variable.c_str());
			continue;
		}

		INFO(provider.file_name);
		CHECK(run_provider(provider) == 0);
	}
}

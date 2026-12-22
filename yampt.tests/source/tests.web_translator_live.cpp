#include <catch2/catch_all.hpp>
#include <live_targets.hpp>
#include <translator/web_translator.hpp>
#include <string>
#include <unordered_map>

namespace {

std::string read_key(const web_translator_config_t & config)
{
	const auto variable = live_targets::key_variable(config);
	if (variable.empty())
		return {};

	auto key = live_targets::environment_value(variable);
	if (key.empty())
		SKIP(variable << " not set");
	return key;
}

std::string default_model(const web_translator_config_t & config)
{
	for (const auto & setting : config.settings)
	{
		if (setting.type == setting_type_t::choice && setting.key == "model")
			return setting.default_value;
	}
	return {};
}

std::unordered_map<std::string, std::string> provider_settings(
    const web_translator_config_t & config,
    const std::string & key)
{
	std::unordered_map<std::string, std::string> settings;
	if (live_targets::needs_key(config))
		settings["api_key"] = key;
	const auto model = default_model(config);
	if (!model.empty())
		settings["model"] = model;
	return settings;
}

void check_translation(web_translator_t & translator)
{
	const auto reply = live_targets::translate_live(translator, live_targets::probe_text());
	INFO(translator.config().identifier);
	CAPTURE(live_targets::probe_text(), reply.text, reply.error);
	CHECK(reply.success);
	CHECK(reply.error.empty());
	CHECK_FALSE(reply.text.empty());
	CHECK(reply.text != live_targets::probe_text());
}

void check_morrowind_strings(web_translator_t & translator)
{
	for (const auto & source : live_targets::morrowind_strings())
	{
		const auto reply = live_targets::translate_live(translator, source);
		const auto problems = live_targets::reply_problems(source, reply);
		CAPTURE(source, reply.text, reply.error);
		INFO(Catch::Detail::stringify(problems));
		CHECK(problems.empty());
	}
}

void check_every_model(web_translator_t & translator, const std::string & key)
{
	for (const auto & model : live_targets::model_choices(translator.config()))
	{
		DYNAMIC_SECTION("model " << model)
		{
			translator.set_provider_settings({ { "api_key", key }, { "model", model } });
			INFO(model);
			check_translation(translator);
		}
	}
}

void check_invalid_key(const web_translator_config_t & config)
{
	web_translator_t translator(config);
	translator.set_provider_settings(provider_settings(config, live_targets::invalid_key()));
	const auto reply = live_targets::translate_live(translator, live_targets::probe_text());
	CAPTURE(reply.text, reply.error);
	CHECK_FALSE(reply.success);
	CHECK_FALSE(reply.error.empty());
	CHECK(reply.text.empty());
}

void run_provider(const web_translator_config_t & config)
{
	const auto key = read_key(config);
	web_translator_t translator(config);
	translator.set_provider_settings(provider_settings(config, key));
	if (live_targets::model_choices(config).empty())
	{
		SECTION("translate")
		{
			check_translation(translator);
		}
	}
	SECTION("morrowind strings")
	{
		check_morrowind_strings(translator);
	}
	check_every_model(translator, key);
	if (live_targets::needs_key(config))
	{
		SECTION("invalid key")
		{
			check_invalid_key(config);
		}
	}
}

} // namespace

TEST_CASE("web_translator_t::translate, live provider", "[i][.real][live_provider]")
{
	for (const auto & config : live_targets::provider_targets())
	{
		DYNAMIC_SECTION(config.identifier)
		{
			run_provider(config);
		}
	}
}

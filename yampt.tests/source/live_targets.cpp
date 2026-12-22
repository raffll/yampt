#include "live_targets.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>
#include <QEventLoop>
#include <QTimer>
#include <windows.h>

namespace live_targets {
namespace {

constexpr int request_timeout_milliseconds = 60000;
constexpr std::string_view key_prefix = "YAMPT_KEY_";
constexpr std::string_view key_setting = "api_key";
constexpr std::string_view model_setting = "model";
const std::set<std::string> template_variables = { "text",        "target_lang",      "target_lang_code",
	                                               "source_lang", "source_lang_code", "deepl_api_host" };

bool is_identifier_character(char character)
{
	return std::islower(static_cast<unsigned char>(character)) || std::isdigit(static_cast<unsigned char>(character)) ||
	       character == '_';
}

std::string upper_case(const std::string & text)
{
	std::string result = text;
	std::transform(
	    result.begin(),
	    result.end(),
	    result.begin(),
	    [](unsigned char character)
	{
		return static_cast<char>(std::toupper(character));
	});
	return result;
}

std::vector<std::string> template_names(const std::string & text)
{
	std::vector<std::string> names;
	size_t position = 0;
	while ((position = text.find("{{", position)) != std::string::npos)
	{
		const auto end = text.find("}}", position);
		if (end == std::string::npos)
			break;

		names.push_back(text.substr(position + 2, end - position - 2));
		position = end + 2;
	}
	return names;
}

std::vector<std::string> template_texts(const web_translator_config_t & config)
{
	std::vector<std::string> texts = { config.endpoint };
	for (const auto & [header_name, header_value] : config.headers)
		texts.push_back(header_value);
	for (const auto & [field_name, field_value] : config.body_fields)
		texts.push_back(field_value);
	return texts;
}

std::vector<std::string> template_problems(const web_translator_config_t & config)
{
	std::set<std::string> known = template_variables;
	for (const auto & setting : config.settings)
		known.insert(setting.key);

	std::vector<std::string> problems;
	for (const auto & text : template_texts(config))
	{
		for (const auto & name : template_names(text))
		{
			if (!known.contains(name))
				problems.push_back(config.identifier + ": unknown template variable {{" + name + "}}");
		}
	}
	return problems;
}

std::vector<std::string> setting_problems(const provider_setting_t & setting, const std::string & identifier)
{
	std::vector<std::string> problems;
	if (setting.type == setting_type_t::password && setting.key != key_setting)
		problems.push_back(identifier + ": password setting key is '" + setting.key + "', the suite fills only api_key");
	if (setting.type == setting_type_t::text && setting.required)
		problems.push_back(identifier + ": required text setting '" + setting.key + "' is never filled by the suite");
	if (setting.type != setting_type_t::choice)
		return problems;

	if (setting.key != model_setting)
		problems.push_back(identifier + ": choice setting '" + setting.key + "' is never filled by the suite");
	if (setting.choices.empty())
		problems.push_back(identifier + ": choice setting '" + setting.key + "' has no choices");
	if (std::find(setting.choices.begin(), setting.choices.end(), setting.default_value) == setting.choices.end())
		problems.push_back(identifier + ": default of '" + setting.key + "' is not in its choices");
	return problems;
}

std::vector<std::string> language_problems(const web_translator_config_t & config)
{
	std::vector<std::string> problems;
	if (config.languages.empty())
		return problems;

	if (!web_translator_config::target_language_code(config, target_language()))
		problems.push_back(config.identifier + ": target language '" + target_language() + "' does not resolve");
	if (!web_translator_config::source_language_code(config, "en"))
		problems.push_back(config.identifier + ": source language 'en' does not resolve");
	return problems;
}

std::vector<std::string> structure_problems(const web_translator_config_t & config)
{
	std::vector<std::string> problems;
	if (config.identifier.empty() || !std::all_of(config.identifier.begin(), config.identifier.end(), is_identifier_character))
		problems.push_back("identifier '" + config.identifier + "' is not lowercase letters, digits and underscores");
	if (config.display_name.empty())
		problems.push_back(config.identifier + ": empty name");
	if (config.endpoint.empty())
		problems.push_back(config.identifier + ": empty endpoint");
	if (config.response_path.empty())
		problems.push_back(config.identifier + ": empty response_path");

	const auto password_count = std::count_if(
	    config.settings.begin(),
	    config.settings.end(),
	    [](const provider_setting_t & setting)
	{
		return setting.type == setting_type_t::password;
	});
	if (password_count > 1)
		problems.push_back(config.identifier + ": more than one password setting");
	if (config.kind == provider_kind_t::chat_completion && model_choices(config).empty())
		problems.push_back(config.identifier + ": chat provider has no model choice list");
	return problems;
}

bool has_sentencepiece_file(const std::filesystem::path & folder)
{
	return std::filesystem::exists(folder / "sentencepiece.bpe.model");
}

bool has_model_folder(const std::filesystem::path & folder)
{
	return std::filesystem::is_directory(folder / "model");
}

} // namespace

const std::string & target_language()
{
	static const std::string language = "de";
	return language;
}

const std::string & probe_text()
{
	static const std::string text = "Hello";
	return text;
}

const std::string & invalid_key()
{
	static const std::string key = "yampt-invalid-key";
	return key;
}

std::filesystem::path providers_directory()
{
	const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
	return repository_root / "providers";
}

std::filesystem::path models_directory()
{
	std::wstring buffer(MAX_PATH, L'\0');
	const auto length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
	buffer.resize(length);
	return std::filesystem::path(buffer).parent_path() / "models";
}

std::vector<std::string> provider_file_identifiers(const std::filesystem::path & directory)
{
	std::vector<std::string> identifiers;
	if (!std::filesystem::is_directory(directory))
		return identifiers;

	for (const auto & entry : std::filesystem::directory_iterator(directory))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".json")
			identifiers.push_back(entry.path().stem().string());
	}
	std::sort(identifiers.begin(), identifiers.end());
	return identifiers;
}

std::vector<web_translator_config_t> provider_targets()
{
	auto configs = web_translator_config::load_all(providers_directory().string());
	std::sort(
	    configs.begin(),
	    configs.end(),
	    [](const web_translator_config_t & left, const web_translator_config_t & right)
	{
		return left.identifier < right.identifier;
	});
	return configs;
}

std::vector<std::string> model_folder_names(const std::filesystem::path & directory)
{
	std::vector<std::string> names;
	if (!std::filesystem::is_directory(directory))
		return names;

	for (const auto & entry : std::filesystem::directory_iterator(directory))
	{
		if (entry.is_directory() && has_sentencepiece_file(entry.path()) && has_model_folder(entry.path()))
			names.push_back(entry.path().filename().string());
	}
	std::sort(names.begin(), names.end());
	return names;
}

std::vector<std::string> model_targets()
{
	return model_folder_names(models_directory());
}

bool needs_key(const web_translator_config_t & config)
{
	return std::any_of(
	    config.settings.begin(),
	    config.settings.end(),
	    [](const provider_setting_t & setting)
	{
		return setting.type == setting_type_t::password;
	});
}

std::string key_variable(const web_translator_config_t & config)
{
	if (!needs_key(config))
		return {};

	return std::string(key_prefix) + upper_case(config.identifier);
}

std::vector<std::string> model_choices(const web_translator_config_t & config)
{
	for (const auto & setting : config.settings)
	{
		if (setting.type == setting_type_t::choice && setting.key == model_setting)
			return setting.choices;
	}
	return {};
}

std::vector<std::string> config_problems(const web_translator_config_t & config)
{
	auto problems = structure_problems(config);
	for (const auto & setting : config.settings)
	{
		const auto found = setting_problems(setting, config.identifier);
		problems.insert(problems.end(), found.begin(), found.end());
	}
	const auto language_found = language_problems(config);
	problems.insert(problems.end(), language_found.begin(), language_found.end());
	const auto template_found = template_problems(config);
	problems.insert(problems.end(), template_found.begin(), template_found.end());
	return problems;
}

std::vector<std::string> enumeration_problems(
    const std::vector<std::string> & file_identifiers,
    const std::vector<web_translator_config_t> & configs)
{
	std::vector<std::string> problems;
	if (file_identifiers.empty())
		problems.push_back("no provider config file found");

	std::set<std::string> loaded;
	for (const auto & config : configs)
	{
		if (!loaded.insert(config.identifier).second)
			problems.push_back("provider " + config.identifier + " is loaded twice");
	}
	for (const auto & identifier : file_identifiers)
	{
		if (!loaded.contains(identifier))
			problems.push_back("provider file " + identifier + ".json is not loaded (unreadable or empty name)");
	}
	return problems;
}

std::vector<std::string> key_variable_problems(const std::vector<web_translator_config_t> & configs)
{
	std::map<std::string, std::string> owner_by_variable;
	std::vector<std::string> problems;
	for (const auto & config : configs)
	{
		const auto variable = key_variable(config);
		if (variable.empty())
			continue;

		const auto [owner, inserted] = owner_by_variable.emplace(variable, config.identifier);
		if (!inserted)
			problems.push_back(variable + " is used by " + owner->second + " and " + config.identifier);
	}
	return problems;
}

std::vector<std::string> model_folder_problems(const std::filesystem::path & directory)
{
	std::vector<std::string> problems;
	if (!std::filesystem::is_directory(directory))
		return problems;

	for (const auto & entry : std::filesystem::directory_iterator(directory))
	{
		if (!entry.is_directory())
			continue;

		const auto name = entry.path().filename().string();
		if (has_sentencepiece_file(entry.path()) && !has_model_folder(entry.path()))
			problems.push_back(name + ": sentencepiece.bpe.model without a model folder");
		if (!has_sentencepiece_file(entry.path()) && has_model_folder(entry.path()))
			problems.push_back(name + ": model folder without sentencepiece.bpe.model");
	}
	return problems;
}

const std::vector<std::string> & morrowind_strings()
{
static const std::vector<std::string> strings = {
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
return strings;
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
	translator.translate(text, target_language());
	loop.exec();
	return reply;
}

} // namespace live_targets

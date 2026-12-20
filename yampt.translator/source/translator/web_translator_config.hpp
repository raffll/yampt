#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

enum class body_format_t
{
	json,
	form,
	query
};

enum class provider_kind_t
{
	simple,
	chat_completion
};

enum class message_style_t
{
	openai,
	anthropic
};

enum class setting_type_t
{
	password,
	text,
	choice
};

struct provider_setting_t
{
	std::string key;
	std::string label;
	setting_type_t type = setting_type_t::text;
	std::vector<std::string> choices;
	std::string default_value;
	bool required = true;
};

struct provider_language_t
{
	std::string source_code;
	std::string target_code;
};

struct web_translator_config_t
{
	std::string identifier;
	std::string display_name;
	std::string endpoint;
	body_format_t body_format = body_format_t::json;
	provider_kind_t kind = provider_kind_t::simple;
	message_style_t message_style = message_style_t::openai;
	std::unordered_map<std::string, std::string> headers;
	std::unordered_map<std::string, std::string> body_fields;
	std::string response_path;
	std::string system_prompt;
	std::string models_endpoint;
	std::string models_path;
	std::string models_id_key;
	int quota_limit = 0;
	std::vector<provider_setting_t> settings;
	std::unordered_map<std::string, provider_language_t> languages;
};

namespace web_translator_config {

const std::string & default_system_prompt();

std::vector<web_translator_config_t> load_all(const std::string & providers_dir);
web_translator_config_t load_single(const std::string & json_path);
web_translator_config_t parse_string(const std::string & json_content, const std::string & identifier);
std::optional<std::string> target_language_code(
    const web_translator_config_t & config,
    const std::string & language_code);
std::optional<std::string> source_language_code(
    const web_translator_config_t & config,
    const std::string & language_code);

} // namespace web_translator_config

#pragma once
#include <translator/web_translator.hpp>
#include <filesystem>
#include <string>
#include <vector>

namespace live_targets {

const std::string & target_language();
const std::string & probe_text();
const std::string & invalid_key();

std::filesystem::path providers_directory();
std::filesystem::path models_directory();

std::vector<std::string> provider_file_identifiers(const std::filesystem::path & directory);
std::vector<web_translator_config_t> provider_targets();
std::vector<std::string> model_folder_names(const std::filesystem::path & directory);
std::vector<std::string> model_targets();

bool needs_key(const web_translator_config_t & config);
std::string key_variable(const web_translator_config_t & config);
std::vector<std::string> model_choices(const web_translator_config_t & config);

std::vector<std::string> config_problems(const web_translator_config_t & config);
std::vector<std::string> enumeration_problems(
    const std::vector<std::string> & file_identifiers,
    const std::vector<web_translator_config_t> & configs);
std::vector<std::string> key_variable_problems(const std::vector<web_translator_config_t> & configs);
std::vector<std::string> model_folder_problems(const std::filesystem::path & directory);

const std::vector<std::string> & morrowind_strings();
std::vector<std::string> placeholder_tokens(const std::string & text);
std::vector<std::string> reply_problems(const std::string & source, const translation_suggestion_t & reply);

std::string environment_value(const std::string & name);
translation_suggestion_t translate_live(web_translator_t & translator, const std::string & text);

} // namespace live_targets

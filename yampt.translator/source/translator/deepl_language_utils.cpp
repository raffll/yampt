#include "deepl_language_utils.hpp"
#include <array>
#include <string_view>
#include <utility/string_utils.hpp>

namespace deepl_language_utils {

namespace {

struct language_mapping_t
{
std::string_view yampt_code;
std::string_view deepl_code;
};

constexpr std::array source_languages = std::to_array<language_mapping_t>({
    { "bg", "BG" }, { "cs", "CS" }, { "da", "DA" }, { "de", "DE" }, { "en", "EN" }, { "es", "ES" }, { "fi", "FI" },
    { "fr", "FR" }, { "hu", "HU" }, { "it", "IT" }, { "nb", "NB" }, { "nl", "NL" }, { "pl", "PL" }, { "pt", "PT" },
    { "ro", "RO" }, { "ru", "RU" }, { "sk", "SK" }, { "sl", "SL" }, { "sv", "SV" }, { "uk", "UK" },
});

constexpr std::array target_languages = std::to_array<language_mapping_t>({
    { "bg", "BG" },    { "cs", "CS" }, { "da", "DA" }, { "de", "DE" }, { "en", "EN-US" }, { "es", "ES" }, { "fi", "FI" },
    { "fr", "FR" },    { "hu", "HU" }, { "it", "IT" }, { "nb", "NB" }, { "nl", "NL" },    { "pl", "PL" }, { "pt", "PT-PT" },
    { "ro", "RO" },    { "ru", "RU" }, { "sk", "SK" }, { "sl", "SL" }, { "sv", "SV" },    { "uk", "UK" },
});

template <typename table_t>
std::optional<std::string> find_code(const table_t & table, const std::string & language_code)
{
const auto lowercase_code = string_utils::to_lower(language_code);
for (const auto & mapping : table)
{
if (mapping.yampt_code == lowercase_code)
return std::string(mapping.deepl_code);
}

return std::nullopt;
}

} // namespace

std::optional<std::string> target_language_code(const std::string & language_code)
{
return find_code(target_languages, language_code);
}

std::optional<std::string> source_language_code(const std::string & language_code)
{
return find_code(source_languages, language_code);
}

} // namespace deepl_language_utils
#pragma once
#include <optional>
#include <string>

namespace deepl_language_utils {

std::optional<std::string> target_language_code(const std::string & language_code);
std::optional<std::string> source_language_code(const std::string & language_code);

} // namespace deepl_language_utils
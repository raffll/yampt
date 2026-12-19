#include "deepl_host_utils.hpp"
#include <string_view>
#include <utility/string_utils.hpp>
namespace deepl_host_utils {
namespace {
constexpr std::string_view free_key_suffix = ":fx";
constexpr std::string_view free_host = "api-free.deepl.com";
constexpr std::string_view paid_host = "api.deepl.com";
} // namespace
std::string api_host(const std::string & api_key)
{
	const auto trimmed_key = string_utils::trim(api_key);
	const bool is_free_key = trimmed_key.size() >= free_key_suffix.size() &&
	                         trimmed_key.compare(trimmed_key.size() - free_key_suffix.size(), free_key_suffix.size(), free_key_suffix) == 0;
	return std::string(is_free_key ? free_host : paid_host);
}
} // namespace deepl_host_utils

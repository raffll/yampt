#pragma once
#include <array>
#include <string_view>
namespace openmw_file_types {
constexpr std::array stub_suffixes = {
	std::string_view { ".omwgame.esp" },
	std::string_view { ".omwaddon.esp" },
	std::string_view { ".omwscripts.esp" },
};
} // namespace openmw_file_types

#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
namespace merge_matrix_cell_effective {
struct environment_t
{
	std::string content;
	std::vector<uint64_t> identities;
};
using extractor_t = std::function<std::optional<std::string>(const environment_t &)>;
std::map<std::string, std::vector<std::string>> carry_groups();
environment_t apply_over(const environment_t & previous, const environment_t & current);
std::vector<environment_t> build_chain(
    const std::vector<std::string> & contents,
    const std::vector<std::vector<uint64_t>> & identities);
extractor_t header_extractor(const std::string & sub_type);
extractor_t water_extractor();
extractor_t owner_extractor(uint64_t identity);
extractor_t reference_rest_extractor(uint64_t identity);
extractor_t deleted_extractor(uint64_t identity);
extractor_t marker_extractor(uint64_t identity);
extractor_t orphan_marker_extractor();
} // namespace merge_matrix_cell_effective

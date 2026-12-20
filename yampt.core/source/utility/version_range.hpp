#pragma once
#include <cstddef>
#include <vector>

namespace version_range {
std::vector<size_t> intermediate_indices_descending(size_t version_count);
std::vector<size_t> non_first_indices_descending(size_t version_count);
}

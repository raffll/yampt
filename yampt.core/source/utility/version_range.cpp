#include "version_range.hpp"

static std::vector<size_t> indices_descending(size_t highest_index)
{
	std::vector<size_t> indices;
	for (auto index = highest_index; index >= 1; --index)
		indices.push_back(index);
	return indices;
}

std::vector<size_t> version_range::intermediate_indices_descending(size_t version_count)
{
	if (version_count < 3)
		return {};

	return indices_descending(version_count - 2);
}

std::vector<size_t> version_range::non_first_indices_descending(size_t version_count)
{
	if (version_count < 2)
		return {};

	return indices_descending(version_count - 1);
}

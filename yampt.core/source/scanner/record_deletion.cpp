#include "record_deletion.hpp"
#include "record_text_equality.hpp"
#include <algorithm>
namespace record_deletion {
namespace {
constexpr const char * deletion_sub_type = "DELE";
constexpr const char * reference_start_sub_type = "FRMR";
}
bool is_deleted(const std::string & content)
{
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
	{
		if (entry.type == reference_start_sub_type)
			return false;

		if (entry.type == deletion_sub_type)
			return true;
	}
	return false;
}
bool any_deleted(const std::vector<std::string> & versions)
{
	return std::any_of(versions.begin(), versions.end(), is_deleted);
}
std::optional<size_t> latest_changer(const std::string & rec_type, const std::vector<std::string> & versions)
{
	for (size_t version_idx = versions.size(); version_idx > 1; --version_idx)
	{
		if (!record_text_equality::records_equal_by_text(rec_type, { versions[version_idx - 1], versions.front() }))
			return version_idx - 1;
	}
	return std::nullopt;
}
merge_input_t without_deleted(const merge_input_t & input)
{
	merge_input_t result;
	result.rec_type = input.rec_type;
	result.record_id = input.record_id;
	for (size_t version_idx = 0; version_idx < input.version_contents.size(); ++version_idx)
	{
		if (version_idx > 0 && is_deleted(input.version_contents[version_idx]))
			continue;

		if (input.patch_version_indices.count(version_idx))
			result.patch_version_indices.insert(result.version_contents.size());
		if (version_idx < input.ref_identities.size())
			result.ref_identities.push_back(input.ref_identities[version_idx]);
		result.version_contents.push_back(input.version_contents[version_idx]);
	}
	return result;
}
} // namespace record_deletion

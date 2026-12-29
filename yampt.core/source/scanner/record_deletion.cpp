#include "record_deletion.hpp"
#include "record_text_equality.hpp"
#include "../decoder/record_header_flags.hpp"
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
static merge_result_t with_presence_flags(const merge_input_t & input, const merge_result_t & result)
{
	const auto & versions = input.version_contents;
	if (versions.size() < 2)
		return result;
	const auto latest = latest_changer(input.rec_type, versions);
	const auto & source = latest ? versions[*latest] : versions.front();
	const uint32_t wanted = record_header_flags::read_flags(source) & record_header_flags::presence_bits;
	const uint32_t current = record_header_flags::read_flags(result.content);
	if ((current & record_header_flags::presence_bits) == wanted)
		return result;
	auto content = result.content;
	record_header_flags::write_flags(content, (current & ~record_header_flags::presence_bits) | wanted);
	return { !record_text_equality::records_equal_by_text(input.rec_type, { content, versions.back() }), content };
}
static merge_result_t merge_presence_unit_versions(const merge_input_t & input, version_merge_t merge_versions)
{
	if (!any_deleted(input.version_contents))
		return merge_versions(input);

	const auto & versions = input.version_contents;
	const auto latest = latest_changer(input.rec_type, versions);
	if (!latest)
		return { false, versions.back() };

	if (is_deleted(versions[*latest]))
		return { *latest + 1 != versions.size(), versions[*latest] };

	return merge_versions(without_deleted(input));
}
merge_result_t merge_as_presence_unit(const merge_input_t & input, version_merge_t merge_versions)
{
	return with_presence_flags(input, merge_presence_unit_versions(input, merge_versions));
}
} // namespace record_deletion

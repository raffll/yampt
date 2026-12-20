#include "merge_reason.hpp"
#include "sub_record_merge.hpp"
#include <algorithm>
#include <map>
#include <string_view>

namespace
{
constexpr std::string_view same_as_winner_text = "same as winner";

using version_sequences_t = std::vector<sub_record_sequence_t>;
using type_list_t = std::vector<std::string>;

struct merged_position_t
{
	const sub_record_entry_t & merged_entry;
	size_t occurrence;
};

bool contains_entry(const sub_record_sequence_t & sequence, const sub_record_entry_t & target)
{
	return std::find(sequence.begin(), sequence.end(), target) != sequence.end();
}

std::vector<size_t> latest_exact_source(const version_sequences_t & versions, const sub_record_entry_t & merged_entry)
{
	const size_t winner_index = versions.size() - 1;
	for (size_t version = winner_index; version-- > 0;)
	{
		if (contains_entry(versions[version], merged_entry))
			return { version };
	}

	return {};
}

bool shares_changed_bytes(const std::string & merged_bytes, const std::string & candidate, const std::string & winner)
{
	if (candidate.size() != merged_bytes.size() || winner.size() != merged_bytes.size())
		return false;

	for (size_t offset = 0; offset < merged_bytes.size(); ++offset)
	{
		if (merged_bytes[offset] != winner[offset] && merged_bytes[offset] == candidate[offset])
			return true;
	}

	return false;
}

std::vector<size_t> field_sources(const version_sequences_t & versions, const merged_position_t & position)
{
	const auto & merged_type = position.merged_entry.type;
	const size_t winner_index = versions.size() - 1;
	const int winner_slot =
	    sub_record_merge_t::find_by_type_and_occurrence(versions[winner_index], merged_type, position.occurrence);
	if (winner_slot < 0)
		return {};

	const auto & winner_bytes = versions[winner_index][winner_slot].data;
	std::vector<size_t> sources;
	for (size_t version = 1; version < winner_index; ++version)
	{
		const int slot =
		    sub_record_merge_t::find_by_type_and_occurrence(versions[version], merged_type, position.occurrence);
		if (slot < 0)
			continue;

		if (shares_changed_bytes(position.merged_entry.data, versions[version][slot].data, winner_bytes))
			sources.push_back(version);
	}

	return sources;
}

void add_type(type_list_t & types, const std::string & type)
{
	if (std::find(types.begin(), types.end(), type) == types.end())
		types.push_back(type);
}

std::map<size_t, type_list_t> collect_types_by_version(
    const version_sequences_t & versions,
    const sub_record_sequence_t & merged)
{
	std::map<size_t, type_list_t> types_by_version;
	std::map<std::string, size_t> occurrence_counts;

	for (const auto & merged_entry : merged)
	{
		const size_t occurrence = occurrence_counts[merged_entry.type]++;
		if (contains_entry(versions.back(), merged_entry))
			continue;

		auto sources = latest_exact_source(versions, merged_entry);
		if (sources.empty())
			sources = field_sources(versions, { merged_entry, occurrence });

		for (const auto version : sources)
			add_type(types_by_version[version], merged_entry.type);
	}

	return types_by_version;
}

std::string join_types(const type_list_t & types)
{
	std::string joined;
	for (const auto & type : types)
	{
		if (!joined.empty())
			joined += "/";

		joined += type;
	}

	return joined;
}
} // namespace

std::string merge_reason::describe(const merge_reason_input_t & input)
{
	if (input.version_contents.size() < 2)
		return std::string(same_as_winner_text);

	version_sequences_t versions;
	for (const auto & content : input.version_contents)
		versions.push_back(sub_record_merge_t::parse_sub_records(content));

	const auto merged = sub_record_merge_t::parse_sub_records(input.merged_content);
	const auto types_by_version = collect_types_by_version(versions, merged);

	std::string reason;
	for (const auto & [version, types] : types_by_version)
	{
		if (!reason.empty())
			reason += "; ";

		reason += join_types(types) + ": " + input.plugin_names[version];
	}

	if (reason.empty())
		return std::string(same_as_winner_text);

	return reason;
}

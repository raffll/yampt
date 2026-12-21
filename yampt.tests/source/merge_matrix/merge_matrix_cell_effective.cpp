#include "merge_matrix/merge_matrix_cell_effective.hpp"
#include <scanner/sub_record_merge.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <set>
#include <stdexcept>
namespace merge_matrix_cell_effective {
namespace {
const std::string owner_sub_type = "ANAM";
const std::string deleted_sub_type = "DELE";
const std::string moved_marker_sub_type = "MVRF";
const std::string moved_destination_sub_type = "CNDT";
const std::string reference_sub_type = "FRMR";
const std::string cell_record_type = "CELL";
const std::string no_marker_text = "none";
const std::string alive_text = "alive";
const std::string deleted_text = "deleted";
struct indexed_cell_t
{
	cell_partition_t parts;
	std::vector<uint64_t> identities;
};
indexed_cell_t parse_environment(const environment_t & environment)
{
	indexed_cell_t indexed { sub_record_merge_t::partition_cell(environment.content), environment.identities };
	if (indexed.parts.groups.size() != indexed.identities.size())
		throw std::logic_error("matrix cell environment needs one identity per reference group");

	return indexed;
}
bool is_member(const sub_record_entry_t & entry, const std::vector<std::string> & members)
{
	return std::find(members.begin(), members.end(), entry.type) != members.end();
}
bool has_member(const sub_record_sequence_t & header, const std::vector<std::string> & members)
{
	return std::any_of(header.begin(), header.end(), [&members](const sub_record_entry_t & entry) { return is_member(entry, members); });
}
void carry_members(sub_record_sequence_t & target, const sub_record_sequence_t & previous_header, const std::vector<std::string> & members)
{
	for (const auto & entry : previous_header)
	{
		if (is_member(entry, members))
			target.push_back(entry);
	}
}
void inherit_groups(indexed_cell_t & current, const indexed_cell_t & previous)
{
	const std::set<uint64_t> present(current.identities.begin(), current.identities.end());
	for (size_t index = 0; index < previous.parts.groups.size(); ++index)
	{
		if (present.count(previous.identities[index]) != 0)
			continue;

		current.parts.groups.push_back(previous.parts.groups[index]);
		current.identities.push_back(previous.identities[index]);
	}
}
environment_t serialize_environment(const indexed_cell_t & indexed, const std::string & record_source)
{
	sub_record_sequence_t entries = indexed.parts.header;
	for (const auto & group : indexed.parts.groups)
		entries.insert(entries.end(), group.sub_records.begin(), group.sub_records.end());

	return { sub_record_merge_t::reconstruct_record(record_source, entries), indexed.identities };
}
const frmr_group_t * find_group(const indexed_cell_t & indexed, uint64_t identity)
{
	for (size_t index = 0; index < indexed.parts.groups.size(); ++index)
	{
		if (indexed.identities[index] == identity)
			return &indexed.parts.groups[index];
	}
	return nullptr;
}
std::string serialize_entries(const sub_record_sequence_t & entries, const std::set<std::string> & skipped_types)
{
	std::string text;
	for (const auto & entry : entries)
	{
		if (skipped_types.count(entry.type) == 0)
			text += sub_record_merge_t::serialize_sub_record(entry);
	}
	return text;
}
std::optional<std::string> find_entry_data(const frmr_group_t & group, const std::string & sub_type)
{
	for (const auto & entry : group.sub_records)
	{
		if (entry.type == sub_type)
			return entry.data;
	}
	return std::nullopt;
}
} // namespace
std::map<std::string, std::vector<std::string>> carry_groups()
{
	std::map<std::string, std::vector<std::string>> groups;
	const auto * behavior = find_record_behavior(cell_record_type);
	for (size_t rule_index = 0; behavior && rule_index < behavior->sub_rule_count; ++rule_index)
	{
		const auto & rule = behavior->sub_rules[rule_index];
		if (has_flag(rule.flags, sub_rule_flag_t::carry_over))
			groups[rule.carry_group].push_back(rule.sub_type);
	}
	return groups;
}
environment_t apply_over(const environment_t & previous, const environment_t & current)
{
	const auto before = parse_environment(previous);
	auto after = parse_environment(current);
	for (const auto & [group_name, members] : carry_groups())
	{
		if (!has_member(after.parts.header, members) && has_member(before.parts.header, members))
			carry_members(after.parts.header, before.parts.header, members);
	}
	inherit_groups(after, before);
	return serialize_environment(after, current.content);
}
std::vector<environment_t> build_chain(
    const std::vector<std::string> & contents,
    const std::vector<std::vector<uint64_t>> & identities)
{
	std::vector<environment_t> chain;
	for (size_t version = 0; version < contents.size(); ++version)
	{
		const environment_t current { contents[version], identities[version] };
		chain.push_back(version == 0 ? current : apply_over(chain.back(), current));
	}
	return chain;
}
extractor_t header_extractor(const std::string & sub_type)
{
	return [sub_type](const environment_t & environment) -> std::optional<std::string>
	{
		for (const auto & entry : sub_record_merge_t::partition_cell(environment.content).header)
		{
			if (entry.type == sub_type)
				return entry.data;
		}
		return std::nullopt;
	};
}
extractor_t water_extractor()
{
	const auto members = carry_groups().at("water");
	return [members](const environment_t & environment) -> std::optional<std::string>
	{
		std::string text;
		for (const auto & entry : sub_record_merge_t::partition_cell(environment.content).header)
		{
			if (is_member(entry, members))
				text += entry.type + ":" + entry.data + ";";
		}
		return text.empty() ? std::nullopt : std::optional<std::string>(text);
	};
}
extractor_t owner_extractor(uint64_t identity)
{
	return [identity](const environment_t & environment) -> std::optional<std::string>
	{
		const auto indexed = parse_environment(environment);
		const auto * group = find_group(indexed, identity);
		return group ? find_entry_data(*group, owner_sub_type) : std::nullopt;
	};
}
extractor_t reference_rest_extractor(uint64_t identity)
{
	return [identity](const environment_t & environment) -> std::optional<std::string>
	{
		const auto indexed = parse_environment(environment);
		const auto * group = find_group(indexed, identity);
		if (!group)
			return std::nullopt;

		return serialize_entries(group->sub_records, { owner_sub_type });
	};
}
extractor_t deleted_extractor(uint64_t identity)
{
	return [identity](const environment_t & environment) -> std::optional<std::string>
	{
		const auto indexed = parse_environment(environment);
		const auto * group = find_group(indexed, identity);
		if (!group)
			return std::nullopt;

		return find_entry_data(*group, deleted_sub_type).has_value() ? deleted_text : alive_text;
	};
}
extractor_t marker_extractor(uint64_t identity)
{
	return [identity](const environment_t & environment) -> std::optional<std::string>
	{
		const auto indexed = parse_environment(environment);
		const auto * group = find_group(indexed, identity);
		if (!group)
			return std::nullopt;

		sub_record_sequence_t marker;
		for (const auto & entry : group->sub_records)
		{
			if (entry.type == moved_marker_sub_type || entry.type == moved_destination_sub_type)
				marker.push_back(entry);
		}
		return marker.empty() ? no_marker_text : serialize_entries(marker, {});
	};
}
extractor_t orphan_marker_extractor()
{
	return [](const environment_t & environment) -> std::optional<std::string>
	{
		const auto entries = sub_record_merge_t::parse_sub_records(environment.content);
		size_t orphans = 0;
		for (size_t index = 0; index < entries.size(); ++index)
		{
			if (entries[index].type != moved_marker_sub_type)
				continue;

			size_t next = index + 1;
			while (next < entries.size() && entries[next].type == moved_destination_sub_type)
				++next;

			orphans += (next < entries.size() && entries[next].type == reference_sub_type) ? 0 : 1;
		}
		return std::to_string(orphans);
	};
}
} // namespace merge_matrix_cell_effective

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

struct keyed_list_spec_t;
struct whole_list_group_t;

struct merge_input_t
{
	std::string rec_type;
	std::string record_id;
	std::vector<std::string> version_contents;
	std::set<size_t> patch_version_indices;
	std::vector<std::vector<uint64_t>> ref_identities;
};

struct merge_result_t
{
	bool changed = false;
	std::string content;
};

struct sub_record_entry_t
{
	std::string type;
	std::string data;

	bool operator==(const sub_record_entry_t & other) const = default;
};

using sub_record_sequence_t = std::vector<sub_record_entry_t>;
using leveled_list_input_t = merge_input_t;

struct variable_size_merge_result_t
{
	sub_record_sequence_t output;
	bool merged_size_differing = false;
};

struct frmr_group_t
{
	uint32_t frmr_index;
	sub_record_sequence_t sub_records;
	uint64_t identity = 0;
};

struct cell_partition_t
{
	sub_record_sequence_t header;
	std::vector<frmr_group_t> groups;
};

using frmr_map_t = std::map<uint32_t, frmr_group_t>;

struct armor_part_group_t
{
	uint32_t armor_index;
	sub_record_sequence_t sub_records;
};

struct armor_partition_t
{
	sub_record_sequence_t header;
	std::vector<armor_part_group_t> groups;
	size_t parts_offset = 0;
};

using armor_part_map_t = std::map<uint32_t, armor_part_group_t>;

class sub_record_merge_t
{
public:
	static merge_result_t merge(const merge_input_t & input);

	static sub_record_sequence_t parse_sub_records(const std::string & content);
	static std::string serialize_sub_record(const sub_record_entry_t & entry);
	static std::string reconstruct_record(const std::string & winner_content, const sub_record_sequence_t & output);

	static std::string recompute_leveled_indx(const std::string & rec_type, const std::string & content);

	static std::string filter_sub_records_by_rules(
	    const std::string & rec_type,
	    const std::string & content,
	    const std::set<std::string> & ignored_sub_records);

	static std::vector<std::pair<std::string, int>> group_members_in_range(
	    const std::string & content,
	    int group_start,
	    int group_end);

	static size_t find_occurrence_index(const sub_record_sequence_t & sequence, size_t index);
	static int find_by_type_and_occurrence(
	    const sub_record_sequence_t & sequence,
	    const std::string & type,
	    size_t occurrence);

	static std::optional<size_t> composition_slot(const std::string & rec_type, const std::string & sub_type);
	static size_t insert_at_composition_slot(
	    sub_record_sequence_t & output,
	    const sub_record_entry_t & entry,
	    const std::string & rec_type);
	static void apply_intermediate(
	    sub_record_sequence_t & output,
	    const sub_record_sequence_t & first,
	    const sub_record_sequence_t & intermediate,
	    const sub_record_sequence_t & winner,
	    const std::string & rec_type);

	static void apply_paired_rules(
	    std::string & merged_data,
	    const std::string & first_data,
	    const sub_record_entry_t & intermediate_entry,
	    const std::string & winner_data,
	    const std::string & rec_type);

	struct field_merge_input_t
	{
		std::string rec_type;
		std::string sub_type;
		const char * first;
		const char * inter;
		const char * winner;
		const char * current;
		size_t size;
	};

	static bool has_schema(const std::string & rec_type, const std::string & sub_type);
	static std::string merge_fields_three_way(const field_merge_input_t & input);

	struct keyed_item_t
	{
		std::string key;
		std::string data;

		bool operator==(const keyed_item_t & other) const = default;
	};

	static std::vector<keyed_item_t> keyed_list_merge(const std::vector<std::vector<keyed_item_t>> & versions);

	static std::vector<std::string> collect_enam_data(const sub_record_sequence_t & sequence);
	static const std::vector<std::string> & select_effect_list(
	    const std::vector<std::vector<std::string>> & version_lists);
	static bool is_enam_record_type(const std::string & rec_type);
	static sub_record_sequence_t replace_enam_entries(
	    const sub_record_sequence_t & output,
	    const std::vector<std::string> & effects);

	static cell_partition_t partition_cell(const std::string & content);
	static frmr_map_t build_frmr_map(const std::vector<frmr_group_t> & groups);
	static uint32_t read_frmr_index(const sub_record_entry_t & frmr_entry);

private:
	static merge_result_t merge_by_strategy(const merge_input_t & input);
	static merge_result_t merge_generic(const merge_input_t & input);

	static sub_record_sequence_t merge_enam_phase(
	    const std::vector<std::string> & versions,
	    const sub_record_sequence_t & output);

	static sub_record_sequence_t merge_condition_list_phase(
	    const merge_input_t & input,
	    const sub_record_sequence_t & output);
	static sub_record_sequence_t merge_single_choice_phase(
	    const merge_input_t & input,
	    const sub_record_sequence_t & output);
	static sub_record_sequence_t merge_whole_list_phase(
	    const merge_input_t & input,
	    const sub_record_sequence_t & output,
	    const whole_list_group_t & group);

	static sub_record_sequence_t merge_keyed_list_phase(
	    const merge_input_t & input,
	    const sub_record_sequence_t & first_subs,
	    const sub_record_sequence_t & winner_subs,
	    const sub_record_sequence_t & output,
	    const keyed_list_spec_t & spec);

	static variable_size_merge_result_t merge_variable_size_phase(
	    const merge_input_t & input,
	    const sub_record_sequence_t & winner_subs,
	    const sub_record_sequence_t & output);

	static sub_record_sequence_t merge_frmr_groups_phase(
	    const std::vector<std::string> & versions,
	    const std::vector<std::vector<uint64_t>> & ref_identities,
	    const sub_record_sequence_t & output,
	    const std::string & rec_type);

	struct matched_entry_t
	{
		const sub_record_entry_t & first_entry;
		const sub_record_entry_t & inter_entry;
		const sub_record_entry_t & winner_entry;
		sub_record_entry_t & output_entry;
	};

	static void merge_matched_entry(const matched_entry_t & entries, const std::string & rec_type);

	static merge_result_t merge_armor_parts(const merge_input_t & input);
	static armor_partition_t partition_armor(const std::string & content, const std::string & rec_type);
	static armor_part_map_t build_armor_part_map(const std::vector<armor_part_group_t> & groups);
	static std::string reconstruct_armor(
	    const std::string & winner_content,
	    const armor_partition_t & merged_partition);

	struct armor_merge_context_t
	{
		std::vector<armor_part_group_t> & merged_groups;
		const std::vector<std::string> & versions;
		const armor_part_map_t & first_map;
		const armor_part_map_t & winner_map;
		std::string rec_type;
	};

	static bool is_armor_part_removed_by_intermediate(
	    const armor_merge_context_t & context,
	    uint8_t armor_index,
	    const armor_part_group_t & first_group,
	    const armor_part_group_t & winner_group);
	static void merge_winner_armor_groups(const armor_merge_context_t & context);
	static void collect_intermediate_armor_additions(const armor_merge_context_t & context);
};

#include "merge_matrix/merge_matrix_faction_cases.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <optional>
namespace merge_matrix_faction_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_value_case::value_extractor_t;
namespace {
const std::string tested_faction = "faction_under_test";
const std::string other_faction = "faction_other";
const std::string bystander_faction = "faction_bystander";
constexpr int bystander_symbol = 5;
constexpr uint32_t reaction_floor = 10;
struct reaction_t
{
	std::string faction;
	int symbol;
};
std::string reaction_value(int symbol)
{
	return merge_matrix_list_support::little_endian(
	    static_cast<uint32_t>(reaction_floor + static_cast<uint32_t>(symbol)), fact_layout::reaction_value_size);
}
std::string build_faction(const std::string & record_type, const std::vector<reaction_t> & reactions)
{
	using merge_matrix_list_support::make_sub;
	using merge_matrix_list_support::make_text;
	const auto * pair = reaction_pair_for(record_type);
	std::string body = make_sub("NAME", make_text("matrix_record")) + make_sub("FNAM", make_text("matrix faction"));
	for (const auto & reaction : reactions)
	{
		body += make_sub(pair->key_sub_type, make_text(reaction.faction));
		body += make_sub(pair->value_sub_type, reaction_value(reaction.symbol));
	}
	return merge_matrix_list_support::make_record(record_type, body);
}
void add_if_present(std::vector<reaction_t> & reactions, const std::string & faction, int symbol)
{
	if (merge_matrix_list_support::is_present(symbol))
		reactions.push_back({ faction, symbol });
}
std::vector<reaction_t> surrounded(const std::vector<reaction_t> & middle)
{
	std::vector<reaction_t> reactions { { bystander_faction, bystander_symbol } };
	reactions.insert(reactions.end(), middle.begin(), middle.end());
	return reactions;
}
value_extractor_t reaction_extractor(const std::string & record_type, const std::string & faction)
{
	const auto * pair = reaction_pair_for(record_type);
	const std::string key_sub_type = pair->key_sub_type;
	const std::string value_sub_type = pair->value_sub_type;
	return [key_sub_type, value_sub_type, faction](const std::string & content) -> std::optional<std::string>
	{
		const auto sub_records = sub_record_merge_t::parse_sub_records(content);
		for (size_t index = 0; index + 1 < sub_records.size(); ++index)
		{
			const bool is_match = sub_records[index].type == key_sub_type &&
			                      sub_records[index + 1].type == value_sub_type &&
			                      merge_matrix_list_support::trim_at_null(sub_records[index].data) == faction;
			if (is_match)
				return sub_records[index + 1].data;
		}
		return std::nullopt;
	};
}
merge_matrix_list_support::check_request_t reaction_check_request(
    const std::string & record_type,
    const std::string & faction,
    const pattern_t & pattern)
{
const auto * pair = reaction_pair_for(record_type);
const auto unit = merge_matrix_list_support::list_unit(record_type, pair->value_sub_type, fact_layout::reaction_value_size);
return { unit, "faction=" + faction, pattern, reaction_extractor(record_type, faction), "" };
}} // namespace
case_list_t reaction_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			merge_matrix_list_support::case_request_t request { record_type, merge_matrix_levels::faction_reaction, version_count, nullptr, {} };
			request.build_version = [&record_type, &pattern](size_t version)
			{
				std::vector<reaction_t> middle;
				add_if_present(middle, tested_faction, pattern[version]);
				return build_faction(record_type, surrounded(middle));
			};
			request.checks.push_back(merge_matrix_list_support::make_check(reaction_check_request(record_type, tested_faction, pattern)));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t independent_reaction_cases(const std::string & record_type)
{
case_list_t cases;
for (size_t version_count = merge_matrix_list_support::smallest_version_count;
     version_count <= merge_matrix_list_support::largest_version_count;
     ++version_count)
{
for (const auto & pair : merge_matrix_list_support::pattern_pairs(version_count, pattern_set_t::with_absence))
{
merge_matrix_list_support::independent_request_t request;
request.record_type = record_type;
request.level = merge_matrix_levels::faction_independent;
request.pair = pair;
request.build_version = [&record_type](const merge_matrix_list_support::pair_symbols_t & symbols)
{
std::vector<reaction_t> middle;
add_if_present(middle, tested_faction, symbols.left_symbol);
add_if_present(middle, other_faction, symbols.right_symbol);
return build_faction(record_type, surrounded(middle));
};
request.left_check = reaction_check_request(record_type, tested_faction, {});
request.right_check = reaction_check_request(record_type, other_faction, {});
cases.push_back(merge_matrix_list_support::make_independent_case(request));
}
}
return cases;
}} // namespace merge_matrix_faction_cases

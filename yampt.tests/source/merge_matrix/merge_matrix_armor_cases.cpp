#include "merge_matrix/merge_matrix_armor_cases.hpp"
#include "merge_matrix/merge_matrix_case_support.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include <decoder/sub_record_schema.hpp>
#include <optional>
namespace merge_matrix_armor_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_value_case::value_extractor_t;
namespace {
constexpr uint8_t tested_slot = 5;
constexpr uint8_t other_slot = 6;
constexpr uint8_t bystander_slot = 1;
constexpr int bystander_symbol = 9;
constexpr unsigned header_flag_bit_count = 32;
const std::string male_sub_type = "BNAM";
const std::string female_sub_type = "CNAM";
const std::string index_sub_type = "INDX";
struct part_t
{
	uint8_t slot;
	std::optional<std::string> male_name;
	std::optional<std::string> female_name;
};
std::optional<std::string> name_of(const std::string & prefix, int symbol)
{
	if (!merge_matrix_list_support::is_present(symbol))
		return std::nullopt;
	return merge_matrix_list_support::value_name(prefix, symbol);
}
part_t whole_part(uint8_t slot, int symbol)
{
	return { slot, name_of("male", symbol), name_of("female", symbol) };
}
std::string build_part(const part_t & part)
{
	using merge_matrix_list_support::make_sub;
	using merge_matrix_list_support::make_text;
	auto text = make_sub(index_sub_type, std::string(1, static_cast<char>(part.slot)));
	if (part.male_name)
		text += make_sub(male_sub_type, make_text(*part.male_name));
	if (part.female_name)
		text += make_sub(female_sub_type, make_text(*part.female_name));
	return text;
}
std::string build_armor(const std::string & record_type, const std::vector<part_t> & parts)
{
	using merge_matrix_list_support::make_sub;
	using merge_matrix_list_support::make_text;
	std::string body = make_sub("NAME", make_text("matrix_record")) + make_sub("MODL", make_text("matrix.nif")) +
	                   make_sub("FNAM", make_text("matrix armor"));
	for (const auto & part : parts)
		body += build_part(part);
	body += make_sub("ENAM", make_text("matrix_enchantment"));
	return merge_matrix_list_support::make_record(record_type, body);
}
std::string build_with_header(const std::string & record_type, const std::string & header_sub, uint32_t record_flags)
{
	using merge_matrix_list_support::make_sub;
	using merge_matrix_list_support::make_text;
	std::string body = make_sub("NAME", make_text("matrix_record")) + header_sub +
	                   build_part(whole_part(bystander_slot, bystander_symbol)) +
	                   make_sub("ENAM", make_text("matrix_enchantment"));
	return merge_matrix_list_support::make_record(record_type, body, record_flags);
}
std::optional<std::vector<sub_record_entry_t>> group_of(const std::string & content, uint8_t slot)
{
	std::optional<std::vector<sub_record_entry_t>> group;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		const bool starts_group = sub_record.type == index_sub_type;
		if (starts_group && group)
			return group;
		if (starts_group && static_cast<uint8_t>(sub_record.data[0]) == slot)
			group = std::vector<sub_record_entry_t> {};
		else if (group && (sub_record.type == male_sub_type || sub_record.type == female_sub_type))
			group->push_back(sub_record);
		else if (group)
			return group;
	}
	return group;
}
value_extractor_t group_extractor(uint8_t slot)
{
	return [slot](const std::string & content) -> std::optional<std::string>
	{
		const auto group = group_of(content, slot);
		if (!group)
			return std::nullopt;

		std::string joined = "part";
		for (const auto & sub_record : *group)
			joined += "|" + sub_record.type + "=" + sub_record.data;
		return joined;
	};
}
value_extractor_t name_extractor(uint8_t slot, const std::string & sub_type)
{
	return [slot, sub_type](const std::string & content) -> std::optional<std::string>
	{
		const auto group = group_of(content, slot);
		if (!group)
			return std::nullopt;

		for (const auto & sub_record : *group)
		{
			if (sub_record.type == sub_type)
				return sub_record.data;
		}
		return std::nullopt;
	};
}
merge_matrix_list_support::check_request_t armor_check_request(
    const std::string & record_type,
    const std::string & detail,
    const value_extractor_t & extractor)
{
const auto unit = merge_matrix_list_support::list_unit(record_type, index_sub_type, armor_part_layout::index_size);
return { unit, detail, {}, extractor, "" };
}
merge_matrix_value_case::value_check_t armor_check(
    const std::string & record_type,
    const std::string & detail,
    const pattern_t & pattern,
    const value_extractor_t & extractor)
{
auto request = armor_check_request(record_type, detail, extractor);
request.pattern = pattern;
return merge_matrix_list_support::make_check(request);
}merge_matrix_list_support::case_request_t armor_request(
    const std::string & record_type,
    std::string_view level,
    size_t version_count)
{
	return { record_type, level, version_count, nullptr, {} };
}
std::string detail_of(uint8_t slot, const std::string & what)
{
	return "slot=" + std::to_string(slot) + " " + what;
}
} // namespace
case_list_t part_group_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = armor_request(record_type, merge_matrix_levels::armor_part_group, version_count);
			request.build_version = [&record_type, &pattern](size_t version)
			{
				std::vector<part_t> parts { whole_part(bystander_slot, bystander_symbol) };
				if (merge_matrix_list_support::is_present(pattern[version]))
					parts.push_back(whole_part(tested_slot, pattern[version]));
				return build_armor(record_type, parts);
			};
			request.checks.push_back(
			    armor_check(record_type, detail_of(tested_slot, "part"), pattern, group_extractor(tested_slot)));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t male_name_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = armor_request(record_type, merge_matrix_levels::armor_part_male, version_count);
			request.build_version = [&record_type, &pattern](size_t version)
			{
				const part_t tested { tested_slot, name_of("male", pattern[version]), std::string("female_base") };
				return build_armor(record_type, { whole_part(bystander_slot, bystander_symbol), tested });
			};
			request.checks.push_back(armor_check(
			    record_type, detail_of(tested_slot, male_sub_type), pattern, name_extractor(tested_slot, male_sub_type)));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t female_name_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = armor_request(record_type, merge_matrix_levels::armor_part_female, version_count);
			request.build_version = [&record_type, &pattern](size_t version)
			{
				const part_t tested { tested_slot, std::string("male_base"), name_of("female", pattern[version]) };
				return build_armor(record_type, { whole_part(bystander_slot, bystander_symbol), tested });
			};
			request.checks.push_back(armor_check(
			    record_type, detail_of(tested_slot, female_sub_type), pattern, name_extractor(tested_slot, female_sub_type)));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t independent_part_cases(const std::string & record_type)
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
request.level = merge_matrix_levels::armor_independent_parts;
request.pair = pair;
request.build_version = [&record_type](const merge_matrix_list_support::pair_symbols_t & symbols)
{
std::vector<part_t> parts { whole_part(bystander_slot, bystander_symbol) };
if (merge_matrix_list_support::is_present(symbols.left_symbol))
parts.push_back(whole_part(tested_slot, symbols.left_symbol));
if (merge_matrix_list_support::is_present(symbols.right_symbol))
parts.push_back(whole_part(other_slot, symbols.right_symbol));
return build_armor(record_type, parts);
};
request.left_check = armor_check_request(record_type, detail_of(tested_slot, "part"), group_extractor(tested_slot));
request.right_check = armor_check_request(record_type, detail_of(other_slot, "part"), group_extractor(other_slot));
cases.push_back(merge_matrix_list_support::make_independent_case(request));
}
}
return cases;
}
case_list_t independent_name_cases(const std::string & record_type)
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
request.level = merge_matrix_levels::armor_independent_names;
request.pair = pair;
request.build_version = [&record_type](const merge_matrix_list_support::pair_symbols_t & symbols)
{
const part_t tested { tested_slot, name_of("male", symbols.left_symbol), name_of("female", symbols.right_symbol) };
return build_armor(record_type, { whole_part(bystander_slot, bystander_symbol), tested });
};
request.left_check =
    armor_check_request(record_type, detail_of(tested_slot, male_sub_type), name_extractor(tested_slot, male_sub_type));
request.right_check = armor_check_request(
    record_type, detail_of(tested_slot, female_sub_type), name_extractor(tested_slot, female_sub_type));
cases.push_back(merge_matrix_list_support::make_independent_case(request));
}
}
return cases;
}case_list_t header_value_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_list_support::list_unit(record_type, "MODL", 0);
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = armor_request(record_type, merge_matrix_levels::armor_header_value, version_count);
			request.build_version = [&record_type, &pattern](size_t version)
			{
				std::string header_sub;
				if (merge_matrix_list_support::is_present(pattern[version]))
					header_sub = merge_matrix_list_support::make_sub(
					    "MODL", merge_matrix_list_support::make_text(merge_matrix_list_support::value_name("model", pattern[version])));
				return build_with_header(record_type, header_sub, 0);
			};
			const auto extractor = [](const std::string & content) { return merge_matrix_value_case::sub_record_value(content, "MODL"); };
			request.checks.push_back(merge_matrix_list_support::make_check({ unit, "sub_record=MODL", pattern, extractor, "" }));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t header_flag_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_list_support::list_unit(record_type, "header_flags", 0);
	for (unsigned bit = 0; bit < header_flag_bit_count; ++bit)
	{
		for (size_t version_count = merge_matrix_list_support::smallest_version_count;
		     version_count <= merge_matrix_list_support::largest_version_count;
		     ++version_count)
		{
			for (const auto & combo : merge_matrix_case_support::bit_combos(version_count))
			{
				auto request = armor_request(record_type, merge_matrix_levels::armor_header_flags, version_count);
				request.build_version = [&record_type, &combo, bit](size_t version)
				{
					const bool bit_on = merge_matrix_case_support::bit_in_version(combo, version);
					return build_with_header(record_type, "", bit_on ? (1u << bit) : 0u);
				};
				const auto detail = "bit=" + std::to_string(bit) + " " + merge_matrix_case_support::describe_base_bit(combo);
				auto check = merge_matrix_list_support::make_check(
				    { unit, detail, combo.pattern, merge_matrix_case_support::header_bit_extractor(bit), "" });
				check.winner_only = merge_matrix_case_support::is_winner_only_header_bit(bit);
				request.checks.push_back(std::move(check));
				cases.push_back(merge_matrix_list_support::make_case(request));
			}
		}
	}
	return cases;
}
} // namespace merge_matrix_armor_cases

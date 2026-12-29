#include "merge_matrix/merge_matrix_leveled_cases.hpp"
#include "merge_matrix/merge_matrix_case_support.hpp"
#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <optional>
namespace merge_matrix_leveled_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_value_case::merge_seam_t;
using merge_matrix_value_case::value_extractor_t;
namespace {
const std::string tested_item = "item_under_test";
const std::string other_item = "item_other";
const std::string bystander_item = "item_bystander";
constexpr uint16_t bystander_level = 40;
constexpr uint16_t first_occurrence_level = 1;
constexpr uint16_t level_floor = 10;
constexpr size_t list_flags_size = 4;
constexpr size_t index_size = 4;
constexpr size_t chance_none_size = 1;
constexpr unsigned header_flag_bit_count = 32;
struct leveled_item_t
{
	std::string ident;
	uint16_t level;
};
struct leveled_content_t
{
	std::vector<leveled_item_t> items;
	uint32_t list_flags = 0;
	std::optional<uint8_t> chance_none = 0;
	uint32_t record_flags = 0;
};
uint16_t level_of(int symbol)
{
	return static_cast<uint16_t>(level_floor + symbol);
}
std::string build_leveled(const std::string & record_type, const leveled_content_t & content)
{
	using merge_matrix_list_support::little_endian;
	using merge_matrix_list_support::make_sub;
	using merge_matrix_list_support::make_text;
	std::string body = make_sub("NAME", make_text("matrix_record"));
	body += make_sub("DATA", little_endian(content.list_flags, list_flags_size));
	if (content.chance_none)
		body += make_sub("NNAM", little_endian(*content.chance_none, chance_none_size));
	body += make_sub("INDX", little_endian(static_cast<uint32_t>(content.items.size()), index_size));
	const std::string item_sub_type = leveled_item_sub_type_for(record_type);
	const std::string level_sub_type = leveled_level_sub_type_for(record_type);
	for (const auto & item : content.items)
	{
		body += make_sub(item_sub_type, make_text(item.ident));
		body += make_sub(level_sub_type, little_endian(item.level, leveled_layout::level_size));
	}
	return merge_matrix_list_support::make_record(record_type, body, content.record_flags);
}
std::vector<leveled_item_t> items_with(
    const std::vector<leveled_item_t> & fixed_items,
    const std::optional<leveled_item_t> & tested)
{
	auto items = fixed_items;
	if (tested)
		items.push_back(*tested);
	return items;
}
std::optional<leveled_item_t> item_at(const std::string & ident, int symbol)
{
	if (!merge_matrix_list_support::is_present(symbol))
		return std::nullopt;
	return leveled_item_t { ident, level_of(symbol) };
}
value_extractor_t level_extractor(const std::string & record_type, const std::string & ident, size_t occurrence)
{
	const std::string item_sub_type = leveled_item_sub_type_for(record_type);
	return [item_sub_type, ident, occurrence](const std::string & content) -> std::optional<std::string>
	{
		size_t seen = 0;
		std::string current_ident;
		for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
		{
			if (sub_record.type == item_sub_type)
				current_ident = merge_matrix_list_support::trim_at_null(sub_record.data);
			else if (sub_record.type != "INTV" || current_ident != ident)
				continue;
			else if (seen++ == occurrence)
				return std::to_string(static_cast<unsigned char>(sub_record.data[0]));
		}
		return std::nullopt;
	};
}
merge_matrix_list_support::check_request_t level_check(
    const std::string & record_type,
    const std::string & detail,
    const pattern_t & pattern)
{
	const auto unit = merge_matrix_list_support::list_unit(record_type, "INTV", leveled_layout::level_size);
	return { unit, detail, pattern, nullptr, "" };
}
merge_matrix_list_support::case_request_t leveled_request(const std::string & record_type, std::string_view level)
{
	return { record_type, level, 0, nullptr, {}, merge_seam_t::leveled_list_merge };
}
std::vector<leveled_item_t> bystander_items()
{
	return { { bystander_item, bystander_level } };
}
case_list_t cases_for_one_item(const std::string & record_type, std::string_view level)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = leveled_request(record_type, level);
			request.version_count = version_count;
			request.build_version = [&record_type, &pattern](size_t version)
			{
				return build_leveled(record_type, { items_with(bystander_items(), item_at(tested_item, pattern[version])) });
			};
			auto check = level_check(record_type, "item=" + tested_item, pattern);
			check.extract = level_extractor(record_type, tested_item, 0);
			request.checks.push_back(merge_matrix_list_support::make_check(check));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
std::vector<leveled_item_t> items_for_occurrence(int symbol)
{
	std::vector<leveled_item_t> items = bystander_items();
	items.push_back({ tested_item, first_occurrence_level });
	if (merge_matrix_list_support::is_present(symbol))
		items.push_back({ tested_item, level_of(symbol) });
	return items;
}
void add_occurrence_checks(merge_matrix_list_support::case_request_t & request, const pattern_t & pattern)
{
	auto second = level_check(request.record_type, "item=" + tested_item + " occurrence=1", pattern);
	second.extract = level_extractor(request.record_type, tested_item, 1);
	request.checks.push_back(merge_matrix_list_support::make_check(second));
	const pattern_t constant_pattern(pattern.size(), 0);
	auto first = level_check(request.record_type, "item=" + tested_item + " occurrence=0", constant_pattern);
	first.extract = level_extractor(request.record_type, tested_item, 0);
	request.checks.push_back(merge_matrix_list_support::make_check(first));
}
std::string build_with_two_items(const std::string & record_type, const std::vector<leveled_item_t> & items)
{
	return build_leveled(record_type, { items });
}
value_extractor_t header_sub_extractor(const std::string & sub_type)
{
	return [sub_type](const std::string & content) { return merge_matrix_value_case::sub_record_value(content, sub_type); };
}
std::string leveled_with_header(const std::string & record_type, const leveled_content_t & header)
{
	auto content = header;
	content.items = bystander_items();
	return build_leveled(record_type, content);
}
std::optional<uint8_t> chance_for(int symbol)
{
	if (!merge_matrix_list_support::is_present(symbol))
		return std::nullopt;
	return static_cast<uint8_t>(symbol + 1);
}
std::vector<merge_matrix_field_units::bit_unit_t> list_flag_bits(const std::string & record_type)
{
	std::vector<merge_matrix_field_units::bit_unit_t> result;
	for (const auto & bit_unit : merge_matrix_field_units::list_bit_units(record_type))
	{
		if (bit_unit.unit.sub_type == "DATA")
			result.push_back(bit_unit);
	}
	return result;
}
} // namespace
case_list_t item_cases(const std::string & record_type)
{
	return cases_for_one_item(record_type, merge_matrix_levels::leveled_item);
}
case_list_t occurrence_cases(const std::string & record_type)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = leveled_request(record_type, merge_matrix_levels::leveled_occurrence);
			request.version_count = version_count;
			request.build_version = [&record_type, &pattern](size_t version)
			{
				return build_with_two_items(record_type, items_for_occurrence(pattern[version]));
			};
			add_occurrence_checks(request, pattern);
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t independent_item_cases(const std::string & record_type)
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
request.level = merge_matrix_levels::leveled_independent_items;
request.pair = pair;
request.seam = merge_seam_t::leveled_list_merge;
request.build_version = [&record_type](const merge_matrix_list_support::pair_symbols_t & symbols)
{
auto items = items_with(bystander_items(), item_at(tested_item, symbols.left_symbol));
return build_with_two_items(record_type, items_with(items, item_at(other_item, symbols.right_symbol)));
};
request.left_check = level_check(record_type, "item=" + tested_item, {});
request.left_check.extract = level_extractor(record_type, tested_item, 0);
request.right_check = level_check(record_type, "item=" + other_item, {});
request.right_check.extract = level_extractor(record_type, other_item, 0);
cases.push_back(merge_matrix_list_support::make_independent_case(request));
}
}
return cases;
}case_list_t header_value_cases(const std::string & record_type)
{
	case_list_t cases;
	const auto unit = merge_matrix_list_support::list_unit(record_type, "NNAM", chance_none_size);
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_t::with_absence))
		{
			auto request = leveled_request(record_type, merge_matrix_levels::leveled_header_value);
			request.version_count = version_count;
			request.build_version = [&record_type, &pattern](size_t version)
			{
				leveled_content_t header;
				header.chance_none = chance_for(pattern[version]);
				return leveled_with_header(record_type, header);
			};
			request.checks.push_back(merge_matrix_list_support::make_check(
			    { unit, "sub_record=NNAM", pattern, header_sub_extractor("NNAM"), "" }));
			cases.push_back(merge_matrix_list_support::make_case(request));
		}
	}
	return cases;
}
case_list_t header_bit_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & bit_unit : list_flag_bits(record_type))
	{
		for (size_t version_count = merge_matrix_list_support::smallest_version_count;
		     version_count <= merge_matrix_list_support::largest_version_count;
		     ++version_count)
		{
			for (const auto & combo : merge_matrix_case_support::bit_combos(version_count))
			{
				auto request = leveled_request(record_type, merge_matrix_levels::leveled_header_bit);
				request.version_count = version_count;
				request.build_version = [&record_type, &combo, &bit_unit](size_t version)
				{
					leveled_content_t header;
					const bool bit_on = merge_matrix_case_support::bit_in_version(combo, version);
					header.list_flags = bit_on ? (1u << bit_unit.bit_index) : 0u;
					return leveled_with_header(record_type, header);
				};
				const auto detail = "bit=" + bit_unit.name + " " + merge_matrix_case_support::describe_base_bit(combo);
				request.checks.push_back(merge_matrix_list_support::make_check(
				    { bit_unit.unit,
				      detail,
				      combo.pattern,
				      merge_matrix_case_support::bit_extractor("DATA", bit_unit.offset, bit_unit.bit_index),
				      "" }));
				cases.push_back(merge_matrix_list_support::make_case(request));
			}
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
				auto request = leveled_request(record_type, merge_matrix_levels::leveled_header_flags);
				request.version_count = version_count;
				request.build_version = [&record_type, &combo, bit](size_t version)
				{
					leveled_content_t header;
					const bool bit_on = merge_matrix_case_support::bit_in_version(combo, version);
					header.record_flags = bit_on ? (1u << bit) : 0u;
					return leveled_with_header(record_type, header);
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
case_list_t fixture_remove_wins_cases(const std::string & record_type)
{
const std::string contested = "contested";
const std::string safe = "safe_item";
const std::vector<std::vector<leveled_item_t>> versions {
{ { contested, first_occurrence_level }, { safe, first_occurrence_level } },
{ { safe, first_occurrence_level } },
{ { contested, first_occurrence_level }, { contested, first_occurrence_level }, { safe, first_occurrence_level } },
};
const pattern_t pattern { 0, merge_matrix_patterns::absent_symbol, 1 };
auto request = leveled_request(record_type, merge_matrix_levels::leveled_fixture_remove_wins);
request.version_count = versions.size();
request.build_version = [&record_type, &versions](size_t version)
{
return build_leveled(record_type, { versions[version] });
};
const std::string item_sub_type = leveled_item_sub_type_for(record_type);
auto check = level_check(record_type, "fixture sc_remove_wins contested entries", pattern);
check.extract = [item_sub_type, contested](const std::string & content) -> std::optional<std::string>
{
size_t count = 0;
for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
count += sub_record.type == item_sub_type && merge_matrix_list_support::trim_at_null(sub_record.data) == contested ? 1 : 0;
if (count == 0)
return std::nullopt;

return std::to_string(count);
};
request.checks.push_back(merge_matrix_list_support::make_check(check));
return { merge_matrix_list_support::make_case(request) };
}
} // namespace merge_matrix_leveled_cases

#include "merge_matrix/merge_matrix_keyed_cases.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <optional>
namespace merge_matrix_keyed_cases {
using merge_matrix_list_support::case_list_t;
using merge_matrix_list_support::pattern_set_t;
using merge_matrix_patterns::pattern_t;
using merge_matrix_value_case::value_extractor_t;
namespace {
const std::string tested_key = "key_under_test";
const std::string other_key = "key_other";
const std::string duplicate_key = "key_duplicate";
const std::string bystander_before = "key_bystander_before";
const std::string bystander_after = "key_bystander_after";
constexpr int bystander_symbol = 5;
constexpr int duplicate_second_symbol = 6;
struct keyed_entry_t
{
	std::string key;
	int symbol;
};
struct keyed_request_t
{
	std::string record_type;
	keyed_list_spec_t spec;
};
bool data_is_key(const keyed_list_spec_t & spec)
{
	return spec.key_length == 0;
}
pattern_set_t pattern_set_of(const keyed_list_spec_t & spec)
{
	return data_is_key(spec) ? pattern_set_t::presence_only : pattern_set_t::with_absence;
}
std::string entry_payload(const keyed_list_spec_t & spec, const keyed_entry_t & entry)
{
	if (data_is_key(spec))
		return merge_matrix_list_support::fixed_text(entry.key, npcs_layout::record_size);

	const auto value = static_cast<uint32_t>(entry.symbol + 1);
	const bool value_before_key = spec.key_offset > 0;
	const size_t value_offset = value_before_key ? 0 : spec.key_length;
	const size_t value_size = value_before_key ? spec.key_offset : spec.minimum_record_size - spec.key_length;
	std::string payload(spec.minimum_record_size, '\0');
	payload.replace(spec.key_offset, spec.key_length, merge_matrix_list_support::fixed_text(entry.key, spec.key_length));
	payload.replace(value_offset, value_size, merge_matrix_list_support::little_endian(value, value_size));
	return payload;
}
std::string key_of_payload(const keyed_list_spec_t & spec, const std::string & payload)
{
	if (data_is_key(spec))
		return merge_matrix_list_support::trim_at_null(payload);

	return merge_matrix_list_support::trim_at_null(payload.substr(spec.key_offset, spec.key_length));
}
size_t payload_size_of(const keyed_list_spec_t & spec)
{
	return data_is_key(spec) ? npcs_layout::record_size : spec.minimum_record_size;
}
std::string build_keyed(const keyed_request_t & request, const std::vector<keyed_entry_t> & entries)
{
	using merge_matrix_list_support::make_sub;
	std::string body = make_sub("NAME", merge_matrix_list_support::make_text("matrix_record"));
	for (const auto & entry : entries)
		body += make_sub(request.spec.sub_type, entry_payload(request.spec, entry));
	return merge_matrix_list_support::make_record(request.record_type, body);
}
std::vector<keyed_entry_t> surrounded(const std::vector<keyed_entry_t> & middle)
{
	std::vector<keyed_entry_t> entries { { bystander_before, bystander_symbol } };
	entries.insert(entries.end(), middle.begin(), middle.end());
	entries.push_back({ bystander_after, bystander_symbol });
	return entries;
}
void add_if_present(std::vector<keyed_entry_t> & entries, const std::string & key, int symbol)
{
	if (merge_matrix_list_support::is_present(symbol))
		entries.push_back({ key, symbol });
}
value_extractor_t key_extractor(const keyed_request_t & request, const std::string & key)
{
	return [request, key](const std::string & content) -> std::optional<std::string>
	{
		for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
		{
			const bool is_match = sub_record.type == request.spec.sub_type &&
			                      key_of_payload(request.spec, sub_record.data) == key;
			if (is_match)
				return sub_record.data;
		}
		return std::nullopt;
	};
}
value_extractor_t all_entries_extractor(const keyed_request_t & request, const std::string & key)
{
	return [request, key](const std::string & content) -> std::optional<std::string>
	{
		std::string joined;
		for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
		{
			const bool is_match = sub_record.type == request.spec.sub_type &&
			                      key_of_payload(request.spec, sub_record.data) == key;
			if (is_match)
				joined += sub_record.data;
		}
		return joined;
	};
}
merge_matrix_list_support::check_request_t key_check_request(
    const keyed_request_t & request,
    const std::string & key,
    const pattern_t & pattern)
{
const auto unit = merge_matrix_list_support::list_unit(
    request.record_type, request.spec.sub_type, payload_size_of(request.spec));
return { unit, "key=" + key, pattern, key_extractor(request, key), "" };
}
merge_matrix_value_case::value_check_t key_check(
    const keyed_request_t & request,
    const std::string & key,
    const pattern_t & pattern)
{
return merge_matrix_list_support::make_check(key_check_request(request, key, pattern));
}
std::vector<keyed_request_t> keyed_requests(const std::string & record_type)
{
	size_t spec_count = 0;
	const auto * specs = keyed_list_specs_for(record_type, spec_count);
	std::vector<keyed_request_t> requests;
	for (size_t spec_index = 0; spec_index < spec_count; ++spec_index)
		requests.push_back({ record_type, specs[spec_index] });
	return requests;
}
merge_matrix_list_support::case_request_t base_request(const keyed_request_t & request, std::string_view level)
{
	return { request.record_type, level, 0, nullptr, {} };
}
case_list_t key_cases_for(const keyed_request_t & request)
{
	case_list_t cases;
	for (size_t version_count = merge_matrix_list_support::smallest_version_count;
	     version_count <= merge_matrix_list_support::largest_version_count;
	     ++version_count)
	{
		for (const auto & pattern : merge_matrix_list_support::patterns_for(version_count, pattern_set_of(request.spec)))
		{
			auto value_request = base_request(request, merge_matrix_levels::keyed_key);
			value_request.version_count = version_count;
			value_request.build_version = [&request, &pattern](size_t version)
			{
				std::vector<keyed_entry_t> middle;
				add_if_present(middle, tested_key, pattern[version]);
				return build_keyed(request, surrounded(middle));
			};
			value_request.checks.push_back(key_check(request, tested_key, pattern));
			cases.push_back(merge_matrix_list_support::make_case(value_request));
		}
	}
	return cases;
}
case_list_t independent_cases_for(const keyed_request_t & request)
{
case_list_t cases;
for (size_t version_count = merge_matrix_list_support::smallest_version_count;
     version_count <= merge_matrix_list_support::largest_version_count;
     ++version_count)
{
for (const auto & pair : merge_matrix_list_support::pattern_pairs(version_count, pattern_set_of(request.spec)))
{
merge_matrix_list_support::independent_request_t independent;
independent.record_type = request.record_type;
independent.level = merge_matrix_levels::keyed_independent;
independent.pair = pair;
independent.build_version = [&request](const merge_matrix_list_support::pair_symbols_t & symbols)
{
std::vector<keyed_entry_t> middle;
add_if_present(middle, tested_key, symbols.left_symbol);
add_if_present(middle, other_key, symbols.right_symbol);
return build_keyed(request, surrounded(middle));
};
independent.left_check = key_check_request(request, tested_key, {});
independent.right_check = key_check_request(request, other_key, {});
cases.push_back(merge_matrix_list_support::make_independent_case(independent));
}
}
return cases;
}merge_matrix_value_case::value_check_t duplicate_check(const keyed_request_t & request, size_t version_count)
{
	const auto unit = merge_matrix_list_support::list_unit(
	    request.record_type, request.spec.sub_type, payload_size_of(request.spec));
	const pattern_t constant_pattern(version_count, 0);
	return merge_matrix_list_support::make_check(
	    { unit, "key=" + duplicate_key + " twice", constant_pattern, all_entries_extractor(request, duplicate_key), "" });
}
case_list_t duplicate_cases_for(const keyed_request_t & request)
{
case_list_t cases;
for (size_t version_count = merge_matrix_list_support::smallest_version_count;
     version_count <= merge_matrix_list_support::largest_version_count;
     ++version_count)
{
for (const auto tested_symbol : { merge_matrix_patterns::absent_symbol, 0 })
{
const pattern_t pattern(version_count, tested_symbol);
auto value_request = base_request(request, merge_matrix_levels::keyed_duplicate);
value_request.version_count = version_count;
value_request.build_version = [&request, &pattern](size_t version)
{
std::vector<keyed_entry_t> middle { { duplicate_key, 0 }, { duplicate_key, duplicate_second_symbol } };
add_if_present(middle, tested_key, pattern[version]);
return build_keyed(request, surrounded(middle));
};
auto duplicate = duplicate_check(request, version_count);
duplicate.detail += merge_matrix_list_support::is_present(tested_symbol) ? " tested key present" : " tested key absent";
value_request.checks = { key_check(request, tested_key, pattern), duplicate };
cases.push_back(merge_matrix_list_support::make_case(value_request));
}
}
return cases;
}
} // namespace
case_list_t key_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & request : keyed_requests(record_type))
	{
		auto request_cases = key_cases_for(request);
		cases.insert(cases.end(), request_cases.begin(), request_cases.end());
	}
	return cases;
}
case_list_t independent_key_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & request : keyed_requests(record_type))
	{
		auto request_cases = independent_cases_for(request);
		cases.insert(cases.end(), request_cases.begin(), request_cases.end());
	}
	return cases;
}
case_list_t duplicate_key_cases(const std::string & record_type)
{
	case_list_t cases;
	for (const auto & request : keyed_requests(record_type))
	{
		auto request_cases = duplicate_cases_for(request);
		cases.insert(cases.end(), request_cases.begin(), request_cases.end());
	}
	return cases;
}
} // namespace merge_matrix_keyed_cases

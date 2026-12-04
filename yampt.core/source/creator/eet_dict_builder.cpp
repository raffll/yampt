#include "eet_dict_builder.hpp"
#include "../utility/app_logger.hpp"
#include "text_match_index.hpp"
#include <optional>

namespace {

// EET stores an INFO id right-padded with '0' to 20 digits (native 259593128135128673 is EET
// 25959312813512867300).
std::string eet_info_id(const std::string & native_id)
{
	constexpr size_t eet_info_id_width = 20;
	auto id = native_id;
	if (id.size() < eet_info_id_width)
		id.append(eet_info_id_width - id.size(), '0');

	return id;
}

// Dictionary dialogue keys are dialogue type^topic^info id[^...]; EET has no dialogue type and pads the id.
// Returns "topic^padded id", or nothing when the key does not have that shape.
std::optional<std::string> eet_dialogue_key(const std::string & native_key, size_t & id_end)
{
	const auto first = native_key.find('^');
	if (first == std::string::npos)
		return std::nullopt;

	const auto second = native_key.find('^', first + 1);
	if (second == std::string::npos)
		return std::nullopt;

	const auto third = native_key.find('^', second + 1);
	id_end = third == std::string::npos ? native_key.size() : third;
	const auto topic = native_key.substr(first + 1, second - first - 1);
	const auto id = native_key.substr(second + 1, id_end - second - 1);
	return topic + "^" + eet_info_id(id);
}

std::string pool_key_for(rec_type_t type, const std::string & native_key)
{
	if (type != rec_type_t::info)
		return native_key;

	size_t id_end = 0;
	const auto key = eet_dialogue_key(native_key, id_end);
	return key ? *key : native_key;
}

// Returns true when the EET has this record. Its status then decides: a record the EET leaves
// untranslated stays untranslated instead of borrowing another record's translation by text.
bool fill_by_exact_id(record_entry_t & native_entry, const chapter_t & pool_chapter, rec_type_t type)
{
	const auto * pool_entry = pool_chapter.find(pool_key_for(type, native_entry.key_text));
	if (pool_entry == nullptr)
		return false;

	if (pool_entry->status != status_t::translated)
		return true;

	native_entry.new_text = pool_entry->new_text;
	native_entry.status = status_t::translated;
	return true;
}

void fill_by_text_match(record_entry_t & native_entry, const text_match_index_t & index)
{
	const auto outcome = index.find(native_entry.old_text);

	if (outcome.result == text_match_index_t::find_result_t::found)
	{
		native_entry.new_text = outcome.translation;
		native_entry.status = status_t::translated;
		return;
	}

	if (outcome.result == text_match_index_t::find_result_t::ambiguous)
	{
		native_entry.new_text = outcome.translation;
		native_entry.status = status_t::ambiguous;
		return;
	}
}

// Script lines (SCTX) and dialogue result script lines (BNAM) hold one or more quoted strings, while EET has
// each string as its own entry, keyed script^string or topic^info id^string. Returns the key prefix the
// line's strings use in the pool, or nothing when the chapter has no per-string entries.
std::optional<std::string> string_key_prefix(rec_type_t type, const std::string & native_key)
{
	if (type == rec_type_t::sctx)
	{
		const auto separator = native_key.find('^');
		if (separator == std::string::npos)
			return std::nullopt;

		return native_key.substr(0, separator + 1);
	}

	if (type == rec_type_t::bnam)
	{
		size_t id_end = 0;
		const auto key = eet_dialogue_key(native_key, id_end);
		if (!key || id_end == native_key.size())
			return std::nullopt;

		return *key + "^";
	}

	return std::nullopt;
}

void fill_quoted_strings(record_entry_t & native_entry, const chapter_t & pool_chapter, const std::string & prefix)
{
	std::string result;
	bool replaced = false;
	size_t position = 0;
	while (true)
	{
		const auto open_quote = native_entry.new_text.find('"', position);
		if (open_quote == std::string::npos)
			break;

		const auto close_quote = native_entry.new_text.find('"', open_quote + 1);
		if (close_quote == std::string::npos)
			break;

		const auto quoted = native_entry.new_text.substr(open_quote + 1, close_quote - open_quote - 1);
		const auto * pool_entry = pool_chapter.find(prefix + quoted);
		result += native_entry.new_text.substr(position, open_quote + 1 - position);
		if (pool_entry != nullptr && pool_entry->status == status_t::translated)
		{
			result += pool_entry->new_text;
			replaced = true;
		}
		else
		{
			result += quoted;
		}

		result += '"';
		position = close_quote + 1;
	}

	if (!replaced)
		return;

	result += native_entry.new_text.substr(position);
	native_entry.new_text = result;
	native_entry.status = status_t::translated;
}

void fill_native_chapter(
    chapter_t & native_chapter,
    const chapter_t & pool_chapter,
    const text_match_index_t & index,
    rec_type_t type)
{
	for (auto & native_entry : native_chapter.records)
	{
		if (fill_by_exact_id(native_entry, pool_chapter, type))
			continue;

		fill_by_text_match(native_entry, index);
		if (native_entry.status == status_t::translated)
			continue;

		const auto prefix = string_key_prefix(type, native_entry.key_text);
		if (prefix)
			fill_quoted_strings(native_entry, pool_chapter, *prefix);
	}
}

void insert_absent_cell_values(
    chapter_t & native_cell_chapter,
    const chapter_t & pool_cell_chapter,
    const std::set<std::string> & referenced_places)
{
	for (const auto & pool_entry : pool_cell_chapter.records)
	{
		if (pool_entry.status != status_t::translated)
			continue;

		if (!referenced_places.contains(pool_entry.key_text))
			continue;

		if (native_cell_chapter.find(pool_entry.key_text) != nullptr)
			continue;

		record_entry_t inserted;
		inserted.key_text = pool_entry.key_text;
		inserted.old_text = pool_entry.old_text;
		inserted.new_text = pool_entry.new_text;
		inserted.status = status_t::translated;
		native_cell_chapter.insert(inserted);
	}
}

} // namespace

dict_t eet_dict_builder::build(const eet_build_input_t & input)
{
	const auto & eet_pool = input.eet_pool;
	text_match_index_t index;
	index.build(eet_pool);

	dict_t result = input.native_dict;

	for (auto & [type, native_chapter] : result)
	{
		const auto it_pool = eet_pool.find(type);
		const auto empty_chapter = chapter_t {};
		const auto & pool_chapter = (it_pool != eet_pool.end()) ? it_pool->second : empty_chapter;
		fill_native_chapter(native_chapter, pool_chapter, index, type);
	}

	const auto it_pool_cell = eet_pool.find(rec_type_t::cell);
	if (it_pool_cell == eet_pool.end())
		return result;

	const auto it_native_cell = result.find(rec_type_t::cell);
	if (it_native_cell == result.end())
	{
		app_logger_t::add_log("[error] native dictionary has no CELL chapter, place names were not imported\r\n");
		return result;
	}

	insert_absent_cell_values(it_native_cell->second, it_pool_cell->second, input.referenced_places);

	return result;
}

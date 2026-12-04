#include "eet_converter.hpp"
#include "../utility/app_logger.hpp"
#include "codepage.hpp"
#include <cstdio>
#include <map>

eet_converter_t::eet_converter_t(const std::vector<eet_reader_t::eet_entry_t> & entries, codepage_t codepage)
{
	m_dict = domain_types::initialize_dict();
	std::map<std::string, size_t> rank_counts;

	for (const auto & entry : entries)
	{
		const auto yampt_type = map_type(entry.rec_type, entry.sub_type);
		if (yampt_type == rec_type_t::unknown)
		{
			++m_skipped_count;
			continue;
		}

		const auto status = map_status(entry);
		auto key_text = build_key_text(entry, yampt_type);

		// EET lists a faction's rank names under the faction id, in rank order; the dictionary keys each rank
		// as faction^rank index.
		if (yampt_type == rec_type_t::rnam)
			key_text += "^" + std::to_string(rank_counts[entry.key_text]++);

		record_entry_t record;
		record.key_text = encode_from_utf8(key_text, codepage);
		record.old_text = encode_from_utf8(entry.orig, codepage);
		record.new_text = encode_from_utf8(entry.trans, codepage);
		record.status = status;

		m_dict.at(yampt_type).insert(record);
		++m_converted_count;
	}

	app_logger_t::add_log(
	    "[info] EET conversion: converted=" + std::to_string(m_converted_count) +
	    ", skipped=" + std::to_string(m_skipped_count) + "\r\n");
}

rec_type_t eet_converter_t::map_type(const std::string & rec_type, const std::string & sub_type) const
{
	if (sub_type == "FNAM")
	{
		if (rec_type == "NPC_" || rec_type == "SPEL" || rec_type == "ARMO" || rec_type == "BOOK" ||
		    rec_type == "CONT" || rec_type == "MISC" || rec_type == "CLOT" || rec_type == "CREA" ||
		    rec_type == "ALCH" || rec_type == "DOOR" || rec_type == "ACTI" || rec_type == "LIGH" ||
		    rec_type == "INGR" || rec_type == "CLAS" || rec_type == "FACT" || rec_type == "APPA" ||
		    rec_type == "REPA" || rec_type == "WEAP" || rec_type == "BSGN" || rec_type == "LOCK" ||
		    rec_type == "PROB" || rec_type == "RACE")
		{
			return rec_type_t::fnam;
		}

		if (rec_type == "CELL" || rec_type == "REGN")
			return rec_type_t::cell;
	}

	if (sub_type == "NAME")
	{
		if (rec_type == "CELL" || rec_type == "REGN")
			return rec_type_t::cell;

		if (rec_type == "PGRD")
			return rec_type_t::cell;

		if (rec_type == "DIAL")
			return rec_type_t::dial;
	}

	if (sub_type == "DNAM")
	{
		if (rec_type == "CELL")
			return rec_type_t::cell;

		if (rec_type == "NPC_")
			return rec_type_t::fnam;
	}

	if (sub_type == "CNDT" && rec_type == "NPC_")
		return rec_type_t::fnam;

	if (sub_type == "TEXT" && rec_type == "BOOK")
		return rec_type_t::text;

	if (rec_type == "SCPT")
	{
		if (sub_type == "MSGB" || sub_type == "CELL" || sub_type == "SAY_" || sub_type == "DIAL")
			return rec_type_t::sctx;
	}

	if (sub_type == "DESC")
	{
		if (rec_type == "CLAS" || rec_type == "BSGN" || rec_type == "RACE")
			return rec_type_t::desc;

		if (rec_type == "MGEF" || rec_type == "SKIL")
			return rec_type_t::indx;
	}

	if (rec_type == "INFO")
	{
		if (sub_type == "NAME")
			return rec_type_t::info;

		if (sub_type == "BNAM")
			return rec_type_t::bnam;

		if (sub_type == "ANAM" || sub_type == "SCVR")
			return rec_type_t::cell;
	}

	if (sub_type == "RNAM" && rec_type == "FACT")
		return rec_type_t::rnam;

	if (sub_type == "STRV" && rec_type == "GMST")
		return rec_type_t::gmst;

	return rec_type_t::unknown;
}

status_t eet_converter_t::map_status(const eet_reader_t::eet_entry_t & entry) const
{
	if (entry.status_byte == 0x63)
		return status_t::translated;

	if (entry.status_byte != 0xFF)
	{
		char hex_text[8];
		std::snprintf(hex_text, sizeof(hex_text), "0x%02X", static_cast<unsigned>(entry.status_byte));
		app_logger_t::add_log(
		    std::string("[warning] unknown eet status byte ") + hex_text + " for entry " + entry.key_text + "\r\n");
	}

	return status_t::untranslated;
}

std::string eet_converter_t::build_key_text(const eet_reader_t::eet_entry_t & entry, rec_type_t yampt_type) const
{
	if (yampt_type == rec_type_t::sctx)
		return entry.key_text + "^" + entry.orig;

	if (yampt_type == rec_type_t::cell || yampt_type == rec_type_t::dial)
		return entry.orig;

	// Item names and class, birthsign and race descriptions: the dictionary keys them type^id.
	if ((yampt_type == rec_type_t::fnam && entry.sub_type == "FNAM") || yampt_type == rec_type_t::desc)
		return entry.rec_type + "^" + entry.key_text;

	// EET keys a dialogue entry by its topic, with the INFO id in context.
	if (yampt_type == rec_type_t::info)
		return entry.key_text + "^" + entry.context;

	if (yampt_type == rec_type_t::bnam)
		return entry.key_text + "^" + entry.context + "^" + entry.orig;

	// EET keys MGEF/SKIL descriptions by the bare index; the dictionary uses type^index padded to 3 digits.
	if (yampt_type == rec_type_t::indx)
	{
		constexpr size_t index_width = 3;
		auto index = entry.key_text;
		if (index.size() < index_width)
			index.insert(0, index_width - index.size(), '0');

		return entry.rec_type + "^" + index;
	}

	return entry.key_text;
}

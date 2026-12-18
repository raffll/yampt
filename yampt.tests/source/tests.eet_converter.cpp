#include <catch2/catch_all.hpp>
#include <io/eet_converter.hpp>
#include <rapidcheck/catch.h>
#include <utility/app_logger.hpp>
#include <rapidcheck.h>

namespace {

struct valid_type_combo_t
{
	std::string rec_type;
	std::string sub_type;
};

rc::Gen<valid_type_combo_t> gen_valid_type_combo()
{
	return rc::gen::element(
	    valid_type_combo_t { "NPC_", "FNAM" },
	    valid_type_combo_t { "SPEL", "FNAM" },
	    valid_type_combo_t { "ARMO", "FNAM" },
	    valid_type_combo_t { "BOOK", "FNAM" },
	    valid_type_combo_t { "CONT", "FNAM" },
	    valid_type_combo_t { "MISC", "FNAM" },
	    valid_type_combo_t { "CLOT", "FNAM" },
	    valid_type_combo_t { "CREA", "FNAM" },
	    valid_type_combo_t { "ALCH", "FNAM" },
	    valid_type_combo_t { "DOOR", "FNAM" },
	    valid_type_combo_t { "ACTI", "FNAM" },
	    valid_type_combo_t { "LIGH", "FNAM" },
	    valid_type_combo_t { "INGR", "FNAM" },
	    valid_type_combo_t { "CLAS", "FNAM" },
	    valid_type_combo_t { "FACT", "FNAM" },
	    valid_type_combo_t { "APPA", "FNAM" },
	    valid_type_combo_t { "REPA", "FNAM" },
	    valid_type_combo_t { "WEAP", "FNAM" },
	    valid_type_combo_t { "CELL", "NAME" },
	    valid_type_combo_t { "REGN", "NAME" },
	    valid_type_combo_t { "PGRD", "NAME" },
	    valid_type_combo_t { "CELL", "FNAM" },
	    valid_type_combo_t { "REGN", "FNAM" },
	    valid_type_combo_t { "CELL", "DNAM" },
	    valid_type_combo_t { "NPC_", "DNAM" },
	    valid_type_combo_t { "NPC_", "CNDT" },
	    valid_type_combo_t { "BOOK", "TEXT" },
	    valid_type_combo_t { "SCPT", "MSGB" },
	    valid_type_combo_t { "SCPT", "CELL" },
	    valid_type_combo_t { "SCPT", "SAY_" },
	    valid_type_combo_t { "SCPT", "DIAL" },
	    valid_type_combo_t { "MGEF", "DESC" },
	    valid_type_combo_t { "CLAS", "DESC" },
	    valid_type_combo_t { "FACT", "RNAM" },
	    valid_type_combo_t { "GMST", "STRV" },
	    valid_type_combo_t { "DIAL", "NAME" });
}

rc::Gen<std::string> gen_non_empty_text()
{
	return rc::gen::map(
	    rc::gen::container<std::string>(rc::gen::inRange('a', 'z')),
	    [](std::string value)
	{
		if (value.empty())
			value = "a";

		return value;
	});
}

} // namespace

TEST_CASE("eet_converter_t::get_dict, round-trip property", "[u]")
{
	rc::prop(
	    "old_text == orig and new_text == trans for all valid entries",
	    []()
	{
		const auto combo = *gen_valid_type_combo();
		const auto orig = *gen_non_empty_text();
		const auto trans = *gen_non_empty_text();
		const auto key_text = *gen_non_empty_text();

		eet_reader_t::eet_entry_t entry;
		entry.rec_type = combo.rec_type;
		entry.sub_type = combo.sub_type;
		entry.context = "";
		entry.key_text = key_text;
		entry.orig = orig;
		entry.trans = trans;
		entry.status_byte = 0x63;

		std::vector<eet_reader_t::eet_entry_t> entries = { entry };
		eet_converter_t converter(entries, codepage_t::windows_1252);

		const auto & dict = converter.get_dict();

		bool found = false;
		for (const auto & [type, chapter] : dict)
		{
			for (const auto & record : chapter.records)
			{
				if (record.old_text == orig && record.new_text == trans)
				{
					found = true;
					break;
				}
			}

			if (found)
				break;
		}

		RC_ASSERT(found);
	});
}

TEST_CASE("eet_converter_t::map_type, exhaustive type mapping", "[u]")
{
	struct mapping_t
	{
		std::string rec_type;
		std::string sub_type;
		rec_type_t expected;
	};

	const std::vector<mapping_t> known_mappings = {
		{ "NPC_", "FNAM", rec_type_t::fnam }, { "SPEL", "FNAM", rec_type_t::fnam },
		{ "ARMO", "FNAM", rec_type_t::fnam }, { "BOOK", "FNAM", rec_type_t::fnam },
		{ "CONT", "FNAM", rec_type_t::fnam }, { "MISC", "FNAM", rec_type_t::fnam },
		{ "CLOT", "FNAM", rec_type_t::fnam }, { "CREA", "FNAM", rec_type_t::fnam },
		{ "ALCH", "FNAM", rec_type_t::fnam }, { "DOOR", "FNAM", rec_type_t::fnam },
		{ "ACTI", "FNAM", rec_type_t::fnam }, { "LIGH", "FNAM", rec_type_t::fnam },
		{ "INGR", "FNAM", rec_type_t::fnam }, { "CLAS", "FNAM", rec_type_t::fnam },
		{ "FACT", "FNAM", rec_type_t::fnam }, { "APPA", "FNAM", rec_type_t::fnam },
		{ "REPA", "FNAM", rec_type_t::fnam }, { "WEAP", "FNAM", rec_type_t::fnam },
		{ "CELL", "NAME", rec_type_t::cell }, { "REGN", "NAME", rec_type_t::cell },
		{ "PGRD", "NAME", rec_type_t::cell }, { "CELL", "FNAM", rec_type_t::cell },
		{ "REGN", "FNAM", rec_type_t::cell }, { "CELL", "DNAM", rec_type_t::cell },
		{ "NPC_", "DNAM", rec_type_t::fnam }, { "NPC_", "CNDT", rec_type_t::fnam },
		{ "BOOK", "TEXT", rec_type_t::text }, { "SCPT", "MSGB", rec_type_t::sctx },
		{ "SCPT", "CELL", rec_type_t::sctx }, { "SCPT", "SAY_", rec_type_t::sctx },
		{ "SCPT", "DIAL", rec_type_t::sctx }, { "MGEF", "DESC", rec_type_t::indx },
		{ "CLAS", "DESC", rec_type_t::desc }, { "SKIL", "DESC", rec_type_t::indx },
		{ "BSGN", "DESC", rec_type_t::desc }, { "RACE", "DESC", rec_type_t::desc },
		{ "BSGN", "FNAM", rec_type_t::fnam }, { "LOCK", "FNAM", rec_type_t::fnam },
		{ "PROB", "FNAM", rec_type_t::fnam }, { "RACE", "FNAM", rec_type_t::fnam },
		{ "INFO", "NAME", rec_type_t::info }, { "INFO", "BNAM", rec_type_t::bnam },
		{ "INFO", "ANAM", rec_type_t::cell }, { "INFO", "SCVR", rec_type_t::cell },
		{ "FACT", "RNAM", rec_type_t::rnam }, { "GMST", "STRV", rec_type_t::gmst },
		{ "DIAL", "NAME", rec_type_t::dial },
	};

	REQUIRE(known_mappings.size() == 47);

	for (const auto & mapping : known_mappings)
	{
		eet_reader_t::eet_entry_t entry;
		entry.rec_type = mapping.rec_type;
		entry.sub_type = mapping.sub_type;
		entry.context = "";
		entry.key_text = "test_key";
		entry.orig = "original";
		entry.trans = "translated";
		entry.status_byte = 0x63;

		std::vector<eet_reader_t::eet_entry_t> entries = { entry };
		eet_converter_t converter(entries, codepage_t::windows_1252);

		REQUIRE(converter.converted_count() == 1);
		REQUIRE(converter.skipped_count() == 0);

		const auto & dict = converter.get_dict();
		bool found = false;
		for (const auto & [type, chapter] : dict)
		{
			if (type != mapping.expected)
				continue;

			for (const auto & record : chapter.records)
			{
				if (record.old_text == "original" && record.new_text == "translated")
				{
					found = true;
					break;
				}
			}

			if (found)
				break;
		}

		INFO("rec_type=" << mapping.rec_type << " sub_type=" << mapping.sub_type);
		REQUIRE(found);
	}
}

TEST_CASE("eet_converter_t::map_type, unknown combinations", "[u]")
{
	struct unknown_combo_t
	{
		std::string rec_type;
		std::string sub_type;
	};

	const std::vector<unknown_combo_t> unknown_combos = {
		{ "NPC_", "NAME" }, { "SCPT", "FNAM" }, { "SCPT", "SCTX" }, { "BOOK", "DESC" },
		{ "INFO", "INAM" }, { "LEVI", "FNAM" }, { "GLOB", "FNAM" },
	};

	for (const auto & combo : unknown_combos)
	{
		eet_reader_t::eet_entry_t entry;
		entry.rec_type = combo.rec_type;
		entry.sub_type = combo.sub_type;
		entry.context = "";
		entry.key_text = "test_key";
		entry.orig = "original";
		entry.trans = "translated";
		entry.status_byte = 0x63;

		std::vector<eet_reader_t::eet_entry_t> entries = { entry };
		eet_converter_t converter(entries, codepage_t::windows_1252);

		INFO("rec_type=" << combo.rec_type << " sub_type=" << combo.sub_type);
		REQUIRE(converter.converted_count() == 0);
		REQUIRE(converter.skipped_count() == 1);
	}
}

TEST_CASE("eet_converter_t::map_type, WEAP FNAM maps to fnam with type^id key", "[u]")
{
	eet_reader_t::eet_entry_t entry;
	entry.rec_type = "WEAP";
	entry.sub_type = "FNAM";
	entry.context = "";
	entry.key_text = "steel dagger";
	entry.orig = "Steel Dagger";
	entry.trans = "Stahldolch";
	entry.status_byte = 0x63;

	std::vector<eet_reader_t::eet_entry_t> entries = { entry };
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 1);
	REQUIRE(converter.skipped_count() == 0);

	const auto & dict = converter.get_dict();
	const auto it_chapter = dict.find(rec_type_t::fnam);
	REQUIRE(it_chapter != dict.end());

	const auto * record = it_chapter->second.find("WEAP^steel dagger");
	REQUIRE(record != nullptr);
	REQUIRE(record->old_text == "Steel Dagger");
	REQUIRE(record->new_text == "Stahldolch");
}

TEST_CASE("eet_converter_t::build_key_text, SCPT messages key script_name^message in sctx", "[u]")
{
	const std::vector<std::string> sub_types = { "MSGB", "SAY_", "CELL", "DIAL" };

	for (const auto & sub_type : sub_types)
	{
		eet_reader_t::eet_entry_t entry;
		entry.rec_type = "SCPT";
		entry.sub_type = sub_type;
		entry.context = "";
		entry.key_text = "SomeScript";
		entry.orig = "Hello";
		entry.trans = "Hallo";
		entry.status_byte = 0x63;

		std::vector<eet_reader_t::eet_entry_t> entries = { entry };
		eet_converter_t converter(entries, codepage_t::windows_1252);

		INFO("sub_type=" << sub_type);
		REQUIRE(converter.converted_count() == 1);
		REQUIRE(converter.skipped_count() == 0);

		const auto & dict = converter.get_dict();
		const auto it_sctx = dict.find(rec_type_t::sctx);
		REQUIRE(it_sctx != dict.end());

		const auto * record = it_sctx->second.find("SomeScript^Hello");
		REQUIRE(record != nullptr);
		REQUIRE(record->old_text == "Hello");
		REQUIRE(record->new_text == "Hallo");

		const auto it_bnam = dict.find(rec_type_t::bnam);
		REQUIRE(it_bnam != dict.end());
		REQUIRE(it_bnam->second.empty());
	}
}

TEST_CASE("eet_converter_t::map_status, 0x63 translated and 0xFF untranslated", "[u]")
{
	eet_reader_t::eet_entry_t translated_entry;
	translated_entry.rec_type = "WEAP";
	translated_entry.sub_type = "FNAM";
	translated_entry.context = "";
	translated_entry.key_text = "steel dagger";
	translated_entry.orig = "Steel Dagger";
	translated_entry.trans = "Stahldolch";
	translated_entry.status_byte = 0x63;

	eet_reader_t::eet_entry_t untranslated_entry;
	untranslated_entry.rec_type = "WEAP";
	untranslated_entry.sub_type = "FNAM";
	untranslated_entry.context = "";
	untranslated_entry.key_text = "iron spear";
	untranslated_entry.orig = "Iron Spear";
	untranslated_entry.trans = "Iron Spear";
	untranslated_entry.status_byte = 0xFF;

	std::vector<eet_reader_t::eet_entry_t> entries = { translated_entry, untranslated_entry };
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 2);

	const auto & dict = converter.get_dict();
	const auto it_chapter = dict.find(rec_type_t::fnam);
	REQUIRE(it_chapter != dict.end());

	const auto * translated_record = it_chapter->second.find("WEAP^steel dagger");
	REQUIRE(translated_record != nullptr);
	REQUIRE(translated_record->status == status_t::translated);

	const auto * untranslated_record = it_chapter->second.find("WEAP^iron spear");
	REQUIRE(untranslated_record != nullptr);
	REQUIRE(untranslated_record->status == status_t::untranslated);
}

TEST_CASE("eet_converter_t::map_status, unknown byte warns and maps to untranslated", "[u]")
{
	eet_reader_t::eet_entry_t unknown_entry;
	unknown_entry.rec_type = "WEAP";
	unknown_entry.sub_type = "FNAM";
	unknown_entry.key_text = "glass dagger";
	unknown_entry.orig = "Glass Dagger";
	unknown_entry.trans = "Glasdolch";
	unknown_entry.status_byte = 0x42;

	app_logger_t::reset_log();
	eet_converter_t converter({ unknown_entry }, codepage_t::windows_1252);

	const auto & chapter = converter.get_dict().at(rec_type_t::fnam);
	const auto * record = chapter.find("WEAP^glass dagger");
	REQUIRE(record != nullptr);
	REQUIRE(record->status == status_t::untranslated);

	const auto & log = app_logger_t::get_log();
	REQUIRE(log.find("[warning] unknown eet status byte 0x42 for entry glass dagger") != std::string::npos);
}

TEST_CASE("eet_converter_t::map_status, known bytes do not warn", "[u]")
{
	eet_reader_t::eet_entry_t known_entry;
	known_entry.rec_type = "WEAP";
	known_entry.sub_type = "FNAM";
	known_entry.key_text = "glass dagger";
	known_entry.orig = "Glass Dagger";
	known_entry.trans = "Glasdolch";
	known_entry.status_byte = 0xFF;

	app_logger_t::reset_log();
	eet_converter_t converter({ known_entry }, codepage_t::windows_1252);

	REQUIRE(app_logger_t::get_log().find("[warning]") == std::string::npos);
}

namespace {

const record_entry_t * convert_one(eet_converter_t & converter, rec_type_t chapter, const std::string & key)
{
	const auto & dict = converter.get_dict();
	const auto it_chapter = dict.find(chapter);
	if (it_chapter == dict.end())
		return nullptr;

	return it_chapter->second.find(key);
}

eet_reader_t::eet_entry_t make_eet_entry(
    const std::string & rec_type,
    const std::string & sub_type,
    const std::string & context,
    const std::string & key,
    const std::string & orig,
    const std::string & trans)
{
	eet_reader_t::eet_entry_t entry;
	entry.rec_type = rec_type;
	entry.sub_type = sub_type;
	entry.context = context;
	entry.key_text = key;
	entry.orig = orig;
	entry.trans = trans;
	entry.status_byte = 0x63;
	return entry;
}

} // namespace

TEST_CASE("eet_converter_t::get_dict, INFO responses key topic^info id in info", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("INFO", "NAME", "111", "MS_Nuccius", "I bought a cursed ring.", "Kupilem przeklety pierscien."),
		make_eet_entry("INFO", "NAME", "222", "MS_Nuccius", "He wants it back.", "Chce go z powrotem."),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 2);
	const auto * first = convert_one(converter, rec_type_t::info, "MS_Nuccius^111");
	const auto * second = convert_one(converter, rec_type_t::info, "MS_Nuccius^222");
	REQUIRE(first != nullptr);
	REQUIRE(second != nullptr);
	CHECK(first->new_text == "Kupilem przeklety pierscien.");
	CHECK(second->new_text == "Chce go z powrotem.");
}

TEST_CASE("eet_converter_t::get_dict, INFO result messages key topic^info id^message in bnam", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("INFO", "BNAM", "333", "Savior's Hide", "Sell the item.", "Sprzedaj przedmiot."),
		make_eet_entry("INFO", "BNAM", "333", "Savior's Hide", "Keep the item.", "Zatrzymaj przedmiot."),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 2);
	REQUIRE(convert_one(converter, rec_type_t::bnam, "Savior's Hide^333^Sell the item.") != nullptr);
	REQUIRE(convert_one(converter, rec_type_t::bnam, "Savior's Hide^333^Keep the item.") != nullptr);
}

TEST_CASE("eet_converter_t::get_dict, INFO place conditions key the place name in cell", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("INFO", "ANAM", "444", "some topic", "Raven Rock", "Kruczy Kamien"),
		make_eet_entry(
		    "INFO", "SCVR", "555", "specific place", "Ebonheart, Grand Council Chambers", "Ebonheart, Sala Rady"),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 2);
	REQUIRE(convert_one(converter, rec_type_t::cell, "Raven Rock") != nullptr);
	REQUIRE(convert_one(converter, rec_type_t::cell, "Ebonheart, Grand Council Chambers") != nullptr);
}

TEST_CASE("eet_converter_t::get_dict, MGEF and SKIL descriptions key type^padded index in indx", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("MGEF", "DESC", "", "0", "Water Breathing text", "Oddychanie pod woda"),
		make_eet_entry("MGEF", "DESC", "", "117", "Fortify Attack text", "Wzmocnienie ataku"),
		make_eet_entry("SKIL", "DESC", "", "8", "Athletics text", "Atletyka"),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 3);
	REQUIRE(convert_one(converter, rec_type_t::indx, "MGEF^000") != nullptr);
	REQUIRE(convert_one(converter, rec_type_t::indx, "MGEF^117") != nullptr);
	REQUIRE(convert_one(converter, rec_type_t::indx, "SKIL^008") != nullptr);
}

TEST_CASE("eet_converter_t::get_dict, FNAM and DESC key type^id like the dictionary", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("CREA", "FNAM", "", "guar", "Guar", "Guar"),
		make_eet_entry("CLAS", "DESC", "", "Barbarian", "Barbarians are proud.", "Barbarzyncy sa dumni."),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(convert_one(converter, rec_type_t::fnam, "CREA^guar") != nullptr);
	REQUIRE(convert_one(converter, rec_type_t::desc, "CLAS^Barbarian") != nullptr);
}

TEST_CASE("eet_converter_t::get_dict, faction ranks key faction^rank index in file order", "[u]")
{
	const std::vector<eet_reader_t::eet_entry_t> entries = {
		make_eet_entry("FACT", "RNAM", "", "Thieves Guild", "Toad", "Ropucha"),
		make_eet_entry("FACT", "RNAM", "", "Thieves Guild", "Wet Ear", "Uszaty"),
		make_eet_entry("FACT", "RNAM", "", "Mages Guild", "Associate", "Stowarzyszony"),
		make_eet_entry("FACT", "RNAM", "", "Thieves Guild", "Footpad", "Podnozek"),
	};
	eet_converter_t converter(entries, codepage_t::windows_1252);

	REQUIRE(converter.converted_count() == 4);
	CHECK(convert_one(converter, rec_type_t::rnam, "Thieves Guild^0")->new_text == "Ropucha");
	CHECK(convert_one(converter, rec_type_t::rnam, "Thieves Guild^1")->new_text == "Uszaty");
	CHECK(convert_one(converter, rec_type_t::rnam, "Thieves Guild^2")->new_text == "Podnozek");
	CHECK(convert_one(converter, rec_type_t::rnam, "Mages Guild^0")->new_text == "Stowarzyszony");
}

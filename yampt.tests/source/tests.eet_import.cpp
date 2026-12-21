#include <catch2/catch_all.hpp>
#include <creator/eet_dict_builder.hpp>
#include <editor/glossary.hpp>
#include <io/eet_converter.hpp>
#include <io/eet_filename.hpp>
#include <utility/app_logger.hpp>
#include <utility/domain_types.hpp>

namespace {

record_entry_t make_entry(
    const std::string & key_text,
    const std::string & old_text,
    const std::string & new_text,
    status_t status)
{
	record_entry_t entry;
	entry.key_text = key_text;
	entry.old_text = old_text;
	entry.new_text = new_text;
	entry.status = status;
	return entry;
}

dict_t build_result(const dict_t & native, const dict_t & pool, const std::set<std::string> & places = {})
{
	return eet_dict_builder::build({ native, pool, places });
}

} // namespace

TEST_CASE("eet_filename::parse, name and hash split on last underscore", "[u][eet_import]")
{
	const auto parts = eet_filename::parse("Morrowind Rebirth [Main]_4C483EEC.eet");
	REQUIRE(parts.has_value());
	REQUIRE(parts->name == "Morrowind Rebirth [Main]");
	REQUIRE(parts->hash == "4C483EEC");
}

TEST_CASE("eet_filename::parse, name containing underscores keeps all but the last segment", "[u][eet_import]")
{
	const auto parts = eet_filename::parse("My_Mod_ABCD1234.eet");
	REQUIRE(parts.has_value());
	REQUIRE(parts->name == "My_Mod");
	REQUIRE(parts->hash == "ABCD1234");
}

TEST_CASE("eet_filename::parse, strips a full path and is case-insensitive on the extension", "[u][eet_import]")
{
	const auto parts = eet_filename::parse("C:/data/Plugin Name_DEADBEEF.EET");
	REQUIRE(parts.has_value());
	REQUIRE(parts->name == "Plugin Name");
	REQUIRE(parts->hash == "DEADBEEF");
}

TEST_CASE("eet_filename::parse, no underscore returns nullopt", "[u][eet_import]")
{
	REQUIRE_FALSE(eet_filename::parse("NoHashHere.eet").has_value());
}

TEST_CASE("eet_filename::parse, trailing underscore / empty hash returns nullopt", "[u][eet_import]")
{
	REQUIRE_FALSE(eet_filename::parse("Plugin_.eet").has_value());
}

TEST_CASE("eet_filename::parse, empty name returns nullopt", "[u][eet_import]")
{
	REQUIRE_FALSE(eet_filename::parse("_ABCD1234.eet").has_value());
}

TEST_CASE("eet_dict_builder::build, INFO entry filled by old_text match when unambiguous", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info).insert(make_entry("T^Topic^InfoId", "Hello.", "Hello.", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::info).insert(make_entry("12345", "Hello.", "Witaj.", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::info).find("T^Topic^InfoId");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Witaj.");
	REQUIRE(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, INFO duplicate orig under two contexts yields ambiguous", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info).insert(make_entry("T^Topic^InfoId", "Hello.", "Hello.", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::info).insert(make_entry("12345", "Hello.", "Witaj.", status_t::translated));
	pool.at(rec_type_t::info).insert(make_entry("67890", "Hello.", "Czesc.", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::info).find("T^Topic^InfoId");
	REQUIRE(record != nullptr);
	REQUIRE(record->status == status_t::ambiguous);
}

TEST_CASE("eet_dict_builder::build, no pool match leaves native entry untranslated and unchanged", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info).insert(make_entry("T^Topic^InfoId", "Hello.", "Hello.", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::info).insert(make_entry("12345", "Goodbye.", "Zegnaj.", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::info).find("T^Topic^InfoId");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Hello.");
	REQUIRE(record->status == status_t::untranslated);
}

TEST_CASE("eet_dict_builder::build, BNAM per-message filled by old_text match", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::bnam).insert(make_entry("T^Topic^InfoId^Sell.", "Sell.", "Sell.", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::bnam).insert(make_entry("Sell.", "Sell.", "Sprzedaj.", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::bnam).find("T^Topic^InfoId^Sell.");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Sprzedaj.");
	REQUIRE(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, FNAM filled by exact id match", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::fnam)
	    .insert(make_entry("steel dagger", "Steel Dagger", "Steel Dagger", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::fnam).insert(make_entry("steel dagger", "Steel Dagger", "Stahldolch", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::fnam).find("steel dagger");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Stahldolch");
	REQUIRE(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, ANAM/SCVR place value absent from native CELL is inserted", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::cell).insert(make_entry("Balmora", "Balmora", "Balmora PL", status_t::translated));

	const auto result = build_result(native, pool, { "Balmora" });

	const auto * record = result.at(rec_type_t::cell).find("Balmora");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Balmora PL");
	REQUIRE(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, pool CELL not referenced by the plugin is not inserted", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::cell).insert(make_entry("Balmora", "Balmora", "Balmora PL", status_t::translated));
	pool.at(rec_type_t::cell).insert(make_entry("Vivec", "Vivec", "Vivec PL", status_t::translated));

	const auto result = build_result(native, pool, { "Balmora" });

	REQUIRE(result.at(rec_type_t::cell).find("Balmora") != nullptr);
	REQUIRE(result.at(rec_type_t::cell).find("Vivec") == nullptr);
	REQUIRE(result.at(rec_type_t::cell).size() == 1);
}

TEST_CASE("eet_dict_builder::build, native dict without CELL chapter logs an error", "[u][eet_import]")
{
	dict_t native;

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::cell).insert(make_entry("Balmora", "Balmora", "Balmora PL", status_t::translated));

	app_logger_t::reset_log();
	REQUIRE_NOTHROW(build_result(native, pool, { "Balmora" }));
	REQUIRE(app_logger_t::has_error());
	app_logger_t::reset_log();
}

TEST_CASE("eet_dict_builder::build, existing native CELL entry is filled not duplicated", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::cell).insert(make_entry("Balmora", "Balmora", "Balmora", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::cell).insert(make_entry("Balmora", "Balmora", "Balmora PL", status_t::translated));

	const auto result = build_result(native, pool);

	REQUIRE(result.at(rec_type_t::cell).size() == 1);
	const auto * record = result.at(rec_type_t::cell).find("Balmora");
	REQUIRE(record != nullptr);
	REQUIRE(record->new_text == "Balmora PL");
	REQUIRE(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, real EET entries fill dialogue and effect descriptions", "[u][eet_import]")
{
	std::vector<eet_reader_t::eet_entry_t> eet_entries(3);
	eet_entries[0].rec_type = "INFO";
	eet_entries[0].sub_type = "NAME";
	eet_entries[0].context = "11100000000000000000";
	eet_entries[0].key_text = "MS_Nuccius";
	eet_entries[0].orig = "I bought a cursed ring.";
	eet_entries[0].trans = "Kupilem przeklety pierscien.";
	eet_entries[1].rec_type = "INFO";
	eet_entries[1].sub_type = "BNAM";
	eet_entries[1].context = "33300000000000000000";
	eet_entries[1].key_text = "Savior's Hide";
	eet_entries[1].orig = "Sell the item.";
	eet_entries[1].trans = "Sprzedaj przedmiot.";
	eet_entries[2].rec_type = "MGEF";
	eet_entries[2].sub_type = "DESC";
	eet_entries[2].key_text = "0";
	eet_entries[2].orig = "Water Breathing text";
	eet_entries[2].trans = "Oddychanie pod woda";
	for (auto & entry : eet_entries)
		entry.status_byte = 0x63;
	const eet_converter_t converter(eet_entries, codepage_t::windows_1252);

	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info)
	    .insert(make_entry(
	        "T^MS_Nuccius^111", "I bought a cursed ring.", "I bought a cursed ring.", status_t::untranslated));
	native.at(rec_type_t::bnam)
	    .insert(make_entry(
	        "T^Savior's Hide^333^Sell the item.", "Sell the item.", "Sell the item.", status_t::untranslated));
	native.at(rec_type_t::indx)
	    .insert(make_entry("MGEF^000", "Water Breathing text", "Water Breathing text", status_t::untranslated));

	const auto result = build_result(native, converter.get_dict());

	CHECK(result.at(rec_type_t::info).find("T^MS_Nuccius^111")->new_text == "Kupilem przeklety pierscien.");
	CHECK(result.at(rec_type_t::bnam).find("T^Savior's Hide^333^Sell the item.")->new_text == "Sprzedaj przedmiot.");
	CHECK(result.at(rec_type_t::indx).find("MGEF^000")->new_text == "Oddychanie pod woda");
}

namespace {

eet_reader_t::eet_entry_t eet_entry(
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

dict_t pool_from(const std::vector<eet_reader_t::eet_entry_t> & entries)
{
	const eet_converter_t converter(entries, codepage_t::windows_1252);
	return converter.get_dict();
}

} // namespace

TEST_CASE("eet_dict_builder::build, result script line gets each translated string", "[u][eet_import]")
{
	const auto pool = pool_from(
	    {
	        eet_entry("INFO", "BNAM", "33300000000000000000", "Savior's Hide", "Sell the item.", "Sprzedaj przedmiot."),
	        eet_entry("INFO", "BNAM", "33300000000000000000", "Savior's Hide", "Keep the item.", "Zachowaj przedmiot."),
	    });
	const std::string line = "Choice: \"Sell the item.\" 1 \"Keep the item.\" 2";
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::bnam).insert(make_entry("T^Savior's Hide^333^" + line, line, line, status_t::untranslated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::bnam).find("T^Savior's Hide^333^" + line);
	REQUIRE(record != nullptr);
	CHECK(record->new_text == "Choice: \"Sprzedaj przedmiot.\" 1 \"Zachowaj przedmiot.\" 2");
	CHECK(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, script line translates the message and keeps the sound path", "[u][eet_import]")
{
	const auto pool = pool_from({ eet_entry("SCPT", "SAY_", "", "BILL_Bulfim", "Thank you.", "Dziekuje.") });
	const std::string line = "\t\tsay, \"Vo\\Misc\\BILL_bulfim.mp3\", \"Thank you.\"";
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::sctx).insert(make_entry("BILL_Bulfim^" + line, line, line, status_t::untranslated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::sctx).find("BILL_Bulfim^" + line);
	REQUIRE(record != nullptr);
	CHECK(record->new_text == "\t\tsay, \"Vo\\Misc\\BILL_bulfim.mp3\", \"Dziekuje.\"");
	CHECK(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, INFO matched by topic and id when its text is ambiguous", "[u][eet_import]")
{
	const auto pool = pool_from(
	    {
	        eet_entry("INFO", "NAME", "11100000000000000000", "Topic", "Hello.", "Witaj."),
	        eet_entry("INFO", "NAME", "22200000000000000000", "Other", "Hello.", "Czesc."),
	    });
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info).insert(make_entry("T^Other^222", "Hello.", "Hello.", status_t::untranslated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::info).find("T^Other^222");
	REQUIRE(record != nullptr);
	CHECK(record->new_text == "Czesc.");
	CHECK(record->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, FNAM kept as translated when the translation equals the original", "[u][eet_import]")
{
	const auto pool = pool_from({ eet_entry("CREA", "FNAM", "", "guar", "Guar", "Guar") });
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::fnam).insert(make_entry("CREA^guar", "Guar", "Guar", status_t::untranslated));

	const auto result = build_result(native, pool);

	CHECK(result.at(rec_type_t::fnam).find("CREA^guar")->status == status_t::translated);
}

TEST_CASE("eet_dict_builder::build, EET INFO ids padded with zeros to 20 digits still match", "[u][eet_import]")
{
	const auto pool = pool_from(
	    {
	        eet_entry("INFO", "NAME", "25959312813512867300", "Topic", "Hello.", "Witaj."),
	        eet_entry("INFO", "NAME", "11111111111111111100", "Other", "Hello.", "Czesc."),
	        eet_entry("INFO", "BNAM", "25959312813512867300", "Topic", "Sell the item.", "Sprzedaj przedmiot."),
	    });
	const std::string line = "Choice: \"Sell the item.\" 1";
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::info)
	    .insert(make_entry("T^Topic^259593128135128673", "Hello.", "Hello.", status_t::untranslated));
	native.at(rec_type_t::bnam)
	    .insert(make_entry("T^Topic^259593128135128673^" + line, line, line, status_t::untranslated));

	const auto result = build_result(native, pool);

	const auto * info = result.at(rec_type_t::info).find("T^Topic^259593128135128673");
	REQUIRE(info != nullptr);
	CHECK(info->new_text == "Witaj.");
	CHECK(info->status == status_t::translated);
	const auto * bnam = result.at(rec_type_t::bnam).find("T^Topic^259593128135128673^" + line);
	REQUIRE(bnam != nullptr);
	CHECK(bnam->new_text == "Choice: \"Sprzedaj przedmiot.\" 1");
}

TEST_CASE("eet_dict_builder::build, record the EET leaves untranslated stays untranslated", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::text)
	    .insert(make_entry("MR_Scroll_New", "Scroll text.", "Scroll text.", status_t::untranslated));

	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::text)
	    .insert(make_entry("MR_Scroll_New", "Scroll text.", "Scroll text.", status_t::untranslated));
	pool.at(rec_type_t::text).insert(make_entry("sc_first", "Scroll text.", "Tekst zwoju.", status_t::translated));
	pool.at(rec_type_t::text).insert(make_entry("sc_second", "Scroll text.", "Tekst zwoju II.", status_t::translated));

	const auto result = build_result(native, pool);

	const auto * record = result.at(rec_type_t::text).find("MR_Scroll_New");
	REQUIRE(record != nullptr);
	CHECK(record->status == status_t::untranslated);
	CHECK(record->new_text == "Scroll text.");
}

TEST_CASE("eet_dict_builder::build, imported FNAM translation is found by a glossary rebuild", "[u][eet_import]")
{
	auto native = domain_types::initialize_dict();
	native.at(rec_type_t::fnam)
	    .insert(make_entry("steel dagger", "Steel Dagger", "Steel Dagger", status_t::untranslated));
	auto pool = domain_types::initialize_dict();
	pool.at(rec_type_t::fnam).insert(make_entry("steel dagger", "Steel Dagger", "Stahldolch", status_t::translated));
	const auto result = build_result(native, pool);
	glossary_t glossary;
	glossary.rebuild({ { &result, "imported.json" } });
	const auto annotations = glossary.annotate("a Steel Dagger here");
	REQUIRE(annotations.size() == 1);
	REQUIRE(annotations[0].new_text == "Stahldolch");
}

#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <settings_store.hpp>
#include <utility/string_utils.hpp>
#include <string>
#include <vector>
#include <QFile>
#include <QString>

namespace {

QString settings_filename()
{
	return QString::fromStdString((test_temp::dir() / "yampt_test_app_settings.ini").string());
}

} // anonymous namespace

TEST_CASE("settings_store_t::set_encoding_index, round-trip", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_encoding_index(1);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.encoding_index() == 1);
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_native_language, round-trip with foreign language", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_native_language("PL");
		store.set_foreign_language("EN");
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.native_language() == "PL");
		REQUIRE(reader.foreign_language() == "EN");
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_workspace_roots, round-trip", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);
	const std::vector<std::string> roots = {"C:/workspace/first", "D:/mods/second", "E:/translations/third"};

	{
		settings_store_t store(filename);
		store.set_workspace_roots(roots);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		const auto loaded = reader.workspace_roots();
		REQUIRE(loaded.size() == 3);
		REQUIRE(loaded[0] == string_utils::canonicalize_path(roots[0]));
		REQUIRE(loaded[1] == string_utils::canonicalize_path(roots[1]));
		REQUIRE(loaded[2] == string_utils::canonicalize_path(roots[2]));
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_last_merge_order, round-trip", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);
	const std::vector<std::string> order = {"C:/dicts/morrowind.json", "C:/dicts/tribunal.json"};

	{
		settings_store_t store(filename);
		store.set_last_merge_order(order);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.last_merge_order() == order);
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_web_api_key, round-trip per provider", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_translation_language_index(1);
		store.set_web_api_key("deepl", "abc-123-key");
		store.set_web_api_key("google", "goog-456");
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.translation_language_index() == 1);
		REQUIRE(reader.web_api_key("deepl") == "abc-123-key");
		REQUIRE(reader.web_api_key("google") == "goog-456");
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_split_ratio, round-trip of editor layout", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_active_dict_path("C:/test/path.json");
		store.set_split_ratio(0.7f);
		store.set_sidebar_width(300);
		store.set_bottom_height(180);
		store.set_info_height(120);
		store.set_sidebar_visible(false);
		store.set_bottom_visible(false);
		store.set_column_width(0, 150);
		store.set_column_width(1, 250);
		store.set_column_width(2, 350);
		store.set_column_width(3, 90);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.active_dict_path() == "C:/test/path.json");
		REQUIRE(reader.split_ratio() == Catch::Approx(0.7f));
		REQUIRE(reader.sidebar_width() == 300);
		REQUIRE(reader.bottom_height() == 180);
		REQUIRE(reader.info_height() == 120);
		REQUIRE(reader.sidebar_visible() == false);
		REQUIRE(reader.bottom_visible() == false);
		REQUIRE(reader.column_width(0) == 150);
		REQUIRE(reader.column_width(1) == 250);
		REQUIRE(reader.column_width(2) == 350);
		REQUIRE(reader.column_width(3) == 90);
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_window_x, round-trip of window geometry", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_window_x(50);
		store.set_window_y(60);
		store.set_window_width(1920);
		store.set_window_height(1080);
		store.set_window_maximized(true);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.window_x() == 50);
		REQUIRE(reader.window_y() == 60);
		REQUIRE(reader.window_width() == 1920);
		REQUIRE(reader.window_height() == 1080);
		REQUIRE(reader.window_maximized() == true);
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_shortcut, round-trip per action", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_shortcut("copy_original", "F8");
		store.set_shortcut("set_in_progress", "F9");
		store.set_shortcut("set_translated", "F10");
		store.set_shortcut("set_untranslated", "Del");
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.shortcut("copy_original") == "F8");
		REQUIRE(reader.shortcut("set_in_progress") == "F9");
		REQUIRE(reader.shortcut("set_translated") == "F10");
		REQUIRE(reader.shortcut("set_untranslated") == "Del");
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::set_spell_aff_path, round-trip of spell check paths", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	{
		settings_store_t store(filename);
		store.set_spell_aff_path("dictionaries/pl_PL.aff");
		store.set_spell_dic_path("dictionaries/pl_PL.dic");
		store.set_spell_lang_index(2);
		store.sync();
	}

	{
		const settings_store_t reader(filename);
		REQUIRE(reader.spell_aff_path() == "dictionaries/pl_PL.aff");
		REQUIRE(reader.spell_dic_path() == "dictionaries/pl_PL.dic");
		REQUIRE(reader.spell_lang_index() == 2);
	}

	QFile::remove(filename);
}

TEST_CASE("settings_store_t::encoding_index, missing file returns defaults", "[i]")
{
	const auto filename = settings_filename();
	QFile::remove(filename);

	const settings_store_t store(filename);

	REQUIRE(store.encoding_index() == 0);
	REQUIRE(store.native_language().empty());
	REQUIRE(store.foreign_language().empty());
	REQUIRE(store.translation_language_index() == 0);
	REQUIRE(store.web_api_key("deepl").empty());
	REQUIRE(store.split_ratio() == Catch::Approx(0.5f));
	REQUIRE(store.sidebar_visible() == true);
	REQUIRE(store.workspace_roots().empty());

	QFile::remove(filename);
}

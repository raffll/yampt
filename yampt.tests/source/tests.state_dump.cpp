#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/state_dump.hpp>
#include <model/view_tree_model.hpp>
#include <scanner/plugin_scan.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <QJsonArray>
#include <QJsonObject>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result = type;
	const auto size = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size), 4);
	return result + data;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string result = rec_type;
	const auto size = static_cast<uint32_t>(subs.size());
	result.append(reinterpret_cast<const char *>(&size), 4);
	result.append(8, '\0');
	return result + subs;
}

std::string make_weapon(const std::string & id, const std::string & name)
{
	return make_record(
	    "WEAP",
	    make_sub("NAME", id + std::string(1, '\0')) + make_sub("FNAM", name + std::string(1, '\0')) +
	        make_sub("WPDT", std::string(32, '\0')));
}

std::string write_plugin(const std::string & filename, const std::string & records)
{
	const auto path = (test_temp::dir() / filename).string();
	std::ofstream file(path, std::ios::binary);
	const auto body = make_record("TES3", make_sub("HEDR", std::string(300, '\0'))) + records;
	file.write(body.data(), static_cast<std::streamsize>(body.size()));
	return path;
}

QJsonObject find_row(const QJsonArray & rows, const QString & label_start)
{
	for (const auto & row : rows)
	{
		if (row.toObject()["label"].toString().startsWith(label_start))
			return row.toObject();
		const auto nested = find_row(row.toObject()["children"].toArray(), label_start);
		if (!nested.isEmpty())
			return nested;
	}
	return {};
}

} // namespace

TEST_CASE("state_dump::parse, without --dump-state nothing is requested", "[u]")
{
	const auto result = state_dump::parse({ "yEditor.exe", "--console" });

	CHECK_FALSE(result.requested);
	CHECK_FALSE(result.options.has_value());
}

TEST_CASE("state_dump::parse, reads output, settings, merge flag, records and plugins in order", "[u]")
{
	const auto result = state_dump::parse({ "yEditor.exe",
	                                        "--dump-state",
	                                        "out.json",
	                                        "--settings",
	                                        "test.ini",
	                                        "--merge",
	                                        "--record",
	                                        "WEAP:iron dagger",
	                                        "--record",
	                                        "CELL:Balmora, Guild of Mages",
	                                        "C:/Data/Morrowind.esm",
	                                        "mod.esp" });

	REQUIRE(result.requested);
	REQUIRE(result.options.has_value());
	CHECK(result.options->output_path == "out.json");
	CHECK(result.options->settings_path == "test.ini");
	CHECK(result.options->merge);
	REQUIRE(result.options->records.size() == 2);
	CHECK(result.options->records[0] == std::pair<std::string, std::string> { "WEAP", "iron dagger" });
	CHECK(result.options->records[1] == std::pair<std::string, std::string> { "CELL", "Balmora, Guild of Mages" });
	CHECK(result.options->plugins == std::vector<std::string> { "C:/Data/Morrowind.esm", "mod.esp" });
	CHECK(result.options->folder.empty());
}

TEST_CASE("state_dump::parse, --folder replaces the plugin list", "[u]")
{
	const auto result =
	    state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--folder", "C:/Data Files", "--record", "A:b" });

	REQUIRE(result.options.has_value());
	CHECK(result.options->folder == "C:/Data Files");
	CHECK(result.options->plugins.empty());
}

TEST_CASE("state_dump::parse, --restore-session replaces the plugin list and the folder", "[u]")
{
	const auto result = state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--restore-session", "--record", "A:b" });
	REQUIRE(result.options.has_value());
	CHECK(result.options->session);
	CHECK(result.options->folder.empty());
	CHECK(result.options->plugins.empty());
	CHECK_FALSE(
	    state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--restore-session", "--folder", "d", "--record", "A:b" })
	        .error.empty());
	CHECK_FALSE(
	    state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--restore-session", "--record", "A:b", "a.esp" })
	        .error.empty());
}

TEST_CASE("state_dump::parse, reports missing, conflicting or malformed values", "[u]")
{
	CHECK_FALSE(state_dump::parse({ "yEditor.exe", "--dump-state" }).error.empty());
	CHECK_FALSE(state_dump::parse({ "yEditor.exe", "--dump-state", "--merge" }).error.empty());
	CHECK_FALSE(state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "a.esp" }).error.empty());
	CHECK_FALSE(state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--record", "WEAP:x" }).error.empty());
	CHECK_FALSE(
	    state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--record", "WEAPx", "a.esp" }).error.empty());
	CHECK_FALSE(state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--folder", "d", "--record", "A:b", "a.esp" })
	                .error.empty());
	CHECK_FALSE(
	    state_dump::parse({ "yEditor.exe", "--dump-state", "o.json", "--bogus", "--record", "WEAP:x", "a.esp" })
	        .error.empty());
}

TEST_CASE("state_dump::record_view_to_json, reads headers and rows through the model", "[i][qt]")
{
	const auto master = write_plugin("yampt_dump_view_master.esm", make_weapon("dump_dagger", "Iron Dagger"));
	const auto plugin = write_plugin("yampt_dump_view_plugin.esp", make_weapon("dump_dagger", "Steel Dagger"));

	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(master));
	REQUIRE(scan.load_plugin(plugin));
	scan.rebuild_conflicts();
	const auto * entry = scan.find("WEAP", "dump_dagger");
	REQUIRE(entry != nullptr);

	view_tree_model_t model;
	model.set_record(scan, *entry);
	const auto json = state_dump::record_view_to_json(model);

	const auto columns = json["columns"].toArray();
	REQUIRE(columns.size() == model.columnCount({}) - 1);
	CHECK(columns[0].toString().endsWith("yampt_dump_view_master.esm"));
	CHECK(columns[1].toString().endsWith("yampt_dump_view_plugin.esp"));

	const auto rows = json["rows"].toArray();
	CHECK(rows.size() == model.rowCount({}));

	const auto name_row = find_row(rows, "FNAM");
	REQUIRE_FALSE(name_row.isEmpty());
	CHECK(name_row["values"].toArray() == QJsonArray { QString("Iron Dagger"), QString("Steel Dagger") });
	CHECK(name_row["type"].toString() == "FNAM");
	CHECK(name_row["row_conflict"].toString() != "no_conflict");
	CHECK(name_row["cell_conflict"].toArray().size() == 2);

	std::filesystem::remove(master);
	std::filesystem::remove(plugin);
}

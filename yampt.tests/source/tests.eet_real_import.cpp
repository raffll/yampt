#include <catch2/catch_all.hpp>
#include <creator/dict_creator.hpp>
#include <creator/eet_dict_builder.hpp>
#include <io/codepage.hpp>
#include <io/dict_writer.hpp>
#include <io/eet_converter.hpp>
#include <io/eet_reader.hpp>
#include <utility/app_logger.hpp>
#include <utility/domain_types.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

// Real-data check of Import Against Source Plugin, hidden from the normal run.
// Runs the same steps as operation_executor_t::import_eet_with_plugin on a real
// EET file and its source plugin, then writes a report: per chapter, how many
// native entries got a translation, and every native entry left untranslated
// although the EET has a translated entry with the same original text.
//
// Run: set YAMPT_REAL_EET, YAMPT_REAL_PLUGIN (and optionally YAMPT_REAL_CODEPAGE
// = 1250/1251/1252, YAMPT_REAL_OUT = report folder), then
//   yampt.tests.exe "[.real]"
namespace {

std::string env_or_empty(const char * name)
{
	char * buffer = nullptr;
	size_t length = 0;
	if (_dupenv_s(&buffer, &length, name) != 0 || buffer == nullptr)
		return {};

	std::string value(buffer);
	std::free(buffer);
	return value;
}

codepage_t codepage_from_env()
{
	const auto value = env_or_empty("YAMPT_REAL_CODEPAGE");
	if (value == "1251")
		return codepage_t::windows_1251;

	if (value == "1252")
		return codepage_t::windows_1252;

	return codepage_t::windows_1250;
}

} // namespace

TEST_CASE("eet import, real EET against its source plugin", "[.real]")
{
	const auto eet_path = env_or_empty("YAMPT_REAL_EET");
	const auto plugin_path = env_or_empty("YAMPT_REAL_PLUGIN");
	if (eet_path.empty() || plugin_path.empty())
		SKIP("set YAMPT_REAL_EET and YAMPT_REAL_PLUGIN");

	const auto out_dir = env_or_empty("YAMPT_REAL_OUT").empty() ? std::filesystem::temp_directory_path().string()
	                                                            : env_or_empty("YAMPT_REAL_OUT");

	app_logger_t::reset_log();
	dict_creator_t creator(plugin_path);
	REQUIRE_FALSE(app_logger_t::has_error());

	eet_reader_t reader;
	REQUIRE(reader.load(eet_path));

	const eet_converter_t converter(reader.entries(), codepage_from_env());
	const auto referenced_places = creator.referenced_place_values();
	const auto filled = eet_dict_builder::build({ creator.get_dict(), converter.get_dict(), referenced_places });

	std::map<std::string, const record_entry_t *> pool_by_old_text;
	for (const auto & [type, chapter] : converter.get_dict())
	{
		for (const auto & entry : chapter.records)
		{
			if (entry.status == status_t::translated && entry.new_text != entry.old_text)
				pool_by_old_text.emplace(entry.old_text, &entry);
		}
	}

	std::ofstream report(std::filesystem::path(out_dir) / "eet_real_import_report.txt", std::ios::binary);
	report << "EET entries: " << reader.entries().size() << ", converted " << converter.converted_count()
	       << ", skipped " << converter.skipped_count() << "\n";

	size_t total_missed = 0;
	for (const auto & [type, chapter] : filled)
	{
		size_t translated = 0;
		size_t ambiguous = 0;
		std::string missed_lines;
		size_t missed = 0;
		size_t untranslated_samples = 0;
		for (const auto & entry : chapter.records)
		{
			if (entry.status == status_t::translated)
			{
				++translated;
				continue;
			}

			if (entry.status == status_t::ambiguous)
			{
				++ambiguous;
				continue;
			}

			if (pool_by_old_text.contains(entry.old_text))
				++missed;

			if (++untranslated_samples <= 8)
				missed_lines += "    untranslated: " + entry.key_text.substr(0, 90) + " | " + entry.old_text.substr(0, 70) +
				                "\n";
		}

		total_missed += missed;
		report << domain_types::type_to_str(type) << ": " << chapter.size() << " native, " << translated
		       << " translated, " << ambiguous << " ambiguous, " << missed << " missed although the EET has them\n"
		       << missed_lines;
	}

	report << "TOTAL missed: " << total_missed << "\n";
	dict_writer_t::write(filled, (std::filesystem::path(out_dir) / "eet_real_import.json").string());
	report.close();

	CHECK(total_missed == 0);
}

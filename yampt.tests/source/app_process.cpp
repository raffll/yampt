#include "app_process.hpp"

#include <catch2/catch_all.hpp>

#include <QCoreApplication>
#include <QProcess>
#include <QString>
#include <QStringList>

namespace app_process {

namespace {

constexpr int run_timeout_milliseconds = 180000;

#ifdef _WIN32
constexpr const char * executable_suffix = ".exe";
#else
constexpr const char * executable_suffix = "";
#endif

} // namespace

std::filesystem::path app_path(const std::string & app_name)
{
	const std::filesystem::path folder(QCoreApplication::applicationDirPath().toStdU16String());
	return folder / (app_name + executable_suffix);
}

run_result_t run(const std::string & app_name, const std::vector<std::string> & arguments)
{
	const auto path = app_path(app_name);
	INFO("the application " << path.string() << " is not built; build the solution before the [app] tests");
	REQUIRE(std::filesystem::exists(path));

	QStringList process_arguments;
	for (const auto & argument : arguments)
		process_arguments << QString::fromStdString(argument);

	QProcess process;
	process.setProcessChannelMode(QProcess::MergedChannels);
	process.setStandardInputFile(QProcess::nullDevice());
	process.start(QString::fromStdU16String(path.u16string()), process_arguments);

	run_result_t result;
	result.finished = process.waitForFinished(run_timeout_milliseconds);
	if (!result.finished)
	{
		process.kill();
		process.waitForFinished();
	}

	result.exit_code = process.exitCode();
	result.output = process.readAll().toStdString();
	return result;
}

} // namespace app_process

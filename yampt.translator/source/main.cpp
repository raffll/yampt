#include "controller/translator_state_dump.hpp"
#include "main_window.hpp"
#include <utility/app_logger.hpp>
#include <launch_options.hpp>
#include <log_mirror.hpp>
#include <resource_paths.hpp>
#include <settings_store.hpp>
#include <theme_system.hpp>
#include <QApplication>
#include <QFileInfo>
#include <QIcon>
#include <QLocale>
#include <QPalette>
#include <QStyleFactory>
#include <QTranslator>

int main(int argc, char * argv[])
{
	QApplication app(argc, argv);
	app.setStyle(QStyleFactory::create("Fusion"));
	app.setWindowIcon(QIcon(":/icons/yampt-translator.svg"));

	std::vector<std::string> arguments;
	for (const auto & argument : QApplication::arguments())
		arguments.push_back(argument.toStdString());

	const auto options = launch_options::parse(arguments);
	app_logger_t::set_debug(options.debug);
	log_mirror_t::instance().start({ log_mirror_t::default_log_path("yTranslator"), options.console });

	QTranslator translator;
	const auto ui_languages = QLocale::system().uiLanguages();
	for (const auto & locale : ui_languages)
	{
		if (translator.load(
		        "yTranslator_" + QLocale(locale).name(), QString::fromStdString(resource_paths::translations_dir())))
		{
			app.installTranslator(&translator);
			break;
		}
	}

	const auto dump = translator_state_dump::parse(arguments);
	const auto settings_file = dump.options && !dump.options->settings_path.empty()
	                               ? QFileInfo(QString::fromStdString(dump.options->settings_path)).absoluteFilePath()
	                               : QStringLiteral("yTranslator.ini");
	settings_store_t startup_settings(settings_file);
	theme_system_t::instance().set_theme(startup_settings.theme());
	theme_system_t::instance().apply_to_application();

	if (dump.requested)
	{
		if (!dump.options)
		{
			app_logger_t::add_log("[error] dump-state: " + dump.error + "\r\n");
			return translator_state_dump::exit_bad_options;
		}

		return translator_state_dump::run(*dump.options);
	}

	main_window_t window;
	window.showMaximized();

	return app.exec();
}

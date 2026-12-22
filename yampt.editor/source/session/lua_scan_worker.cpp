#include "lua_scan_worker.hpp"
#include <exception>
#include <string>

lua_scan_worker_t::lua_scan_worker_t(QObject * parent)
    : QThread(parent)
{
	qRegisterMetaType<lua_scan_result_t>();
}

void lua_scan_worker_t::start_scan(const lua_scan_request_t & request)
{
	m_request = request;
	start();
}

void lua_scan_worker_t::cancel_scan()
{
	m_scanner.cancel();
}

void lua_scan_worker_t::run()
{
	try
	{
		const auto result = m_scanner.scan(m_request);
		emit scan_complete(result);
	}
	catch (const std::exception & exception)
	{
		lua_scan_result_t failed_result;
		failed_result.warnings.push_back(std::string("[error] lua scan failed: ") + exception.what());
		emit scan_complete(failed_result);
	}
}

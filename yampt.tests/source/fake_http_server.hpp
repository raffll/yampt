#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <QByteArray>
#include <QTcpServer>

struct captured_request_t
{
	std::string method;
	std::string target;
	std::unordered_map<std::string, std::string> headers;
	QByteArray body;
};

class fake_http_server_t
{
public:
	explicit fake_http_server_t(std::string response_body);

	quint16 port() const;
	bool request_received() const;
	const captured_request_t & request() const;

private:
	void accept_connection();
	void read_request(QTcpSocket * socket, const std::shared_ptr<QByteArray> & buffer);

	QTcpServer m_server;
	std::string m_response_body;
	captured_request_t m_request;
	bool m_request_received = false;
};

#include "fake_http_server.hpp"
#include <QHostAddress>
#include <QTcpSocket>

namespace {

constexpr int header_terminator_size = 4;

captured_request_t parse_head(const QByteArray & head)
{
	captured_request_t request;
	const auto lines = head.split('\n');

	const auto request_line = lines.first().trimmed().split(' ');
	request.method = request_line.at(0).toStdString();
	request.target = request_line.at(1).toStdString();

	for (qsizetype index = 1; index < lines.size(); ++index)
	{
		const auto line = lines.at(index).trimmed();
		const auto colon = line.indexOf(':');
		if (colon < 0)
			continue;

		const auto header_name = line.left(colon).trimmed().toLower().toStdString();
		request.headers[header_name] = line.mid(colon + 1).trimmed().toStdString();
	}

	return request;
}

bool is_request_complete(const QByteArray & buffer)
{
	const auto head_end = buffer.indexOf("\r\n\r\n");
	if (head_end < 0)
		return false;

	const auto request = parse_head(buffer.left(head_end));
	const auto length_it = request.headers.find("content-length");
	const qsizetype body_length = (length_it == request.headers.end()) ? 0 : std::stoll(length_it->second);

	return buffer.size() >= head_end + header_terminator_size + body_length;
}

} // namespace

fake_http_server_t::fake_http_server_t(std::string response_body, std::string status_line)
    : m_response_body(std::move(response_body))
    , m_status_line(std::move(status_line))
{
	m_server.listen(QHostAddress::LocalHost, 0);
	QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this]() { accept_connection(); });
}

quint16 fake_http_server_t::port() const
{
	return m_server.serverPort();
}

bool fake_http_server_t::request_received() const
{
	return m_request_received;
}

const captured_request_t & fake_http_server_t::request() const
{
	return m_request;
}

void fake_http_server_t::accept_connection()
{
	auto * socket = m_server.nextPendingConnection();
	const auto buffer = std::make_shared<QByteArray>();
	QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer]() { read_request(socket, buffer); });
	QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
}

void fake_http_server_t::read_request(QTcpSocket * socket, const std::shared_ptr<QByteArray> & buffer)
{
	buffer->append(socket->readAll());
	if (!is_request_complete(*buffer))
		return;

	const auto head_end = buffer->indexOf("\r\n\r\n");
	m_request = parse_head(buffer->left(head_end));
	m_request.body = buffer->mid(head_end + header_terminator_size);
	m_request_received = true;

	const auto body = QByteArray::fromStdString(m_response_body);
	socket->write(QByteArray::fromStdString("HTTP/1.1 " + m_status_line));
	socket->write("\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: ");
	socket->write(QByteArray::number(body.size()));
	socket->write("\r\n\r\n");
	socket->write(body);
	socket->disconnectFromHost();
}

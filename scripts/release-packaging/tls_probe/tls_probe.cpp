#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslSocket>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

int main(int argc, char * argv[])
{
	QCoreApplication application(argc, argv);
	QTextStream output(stdout);
	if (argc > 2)
		output << "set_backend=" << (QSslSocket::setActiveBackend(QString::fromLocal8Bit(argv[2])) ? "yes" : "no") << "\n";
	output << "backends=" << QSslSocket::availableBackends().join(',') << "\n";
	output << "active=" << QSslSocket::activeBackend() << "\n";
	output << "supports_ssl=" << (QSslSocket::supportsSsl() ? "yes" : "no") << "\n";
	if (argc < 2)
		return 0;
	QNetworkAccessManager network;
	auto * reply = network.get(QNetworkRequest(QUrl(QString::fromLocal8Bit(argv[1]))));
	QObject::connect(reply, &QNetworkReply::finished, [&]()
	{
		const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		output << "https_error=" << reply->error() << " http_status=" << status << " text=" << reply->errorString() << "\n";
		output.flush();
		application.exit(reply->error() == QNetworkReply::NoError ? 0 : 1);
	});
	QTimer::singleShot(20000, &application, [&]() { application.exit(2); });
	return application.exec();
}

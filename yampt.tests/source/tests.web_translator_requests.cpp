#include "fake_http_server.hpp"
#include <catch2/catch_all.hpp>
#include <translator/web_translator.hpp>
#include <filesystem>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

namespace {

constexpr int exchange_timeout_milliseconds = 10000;
const std::string source_text = "Hello world & more";
const std::string target_language = "es";
const std::string api_key_value = "test-key-123";

struct provider_case_t
{
	std::string file_name;
	std::unordered_map<std::string, std::string> settings;
	std::string response_body;
	std::string endpoint_query;
	std::string target = target_language;
	std::string source;
};

struct exchange_t
{
	captured_request_t request;
	translation_suggestion_t result;
	bool finished = false;
};

std::filesystem::path shipped_provider_path(const std::string & file_name)
{
	const auto repository_root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
	return repository_root / "providers" / file_name;
}

web_translator_config_t local_config(const provider_case_t & provider_case, quint16 port)
{
	auto config = web_translator_config::load_single(shipped_provider_path(provider_case.file_name).string());

	QUrl endpoint(QString::fromStdString(config.endpoint));
	endpoint.setScheme("http");
	endpoint.setHost("127.0.0.1");
	endpoint.setPort(port);

	config.endpoint = endpoint.toString().toStdString();
	if (!provider_case.endpoint_query.empty())
		config.endpoint += "?" + provider_case.endpoint_query;

	return config;
}

exchange_t run_exchange(const provider_case_t & provider_case)
{
	fake_http_server_t server(provider_case.response_body);
	web_translator_t translator(local_config(provider_case, server.port()));
	translator.set_provider_settings(provider_case.settings);
	if (!provider_case.source.empty())
		translator.set_source_language(provider_case.source);

	exchange_t exchange;
	QEventLoop loop;
	QObject::connect(
	    &translator,
	    &web_translator_t::translation_finished,
	    &loop,
	    [&exchange, &loop](translation_suggestion_t result)
	{
		exchange.result = result;
		exchange.finished = true;
		loop.quit();
	});
	QTimer::singleShot(exchange_timeout_milliseconds, &loop, &QEventLoop::quit);

	translator.translate(source_text, provider_case.target);
	loop.exec();

	exchange.request = server.request();
	return exchange;
}

QJsonObject body_object(const exchange_t & exchange)
{
	return QJsonDocument::fromJson(exchange.request.body).object();
}

QUrlQuery form_fields(const exchange_t & exchange)
{
	return QUrlQuery(QString::fromUtf8(exchange.request.body));
}

const std::string & header_value(const exchange_t & exchange, const std::string & header_name)
{
	static const std::string missing = "<missing header>";
	const auto header_it = exchange.request.headers.find(header_name);
	return (header_it == exchange.request.headers.end()) ? missing : header_it->second;
}

} // namespace

TEST_CASE("web_translator_t::translate, chatgpt provider sends openai chat request and parses reply", "[i]")
{
	const auto exchange = run_exchange({ "chatgpt.json",
	                                     { { "api_key", api_key_value }, { "model", "gpt-test" } },
	                                     R"({"choices":[{"message":{"role":"assistant","content":"Hola mundo"}}]})" });

	REQUIRE(exchange.finished);
	CHECK(exchange.result.success);
	CHECK(exchange.result.text == "Hola mundo");
	CHECK(exchange.request.method == "POST");
	CHECK(exchange.request.target == "/v1/chat/completions");
	CHECK(header_value(exchange, "authorization") == "Bearer " + api_key_value);
	CHECK(header_value(exchange, "content-type") == "application/json");

	const auto body = body_object(exchange);
	CHECK(body["model"].toString() == "gpt-test");
	CHECK(body["max_tokens"].toString() == "4096");

	const auto messages = body["messages"].toArray();
	REQUIRE(messages.size() == 2);
	CHECK(messages[0].toObject()["role"].toString() == "system");
	CHECK(messages[1].toObject()["role"].toString() == "user");
	CHECK(messages[1].toObject()["content"].toString().toStdString() == source_text);
}

TEST_CASE("web_translator_t::translate, claude provider sends anthropic request and parses reply", "[i]")
{
	const auto exchange = run_exchange({ "claude.json",
	                                     { { "api_key", api_key_value }, { "model", "claude-test" } },
	                                     R"({"content":[{"type":"text","text":"Hola mundo"}]})" });

	REQUIRE(exchange.finished);
	CHECK(exchange.result.success);
	CHECK(exchange.result.text == "Hola mundo");
	CHECK(exchange.request.method == "POST");
	CHECK(exchange.request.target == "/v1/messages");
	CHECK(header_value(exchange, "x-api-key") == api_key_value);
	CHECK(header_value(exchange, "anthropic-version") == "2023-06-01");
	CHECK(header_value(exchange, "content-type") == "application/json");

	const auto body = body_object(exchange);
	CHECK(body["model"].toString() == "claude-test");
	CHECK(body["max_tokens"].toString() == "4096");
	CHECK_FALSE(body["system"].toString().isEmpty());

	const auto messages = body["messages"].toArray();
	REQUIRE(messages.size() == 1);
	CHECK(messages[0].toObject()["role"].toString() == "user");
	CHECK(messages[0].toObject()["content"].toString().toStdString() == source_text);
}

TEST_CASE("web_translator_t::translate, deepl provider sends form request and parses reply", "[i]")
{
	const auto exchange = run_exchange(
	    { "deepl.json", { { "api_key", api_key_value } }, R"({"translations":[{"text":"Hola mundo"}]})" });

	REQUIRE(exchange.finished);
	CHECK(exchange.result.success);
	CHECK(exchange.result.text == "Hola mundo");
	CHECK(exchange.request.method == "POST");
	CHECK(exchange.request.target == "/v2/translate");
	CHECK(header_value(exchange, "authorization") == "DeepL-Auth-Key " + api_key_value);
	CHECK(header_value(exchange, "content-type") == "application/x-www-form-urlencoded");

	const auto fields = form_fields(exchange);
	CHECK(fields.queryItemValue("text", QUrl::FullyDecoded).toStdString() == source_text);
	CHECK(fields.queryItemValue("target_lang").toStdString() == "ES");
	CHECK(fields.queryItemValue("source_lang").toStdString() == "EN");
}

TEST_CASE("web_translator_t::translate, deepl provider reports an unsupported target language", "[i]")
{
	web_translator_t translator(web_translator_config::load_single(shipped_provider_path("deepl.json").string()));
	translator.set_provider_settings({ { "api_key", api_key_value } });

	std::vector<translation_suggestion_t> results;
	QObject::connect(
	    &translator,
	    &web_translator_t::translation_finished,
	    [&results](translation_suggestion_t result) { results.push_back(result); });

	translator.translate(source_text, "ca");

	REQUIRE(results.size() == 1);
	CHECK_FALSE(results[0].success);
	CHECK(results[0].error == "DeepL does not support the target language ca");
}

TEST_CASE("web_translator_t::translate, deepl provider reports an unsupported source language", "[i]")
{
	web_translator_t translator(web_translator_config::load_single(shipped_provider_path("deepl.json").string()));
	translator.set_provider_settings({ { "api_key", api_key_value } });
	translator.set_source_language("gl");
	std::vector<translation_suggestion_t> results;
	QObject::connect(
	    &translator,
	    &web_translator_t::translation_finished,
	    [&results](translation_suggestion_t result) { results.push_back(result); });
	translator.translate(source_text, "es");
	REQUIRE(results.size() == 1);
	CHECK_FALSE(results[0].success);
	CHECK(results[0].error == "DeepL does not support the source language gl");
}

TEST_CASE("web_translator_t::translate, deepl provider sends the regional codes for Latin American Spanish", "[i]")
{
	const auto exchange = run_exchange({ "deepl.json",
	                                     { { "api_key", api_key_value } },
	                                     R"({"translations":[{"text":"Hola mundo"}]})",
	                                     "",
	                                     "es-la",
	                                     "es-la" });
	REQUIRE(exchange.finished);
	const auto fields = form_fields(exchange);
	CHECK(fields.queryItemValue("target_lang").toStdString() == "ES-419");
	CHECK(fields.queryItemValue("source_lang").toStdString() == "ES");
}

TEST_CASE("web_translator_t::translate, deepl provider sends the regional codes for Portuguese", "[i]")
{
	const auto brazil = run_exchange({ "deepl.json",
	                                   { { "api_key", api_key_value } },
	                                   R"({"translations":[{"text":"Ola"}]})",
	                                   "",
	                                   "pt-br",
	                                   "pt-br" });
	REQUIRE(brazil.finished);
	CHECK(form_fields(brazil).queryItemValue("target_lang").toStdString() == "PT-BR");
	CHECK(form_fields(brazil).queryItemValue("source_lang").toStdString() == "PT");
	const auto portugal = run_exchange({ "deepl.json",
	                                     { { "api_key", api_key_value } },
	                                     R"({"translations":[{"text":"Ola"}]})",
	                                     "",
	                                     "pt",
	                                     "en" });
	REQUIRE(portugal.finished);
	CHECK(form_fields(portugal).queryItemValue("target_lang").toStdString() == "PT-PT");
	CHECK(form_fields(portugal).queryItemValue("source_lang").toStdString() == "EN");
}

TEST_CASE("web_translator_t::translate, google provider sends the base code for Brazilian Portuguese", "[i]")
{
	const auto exchange = run_exchange({ "google.json",
	                                     { { "api_key", api_key_value } },
	                                     R"({"data":{"translations":[{"translatedText":"Ola"}]}})",
	                                     "",
	                                     "pt-br",
	                                     "en" });
	REQUIRE(exchange.finished);
	CHECK(body_object(exchange)["target"].toString() == "pt");
}

TEST_CASE("web_translator_config::load_single, deepl endpoint host is chosen from the api key", "[i]")
{
const auto config = web_translator_config::load_single(shipped_provider_path("deepl.json").string());
CHECK(config.display_name == "DeepL");
CHECK(config.endpoint == "https://{{deepl_api_host}}/v2/translate");
}

TEST_CASE("web_translator_t::translate, deepl request expands the host placeholder to the free host for an fx key", "[i]")
{
	const auto exchange = run_exchange({ "deepl.json",
	                                     { { "api_key", "free-key-123:fx" } },
	                                     R"({"translations":[{"text":"Hola mundo"}]})",
	                                     "host={{deepl_api_host}}" });
	REQUIRE(exchange.finished);
	CHECK(exchange.request.target == "/v2/translate?host=api-free.deepl.com");
}

TEST_CASE("web_translator_t::translate, deepl request expands the host placeholder to the paid host for a paid key", "[i]")
{
	const auto exchange = run_exchange({ "deepl.json",
	                                     { { "api_key", "paid-key-123" } },
	                                     R"({"translations":[{"text":"Hola mundo"}]})",
	                                     "host={{deepl_api_host}}" });
	REQUIRE(exchange.finished);
	CHECK(exchange.request.target == "/v2/translate?host=api.deepl.com");
}

TEST_CASE("web_translator_t::translate, deepl request expands the host placeholder to the free host for an fx key with surrounding whitespace", "[i]")
{
	const auto exchange = run_exchange({ "deepl.json",
	                                     { { "api_key", " free-key-123:fx\t" } },
	                                     R"({"translations":[{"text":"Hola mundo"}]})",
	                                     "host={{deepl_api_host}}" });
	REQUIRE(exchange.finished);
	CHECK(exchange.request.target == "/v2/translate?host=api-free.deepl.com");
}

TEST_CASE("web_translator_t::translate, deepl request trims the api key in the header and picks the free host", "[i]")
{
	const auto exchange = run_exchange({ "deepl.json",
                                     { { "api_key", " free-key-123:fx\t" } },
                                     R"({"translations":[{"text":"Hola mundo"}]})",
                                     "host={{deepl_api_host}}" });
	REQUIRE(exchange.finished);
	CHECK(exchange.request.target == "/v2/translate?host=api-free.deepl.com");
	CHECK(header_value(exchange, "authorization") == "DeepL-Auth-Key free-key-123:fx");
}
TEST_CASE("web_translator_t::translate, chatgpt request trims the api key", "[i]")
{
	const auto exchange = run_exchange({ "chatgpt.json",
                                     { { "api_key", "  test-key-123 " }, { "model", "gpt-test" } },
                                     R"({"choices":[{"message":{"role":"assistant","content":"Hola mundo"}}]})" });
	REQUIRE(exchange.finished);
	CHECK(header_value(exchange, "authorization") == "Bearer test-key-123");
}
TEST_CASE("web_translator_t::translate, google provider sends json request and parses reply", "[i]")
{
	const auto exchange = run_exchange(
	    { "google.json",
	      { { "api_key", api_key_value } },
	      R"({"data":{"translations":[{"translatedText":"Hola mundo"}]}})" });

	REQUIRE(exchange.finished);
	CHECK(exchange.result.success);
	CHECK(exchange.result.text == "Hola mundo");
	CHECK(exchange.request.method == "POST");
	CHECK(exchange.request.target == "/language/translate/v2");
	CHECK(header_value(exchange, "x-goog-api-key") == api_key_value);
	CHECK(header_value(exchange, "content-type") == "application/json");

	const auto body = body_object(exchange);
	CHECK(body["q"].toString().toStdString() == source_text);
	CHECK(body["target"].toString().toStdString() == target_language);
	CHECK(body["source"].toString() == "en");
	CHECK(body["format"].toString() == "text");
}

TEST_CASE("web_translator_t::translate, google free provider sends query request and parses reply", "[i]")
{
	const auto exchange = run_exchange({ "google_free.json", {}, R"([[["Hola mundo","Hello world",null,null,1]],null,"en"])" });

	REQUIRE(exchange.finished);
	CHECK(exchange.result.success);
	CHECK(exchange.result.text == "Hola mundo");
	CHECK(exchange.request.method == "GET");
	CHECK(exchange.request.body.isEmpty());

	const QUrl target_url(QString::fromStdString(exchange.request.target));
	CHECK(target_url.path() == "/translate_a/single");

	const QUrlQuery query(target_url);
	CHECK(query.queryItemValue("client") == "gtx");
	CHECK(query.queryItemValue("sl") == "en");
	CHECK(query.queryItemValue("tl").toStdString() == target_language);
	CHECK(query.queryItemValue("dt") == "t");
	CHECK(query.queryItemValue("q", QUrl::FullyDecoded).toStdString() == source_text);
}

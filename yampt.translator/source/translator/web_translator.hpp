#pragma once

#include "translator.hpp"
#include "web_translator_config.hpp"
#include <functional>
#include <string>
#include <translation_example.hpp>
#include <unordered_map>
#include <vector>
#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

class web_translator_t : public QObject, public translator_t
{
	Q_OBJECT

public:
	explicit web_translator_t(const web_translator_config_t & config, QObject * parent = nullptr);

	std::string name() const override;
	bool is_available() const override;
	bool is_async() const override;
	bool has_quota() const override;
	int remaining_quota() const override;

	void translate(const std::string & text, const std::string & target_lang) override;

	void set_api_key(const std::string & key);
	std::string api_key() const;

	void set_provider_settings(const std::unordered_map<std::string, std::string> & settings);
	void set_setting(const std::string & key, const std::string & value);

	void fetch_models();

	void set_source_language(const std::string & language);
	std::string source_language() const;

	void set_system_prompt(const std::string & prompt);

	const web_translator_config_t & config() const;

	void set_glossary_fn(std::function<std::string(const std::string &)> glossary_fn);

	void set_examples(const std::vector<translation_example_t> & examples);

signals:
	void translation_finished(translation_suggestion_t result);
	void models_fetched(std::vector<std::string> models);
	void models_fetch_failed(std::string error);

private:
	void send_simple_request(const std::string & text, const std::string & target_lang);
	void send_chat_request(const std::string & text, const std::string & target_lang);
	void on_reply_finished(QNetworkReply * reply);
	std::string resolve_language_codes(const std::string & target_lang);
	std::string expand_template(const std::string & tmpl, const std::string & text, const std::string & target_lang)
	    const;
	std::string extract_response(const QByteArray & data) const;
	std::vector<std::string> extract_model_list(const QByteArray & data) const;

	web_translator_config_t m_config;
	QNetworkAccessManager * m_network = nullptr;
	std::unordered_map<std::string, std::string> m_settings;
	std::string m_source_language = "en";
	std::string m_target_language_code;
	std::string m_source_language_code;
	int m_chars_used = 0;
	std::function<std::string(const std::string &)> m_glossary_fn;
	std::vector<translation_example_t> m_examples;
};

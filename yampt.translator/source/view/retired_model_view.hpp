#pragma once
#include <functional>
#include <string>
#include <vector>
#include <QLabel>

class QComboBox;

struct model_choices_t
{
	std::vector<std::string> offered_models;
	std::string saved_model;
};

class retired_model_view_t : public QLabel
{
	Q_OBJECT

public:
	explicit retired_model_view_t(QWidget * parent = nullptr);

	void set_offered_models(const std::vector<std::string> & offered_models);
	void show_for_model(const std::string & model_name);
	void show_models(QComboBox & combo, const model_choices_t & choices);
	void bind_model_combo(QComboBox & combo, std::function<std::string()> saved_model_function);
	void show_fetched_models(const std::vector<std::string> & fetched_models);

private:
	std::vector<std::string> m_offered_models;
	QComboBox * m_model_combo = nullptr;
	std::function<std::string()> m_saved_model_function;
};

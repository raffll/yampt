#pragma once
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

private:
	std::vector<std::string> m_offered_models;
};
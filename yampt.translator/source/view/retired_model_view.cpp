#include "retired_model_view.hpp"
#include "../translator/model_list_utils.hpp"
#include <QComboBox>
#include <QSignalBlocker>

retired_model_view_t::retired_model_view_t(QWidget * parent)
    : QLabel(parent)
{
	setWordWrap(true);
	setStyleSheet("color: rgb(200, 60, 60);");
	hide();
}

void retired_model_view_t::set_offered_models(const std::vector<std::string> & offered_models)
{
	m_offered_models = offered_models;
}

void retired_model_view_t::show_for_model(const std::string & model_name)
{
	const bool retired = model_list_utils::is_retired_model(m_offered_models, model_name);
	setVisible(retired);
	if (!retired)
		return;

	setText(tr("The saved model '%1' is no longer offered by this provider. Select another model.")
	            .arg(QString::fromStdString(model_name)));
}

void retired_model_view_t::bind_model_combo(QComboBox & combo, std::function<std::string()> saved_model_function)
{
	m_model_combo = &combo;
	m_saved_model_function = std::move(saved_model_function);
}

void retired_model_view_t::show_fetched_models(const std::vector<std::string> & fetched_models)
{
	show_models(*m_model_combo, { fetched_models, m_saved_model_function() });
}

void retired_model_view_t::show_models(QComboBox & combo, const model_choices_t & choices)
{
	const auto listed = model_list_utils::choices_with_saved_model(choices.offered_models, choices.saved_model);
	{
		const QSignalBlocker blocker(&combo);
		combo.clear();
		for (const auto & model : listed)
			combo.addItem(QString::fromStdString(model));
		const int selected_index = combo.findText(QString::fromStdString(choices.saved_model));
		combo.setCurrentIndex(selected_index >= 0 ? selected_index : 0);
	}
	set_offered_models(choices.offered_models);
	show_for_model(choices.saved_model);
}

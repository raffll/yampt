#include "retired_model_view.hpp"
#include "../translator/model_list_utils.hpp"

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
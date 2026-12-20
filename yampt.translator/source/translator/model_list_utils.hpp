#pragma once

#include <string>
#include <vector>

class QJsonDocument;

namespace model_list_utils {

struct model_list_path_t
{
	std::string models_path;
	std::string models_id_key;
};

std::vector<std::string> extract_model_list(const QJsonDocument & document, const model_list_path_t & path);

std::string choose_selected_model(
    const std::string & previous_model,
    const std::vector<std::string> & new_list,
    const std::string & default_model);

bool is_model_listed(const std::vector<std::string> & choices, const std::string & model_name);

std::string saved_or_default_model(const std::string & saved_model, const std::string & default_model);
bool is_retired_model(const std::vector<std::string> & choices, const std::string & model_name);
std::vector<std::string> choices_with_saved_model(
    const std::vector<std::string> & choices,
    const std::string & saved_model);

} // namespace model_list_utils

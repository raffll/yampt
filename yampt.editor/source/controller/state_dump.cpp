#include "state_dump.hpp"
#include "../model/view_tree_model.hpp"
#include <QJsonArray>

namespace state_dump {

namespace {

constexpr const char * dump_flag = "--dump-state";
constexpr const char * settings_flag = "--settings";
constexpr const char * folder_flag = "--folder";
constexpr const char * merge_flag = "--merge";
constexpr const char * session_flag = "--restore-session";
constexpr const char * record_flag = "--record";

bool is_app_flag(const std::string & argument)
{
	return argument == "--console" || argument == "--debug";
}

const char * conflict_this_name(conflict_this_t value)
{
	switch (value)
	{
	case conflict_this_t::unknown:
		return "unknown";
	case conflict_this_t::ignored:
		return "ignored";
	case conflict_this_t::master:
		return "master";
	case conflict_this_t::identical_to_master:
		return "identical_to_master";
	case conflict_this_t::override_wins:
		return "override_wins";
	case conflict_this_t::conflict_wins:
		return "conflict_wins";
	case conflict_this_t::conflict_loses:
		return "conflict_loses";
	case conflict_this_t::deleted:
		return "deleted";
	}
	return "unknown";
}

const char * conflict_all_name(conflict_all_t value)
{
	switch (value)
	{
	case conflict_all_t::unknown:
		return "unknown";
	case conflict_all_t::only_one:
		return "only_one";
	case conflict_all_t::no_conflict:
		return "no_conflict";
	case conflict_all_t::override_benign:
		return "override_benign";
	case conflict_all_t::conflict:
		return "conflict";
	}
	return "unknown";
}

QJsonArray rows_to_json(const view_tree_model_t & model, const QModelIndex & parent)
{
	QJsonArray rows;
	const int column_count = model.columnCount(parent);
	for (int row = 0; row < model.rowCount(parent); ++row)
	{
		const auto label_index = model.index(row, 0, parent);
		QJsonObject object;
		object["label"] = model.data(label_index, Qt::DisplayRole).toString();

		QJsonArray values;
		for (int column = 1; column < column_count; ++column)
			values.append(model.data(model.index(row, column, parent), Qt::DisplayRole).toString());
		object["values"] = values;

		if (const auto * node = model.node_from_index(label_index))
		{
			object["type"] = QString::fromStdString(node->type);
			object["row_conflict"] = conflict_all_name(node->row_conflict_all);
			QJsonArray cell_conflicts;
			for (const auto conflict : node->cell_conflict_this)
				cell_conflicts.append(conflict_this_name(conflict));
			object["cell_conflict"] = cell_conflicts;
		}

		if (model.rowCount(label_index) > 0)
			object["children"] = rows_to_json(model, label_index);

		rows.append(object);
	}
	return rows;
}

int plugin_source_count(const options_t & options)
{
	return static_cast<int>(!options.folder.empty()) + static_cast<int>(options.session)
	       + static_cast<int>(!options.plugins.empty());
}
} // namespace

parse_result_t parse(const std::vector<std::string> & arguments)
{
	parse_result_t result;
	options_t options;

	for (size_t index = 1; index < arguments.size(); ++index)
	{
		const auto & argument = arguments[index];
		const bool has_value = index + 1 < arguments.size();
		const auto take_value = [&](const char * flag) -> bool
		{
			if (has_value && arguments[index + 1].rfind("--", 0) != 0)
				return true;
			result.error = std::string(flag) + " needs a value";
			return false;
		};

		if (argument == dump_flag)
		{
			result.requested = true;
			if (!take_value(dump_flag))
				return result;
			options.output_path = arguments[++index];
		}
		else if (argument == settings_flag)
		{
			if (!take_value(settings_flag))
				return result;
			options.settings_path = arguments[++index];
		}
		else if (argument == folder_flag)
		{
			if (!take_value(folder_flag))
				return result;
			options.folder = arguments[++index];
		}
		else if (argument == merge_flag)
		{
			options.merge = true;
		}
		else if (argument == session_flag)
		{
			options.session = true;
		}
		else if (argument == record_flag)
		{
			if (!take_value(record_flag))
				return result;
			const auto & value = arguments[++index];
			const auto separator = value.find(':');
			if (separator == std::string::npos || separator == 0 || separator + 1 == value.size())
			{
				result.error = "--record needs TYPE:ID";
				return result;
			}
			options.records.emplace_back(value.substr(0, separator), value.substr(separator + 1));
		}
		else if (is_app_flag(argument))
		{
			continue;
		}
		else if (argument.rfind("--", 0) == 0)
		{
			result.error = "unknown option " + argument;
			return result;
		}
		else
		{
			options.plugins.push_back(argument);
		}
	}

	if (!result.requested)
		return result;

	if (options.records.empty())
		result.error = "--dump-state needs at least one --record TYPE:ID";
	else if (plugin_source_count(options) != 1)
		result.error = "--dump-state needs exactly one of --folder <path>, --restore-session or a list of plugins";
	else
		result.options = std::move(options);

	return result;
}

QJsonObject record_view_to_json(const view_tree_model_t & model)
{
	QJsonObject record;

	QJsonArray columns;
	for (int section = 1; section < model.columnCount({}); ++section)
		columns.append(model.headerData(section, Qt::Horizontal, Qt::DisplayRole).toString());
	record["columns"] = columns;
	record["rows"] = rows_to_json(model, {});

	return record;
}

} // namespace state_dump

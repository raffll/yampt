#include "translator_state_dump.hpp"
#include <array>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace translator_state_dump {

namespace {

constexpr std::string_view dump_flag = "--dump-state";
constexpr std::string_view settings_flag = "--settings";
constexpr std::string_view steps_flag = "--steps";
constexpr const char * step_key = "step";

enum class field_t
{
	file_path,
	row,
	text_value,
	status,
	label,
	dump_name,
	case_sensitive,
	regex,
	all_dicts,
	columns
};

using field_mask_t = unsigned;

constexpr field_mask_t field_bit(field_t field)
{
	return 1U << static_cast<unsigned>(field);
}

constexpr std::array<std::pair<field_t, std::string_view>, 10> field_names { {
	{ field_t::file_path, "path" },
	{ field_t::row, "row" },
	{ field_t::text_value, "text" },
	{ field_t::status, "status" },
	{ field_t::label, "label" },
	{ field_t::dump_name, "name" },
	{ field_t::case_sensitive, "case_sensitive" },
	{ field_t::regex, "regex" },
	{ field_t::all_dicts, "all_dicts" },
	{ field_t::columns, "columns" },
} };

struct step_spec_t
{
	std::string_view step_text;
	step_kind_t step_kind;
	field_mask_t required_fields;
	field_mask_t optional_fields;
};

constexpr field_mask_t search_fields = field_bit(field_t::text_value) | field_bit(field_t::case_sensitive) |
                                       field_bit(field_t::regex) | field_bit(field_t::all_dicts) |
                                       field_bit(field_t::columns);

constexpr std::array<step_spec_t, 11> step_table { {
	{ "open", step_kind_t::open, field_bit(field_t::file_path), 0 },
	{ "select", step_kind_t::select, field_bit(field_t::row), 0 },
	{ "type", step_kind_t::type, field_bit(field_t::text_value), 0 },
	{ "commit", step_kind_t::commit, 0, 0 },
	{ "copy_original", step_kind_t::copy_original, 0, 0 },
	{ "set_status", step_kind_t::set_status, field_bit(field_t::status), 0 },
	{ "set_untranslated", step_kind_t::set_untranslated, 0, 0 },
	{ "type_filter", step_kind_t::type_filter, field_bit(field_t::label), 0 },
	{ "status_filter", step_kind_t::status_filter, field_bit(field_t::label), 0 },
	{ "search", step_kind_t::search, 0, search_fields },
	{ "dump", step_kind_t::dump, 0, field_bit(field_t::dump_name) },
} };

constexpr std::array<std::pair<highlight_kind_t, std::string_view>, 3> highlight_kind_names { {
	{ highlight_kind_t::hyperlink, "hyperlink" },
	{ highlight_kind_t::inflection, "inflection" },
	{ highlight_kind_t::glossary, "glossary" },
} };

constexpr std::array<std::pair<search_column_t, std::string_view>, 3> column_names { {
	{ search_column_t::key, "key" },
	{ search_column_t::original, "original" },
	{ search_column_t::translation, "translation" },
} };

const step_spec_t * find_spec(std::string_view step_text)
{
	for (const auto & step_spec : step_table)
	{
		if (step_spec.step_text == step_text)
			return &step_spec;
	}

	return nullptr;
}

const step_spec_t & spec_of(step_kind_t step_kind)
{
	for (const auto & step_spec : step_table)
	{
		if (step_spec.step_kind == step_kind)
			return step_spec;
	}

	return step_table.front();
}

std::optional<field_t> find_field(std::string_view field_text)
{
	for (const auto & [field, field_text_candidate] : field_names)
	{
		if (field_text_candidate == field_text)
			return field;
	}

	return std::nullopt;
}

std::string_view field_name(field_t field)
{
	for (const auto & [candidate, field_text] : field_names)
	{
		if (candidate == field)
			return field_text;
	}

	return {};
}

struct field_input_t
{
	field_t field;
	QJsonValue json_value;
};

std::string assign_row(step_t & target_step, const QString & row_text)
{
	const auto separator = row_text.indexOf(QLatin1Char(':'));
	if (separator <= 0 || separator + 1 == row_text.size())
		return "row needs TYPE:KEY";

	target_step.row_type = domain_types::str_to_type(row_text.left(separator).toStdString());
	if (target_step.row_type == rec_type_t::unknown)
		return "row has an unknown type " + row_text.left(separator).toStdString();

	target_step.row_key = row_text.mid(separator + 1).toStdString();
	return {};
}

std::string assign_status(step_t & target_step, const QString & status_text)
{
	target_step.status = string_to_status(status_text.toStdString());
	if (target_step.status == status_t::in_progress || target_step.status == status_t::translated)
		return {};

	return "status must be in_progress or translated";
}

std::string assign_columns(step_t & target_step, const QJsonArray & column_array)
{
	std::set<search_column_t> columns;
	for (const auto & column_value : column_array)
	{
		bool known = false;
		for (const auto & [column, column_text] : column_names)
		{
			if (column_value.isString() && column_value.toString().toStdString() == column_text)
			{
				columns.insert(column);
				known = true;
			}
		}

		if (!known)
			return "columns has an unknown name";
	}

	target_step.columns = columns;
	return {};
}

std::string assign_text_field(step_t & target_step, const field_input_t & input)
{
	const auto text_content = input.json_value.toString();
	switch (input.field)
	{
	case field_t::file_path:
		target_step.file_path = text_content.toStdString();
		return target_step.file_path.empty() ? "path is empty" : std::string {};
	case field_t::row:
		return assign_row(target_step, text_content);
	case field_t::text_value:
		target_step.text_value = text_content.toStdString();
		return {};
	case field_t::status:
		return assign_status(target_step, text_content);
	case field_t::label:
		target_step.label = text_content.toStdString();
		return target_step.label.empty() ? "label is empty" : std::string {};
	case field_t::dump_name:
		target_step.dump_name = text_content.toStdString();
		return {};
	default:
		return "internal: not a text field";
	}
}

std::string assign_field(step_t & target_step, const field_input_t & input)
{
	switch (input.field)
	{
	case field_t::case_sensitive:
		target_step.case_sensitive = input.json_value.toBool();
		return {};
	case field_t::regex:
		target_step.regex = input.json_value.toBool();
		return {};
	case field_t::all_dicts:
		target_step.all_dicts = input.json_value.toBool();
		return {};
	case field_t::columns:
		return assign_columns(target_step, input.json_value.toArray());
	default:
		return assign_text_field(target_step, input);
	}
}

bool has_expected_type(const field_input_t & input)
{
	switch (input.field)
	{
	case field_t::case_sensitive:
	case field_t::regex:
	case field_t::all_dicts:
		return input.json_value.isBool();
	case field_t::columns:
		return input.json_value.isArray();
	default:
		return input.json_value.isString();
	}
}

std::string assign_keys(step_t & target_step, const QJsonObject & step_object)
{
	const auto & step_spec = spec_of(target_step.step_kind);
	field_mask_t present = 0;
	for (auto iterator = step_object.begin(); iterator != step_object.end(); ++iterator)
	{
		if (iterator.key() == step_key)
			continue;

		const auto field = find_field(iterator.key().toStdString());
		const auto allowed_fields = step_spec.required_fields | step_spec.optional_fields;
		if (!field || (allowed_fields & field_bit(*field)) == 0)
			return "unknown field " + iterator.key().toStdString() + " for step " + std::string(step_spec.step_text);

		const field_input_t input { *field, iterator.value() };
		if (!has_expected_type(input))
			return "wrong type of field " + std::string(field_name(*field));

		if (const auto error = assign_field(target_step, input); !error.empty())
			return error;

		present |= field_bit(*field);
	}

	for (const auto & [field, field_text] : field_names)
	{
		if ((step_spec.required_fields & field_bit(field)) != 0 && (present & field_bit(field)) == 0)
			return "step " + std::string(step_spec.step_text) + " needs field " + std::string(field_text);
	}

	return {};
}

std::string parse_step(const QJsonValue & step_value, step_t & target_step)
{
	if (!step_value.isObject())
		return "a step must be an object";

	const auto step_object = step_value.toObject();
	const auto step_text = step_object.value(step_key);
	if (!step_text.isString())
		return "a step needs a step name";

	const auto * step_spec = find_spec(step_text.toString().toStdString());
	if (step_spec == nullptr)
		return "unknown step " + step_text.toString().toStdString();

	target_step.step_kind = step_spec->step_kind;
	return assign_keys(target_step, step_object);
}

} // namespace

parse_result_t parse(const std::vector<std::string> & arguments)
{
	parse_result_t result;
	options_t options;

	for (size_t index = 1; index < arguments.size(); ++index)
	{
		const auto & argument = arguments[index];
		const auto take_value = [&](std::string & target) -> bool
		{
			if (index + 1 < arguments.size() && arguments[index + 1].rfind("--", 0) != 0)
			{
				target = arguments[++index];
				return true;
			}

			result.error = argument + " needs a value";
			return false;
		};

		const bool is_dump = argument == dump_flag;
		result.requested = result.requested || is_dump;
		if (is_dump && !take_value(options.output_path))
			return result;

		if (argument == settings_flag && !take_value(options.settings_path))
			return result;

		if (argument == steps_flag && !take_value(options.steps_path))
			return result;

		const bool is_known = is_dump || argument == settings_flag || argument == steps_flag ||
		                      argument == "--console" || argument == "--debug";
		if (!is_known)
		{
			result.error = (argument.rfind("--", 0) == 0 ? "unknown option " : "unexpected argument ") + argument;
			return result;
		}
	}

	if (!result.requested)
		return result;

	if (options.steps_path.empty())
		result.error = "--dump-state needs --steps <file>";
	else
		result.options = std::move(options);

	return result;
}

steps_result_t parse_steps(const std::string & json_text)
{
	steps_result_t result;
	QJsonParseError parse_error;
	const auto document = QJsonDocument::fromJson(QByteArray::fromStdString(json_text), &parse_error);
	if (parse_error.error != QJsonParseError::NoError)
	{
		result.error = "invalid JSON: " + parse_error.errorString().toStdString();
		return result;
	}

	if (!document.isObject() || !document.object().value("steps").isArray())
	{
		result.error = "the steps file needs an object with a steps array";
		return result;
	}

	const auto step_array = document.object().value("steps").toArray();
	for (int index = 0; index < step_array.size(); ++index)
	{
		step_t parsed_step;
		if (const auto error = parse_step(step_array[index], parsed_step); !error.empty())
		{
			result.error = "step " + std::to_string(index) + ": " + error;
			result.steps.clear();
			return result;
		}

		result.steps.push_back(std::move(parsed_step));
	}

	return result;
}

std::string_view step_name(step_kind_t step_kind)
{
	return spec_of(step_kind).step_text;
}

std::string_view highlight_kind_name(highlight_kind_t highlight_kind)
{
	for (const auto & [candidate, kind_text] : highlight_kind_names)
	{
		if (candidate == highlight_kind)
			return kind_text;
	}

	return {};
}

} // namespace translator_state_dump

#include "view_tree_model.hpp"
#include "../session/merged_patch_name.hpp"
#include "../view/merged_patch_exclusion_text.hpp"
#include "editable_column_set.hpp"
#include <decoder/record_header_flags.hpp>
#include <decoder/view_tree_format.hpp>
#include <scanner/record_conflict.hpp>
#include <scanner/tree_source.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <set>
#include <theme_system.hpp>
#include <utility>
#include <QBrush>
#include <QCoreApplication>
#include <QFont>
#include <QMimeData>

Q_DECLARE_METATYPE(const field_def_t *)

view_tree_model_t::view_tree_model_t(QObject * parent)
    : QAbstractItemModel(parent)
{
	m_appearance.set_merge_exclusions(&m_exclusions);
}

void view_tree_model_t::set_merge_excludes(const std::string & serialized)
{
	m_exclusions.set_rules(merge_exclusions_t::parse(serialized));
}

void view_tree_model_t::set_conflict_display_scope(const conflict_sub_record_filter::display_scope_t & scope)
{
	if (m_conflict_scope == scope)
		return;

	m_conflict_scope = scope;
	if (!m_scan_for_header || m_record_type.empty())
		return;

	const auto * entry = m_scan_for_header->find(m_record_type, m_record_id);
	if (!entry)
		return;

	set_record(*m_scan_for_header, *entry);
}

bool view_tree_model_t::is_conflict_ignored(const std::string & sub_type) const
{
	return m_conflict_scope.ignored.contains({ m_record_type, sub_type });
}

bool view_tree_model_t::is_row_omitted(const std::string & sub_type) const
{
	return m_conflict_scope.omitted_rows.contains({ m_record_type, sub_type });
}

void view_tree_model_t::mark_deleted_recursive(view_node_t & node)
{
	node.is_deleted = true;
	for (auto & child : node.children)
		mark_deleted_recursive(child);
}

void view_tree_model_t::set_record(plugin_scan_t & scan, const conflict_entry_t & entry)
{
	beginResetModel();

	m_scan_for_header = &scan;
	m_appearance.set_scan(&scan);
	m_rows.clear();
	m_synthetic_fields.clear();
	m_column_names.clear();
	m_plugin_conflict_this.clear();
	m_record_type = entry.rec_type;
	m_record_id = entry.record_id;
	m_column_plugin_indices.clear();
	m_filter_dirty = true;
	m_has_active_column = false;
	m_active_col_index = -1;

	const int active_idx = scan.active_plugin_index();
	const bool active_is_merged_patch = active_idx >= 0 && scan.plugin_filename(active_idx) == merged_patch::filename;
	m_record_locks =
	    active_is_merged_patch && m_merge_locks != nullptr
	        ? m_merge_locks->locks_for(entry.rec_type, entry.record_id)
	        : std::vector<merge_lock_t> {};

	size_t col_count = setup_columns(scan, entry);
	m_record_versions = entry.versions;
	if (col_count == 0)
	{
		endResetModel();
		return;
	}

	build_header_row(scan, entry);

	std::vector<std::vector<sub_record_view_t>> all_sub_records;
	std::vector<std::string> content_storage;
	record_context_t context { all_sub_records, content_storage, col_count };

	load_sub_records(scan, entry, context);

	const auto slot_result = scan.build_slot_result_for(entry);
	context.slot_result = slot_result.get();

	const auto * behavior = find_record_behavior(m_record_type);

	switch (behavior->decode_mode)
	{
	case decode_mode_t::cell:
		set_record_cell(context);
		break;
	case decode_mode_t::leveled:
		set_record_leveled(context, entry);
		break;
	case decode_mode_t::faction:
		set_record_faction(context, entry);
		break;
	case decode_mode_t::container:
		set_record_container(context, entry);
		break;
	case decode_mode_t::armor:
		set_record_armor(context, entry);
		break;
	case decode_mode_t::dial:
		set_record_dial(scan, context, entry);
		break;
	case decode_mode_t::info:
		set_record_info(context, entry);
		break;
	case decode_mode_t::generic:
		set_record_generic(context, entry);
		break;
	}

	finalize_header_conflict();

	if (m_col_type_indices.empty())
	{
		m_col_type_indices.resize(col_count);
		for (size_t col = 0; col < col_count; ++col)
		{
			if (col >= all_sub_records.size())
				continue;

			for (size_t i = 0; i < all_sub_records[col].size(); ++i)
				m_col_type_indices[col][all_sub_records[col][i].type].push_back(i);
		}
	}

	sort_rows_by_canonical_order();

	if (m_show_optional_placeholders)
		append_optional_placeholders(col_count);

	endResetModel();
}

void view_tree_model_t::sort_rows_by_canonical_order()
{
	if (m_record_type == "CELL")
		return;

	const auto & composition = record_composition(m_record_type);

	auto rank_of = [this, &composition](const view_node_t & row) -> int
	{
		if (row.type == "Record Header")
			return -1;

		for (size_t position = 0; position < composition.size(); ++position)
		{
			if (row.type == composition[position].sub_type)
				return static_cast<int>(position);
		}

		return static_cast<int>(composition.size());
	};

	std::stable_sort(m_rows.begin(), m_rows.end(), [&rank_of](const view_node_t & lhs, const view_node_t & rhs) {
		return rank_of(lhs) < rank_of(rhs);
	});
}

size_t view_tree_model_t::setup_columns(plugin_scan_t & scan, const conflict_entry_t & entry)
{
	for (size_t i = 0; i < entry.versions.size(); ++i)
	{
		const auto & ver = entry.versions[i];
		m_column_names.push_back(scan.plugin_filename(ver.plugin_idx));
		m_plugin_conflict_this.push_back(ver.status);
		m_column_plugin_indices.push_back(ver.plugin_idx);

		if (scan.is_active_plugin(ver.plugin_idx))
		{
			m_has_active_column = true;
			m_active_col_index = static_cast<int>(i);
		}
	}

	return entry.versions.size();
}

static std::string read_record_flag_bit(plugin_scan_t & scan, const record_version_t & ver, uint32_t mask)
{
	static constexpr size_t record_header_size = 16;

	std::string content;
	if (scan.is_active_plugin(ver.plugin_idx))
	{
		if (ver.record_index < scan.active_record_count())
			content = scan.active_record_content(ver.record_index);
	}
	else
	{
		const auto & records = scan.plugin(ver.plugin_idx).get_records();
		if (ver.record_index < records.size())
			content = records[ver.record_index].content;
	}

	if (content.size() < record_header_size)
		return non_existent_value;

	return (record_header_flags::read_flags(content) & mask) ? "Yes" : "No";
}

static bool check_all_identical(const std::vector<std::string> & values)
{
	for (size_t col = 1; col < values.size(); ++col)
	{
		if (values[col] != values[0])
			return false;
	}
	return true;
}

void view_tree_model_t::build_header_row(plugin_scan_t & scan, const conflict_entry_t & entry)
{
	const auto col_count = m_column_names.size();

	view_node_t header_row;
	header_row.type = "Record Header";
	header_row.label = "Record Header";
	header_row.size = 16;
	header_row.values.resize(col_count);
	header_row.row_conflict_all = conflict_all_t::only_one;
	header_row.all_identical = true;
	header_row.cell_conflict_this.resize(col_count, conflict_this_t::master);

	view_node_t sig_row;
	sig_row.label = "Signature";
	sig_row.values.resize(col_count, entry.rec_type);
	sig_row.row_conflict_all = record_conflict::compute_conflict_all(sig_row.values);
	sig_row.all_identical = true;
	sig_row.cell_conflict_this = record_conflict::compute_conflict_this(sig_row.values);
	header_row.children.push_back(std::move(sig_row));

	view_node_t flags_group;
	flags_group.label = "Record Flags";
	flags_group.values.resize(col_count);
	flags_group.cell_conflict_this.resize(col_count, conflict_this_t::unknown);
	flags_group.row_conflict_all = conflict_all_t::only_one;

	static const std::array<std::pair<const char *, uint32_t>, 2> record_flag_bits = {
		{ { "Persistent", record_header_flags::persistent }, { "Blocked", record_header_flags::blocked } }
	};

	for (const auto & flag_bit : record_flag_bits)
	{
		view_node_t bit_row;
		bit_row.label = flag_bit.first;
		bit_row.values.resize(col_count);

		for (size_t col = 0; col < entry.versions.size(); ++col)
			bit_row.values[col] = read_record_flag_bit(scan, entry.versions[col], flag_bit.second);

		bit_row.all_identical = check_all_identical(bit_row.values);
		bit_row.row_conflict_all = record_conflict::compute_conflict_all(bit_row.values);
		bit_row.cell_conflict_this = record_conflict::compute_conflict_this(bit_row.values);

		if (bit_row.row_conflict_all > flags_group.row_conflict_all)
			flags_group.row_conflict_all = bit_row.row_conflict_all;

		for (size_t col = 0; col < col_count && col < bit_row.cell_conflict_this.size(); ++col)
		{
			if (bit_row.cell_conflict_this[col] > flags_group.cell_conflict_this[col])
				flags_group.cell_conflict_this[col] = bit_row.cell_conflict_this[col];
		}

		flags_group.children.push_back(std::move(bit_row));
	}

	flags_group.all_identical = (flags_group.row_conflict_all <= conflict_all_t::no_conflict);
	header_row.children.push_back(std::move(flags_group));

	m_rows.push_back(std::move(header_row));
}

void view_tree_model_t::load_sub_records(
    plugin_scan_t & scan,
    const conflict_entry_t & entry,
    record_context_t & context)
{
	for (const auto & ver : entry.versions)
	{
		std::string content;

		if (scan.is_active_plugin(ver.plugin_idx))
		{
			if (ver.record_index < scan.active_record_count())
				content = scan.active_record_content(ver.record_index);
		}
		else
		{
			const auto & records = scan.plugin(ver.plugin_idx).get_records();
			if (ver.record_index < records.size())
				content = records[ver.record_index].content;
		}

		if (content.size() < 16)
		{
			context.all_sub_records.push_back({});
			context.content_storage.push_back({});
			continue;
		}

		context.content_storage.push_back(std::move(content));
		const auto & stored = context.content_storage.back();

		std::vector<sub_record_view_t> subs;
		sub_record_iter_t iter(stored);
		sub_record_view_t sv;
		while (iter.next(sv))
			subs.push_back(sv);

		context.all_sub_records.push_back(std::move(subs));
	}
}

void view_tree_model_t::finalize_header_conflict()
{
	if (m_rows.empty())
		return;

	auto & header = m_rows[0];
	header.row_conflict_all = conflict_all_t::only_one;
	for (const auto & child : header.children)
	{
		if (child.row_conflict_all > header.row_conflict_all)
			header.row_conflict_all = child.row_conflict_all;
	}
	header.all_identical = (header.row_conflict_all <= conflict_all_t::no_conflict);
}

void view_tree_model_t::compute_group_ranges(view_node_t & group_node, size_t col_count)
{
	group_node.binary_ranges.resize(col_count);
	for (const auto & child : group_node.children)
	{
		for (size_t col = 0; col < col_count && col < child.binary_ranges.size(); ++col)
		{
			const auto & child_range = child.binary_ranges[col];
			if (child_range.start < 0)
				continue;

			auto & group_range = group_node.binary_ranges[col];
			if (group_range.start < 0)
			{
				group_range = child_range;
				continue;
			}

			if (child_range.start < group_range.start)
				group_range.start = child_range.start;

			if (child_range.end_pos > group_range.end_pos)
				group_range.end_pos = child_range.end_pos;
		}
	}
}

const std::vector<view_tree_model_t::view_node_t> & view_tree_model_t::rows() const
{
	return visible_rows();
}

void view_tree_model_t::set_merge_locks(const merge_lock_set_t * locks)
{
	m_merge_locks = locks;
}
void view_tree_model_t::set_patch_plugins(const std::set<std::string> * patch)
{
	m_patch_plugins = patch;
	m_appearance.set_patch_plugins(patch);
}

void view_tree_model_t::set_editable_columns(const editable_column_set_t * editable)
{
	m_editable_columns = editable;
}

void view_tree_model_t::clear()
{
	beginResetModel();
	m_scan_for_header = nullptr;
	m_appearance.set_scan(nullptr);
	m_rows.clear();
	m_synthetic_fields.clear();
	m_column_names.clear();
	m_plugin_conflict_this.clear();
	m_column_plugin_indices.clear();
	m_record_versions.clear();
	m_record_locks.clear();
	m_col_type_indices.clear();
	m_record_type.clear();
	m_record_id.clear();
	m_has_active_column = false;
	m_active_col_index = -1;
	m_filter_dirty = true;
	endResetModel();
}

static QString lua_classification_text(handler_class_t classification)
{
	switch (classification)
	{
	case handler_class_t::blocking:
		return QCoreApplication::translate("yEditor", "Blocking");

	case handler_class_t::mutating:
		return QCoreApplication::translate("yEditor", "Mutating");

	case handler_class_t::passive:
		return QCoreApplication::translate("yEditor", "Passive");
	}

	return {};
}

void view_tree_model_t::reset_lua_state()
{
	m_scan_for_header = nullptr;
	m_appearance.set_scan(nullptr);
	m_rows.clear();
	m_synthetic_fields.clear();
	m_column_names.clear();
	m_plugin_conflict_this.clear();
	m_column_plugin_indices.clear();
	m_record_versions.clear();
	m_record_type.clear();
	m_record_id.clear();
	m_col_type_indices.clear();
	m_has_active_column = false;
	m_active_col_index = -1;
	m_filter_dirty = true;
}

void view_tree_model_t::set_lua_conflict(const handler_conflict_t & conflict)
{
	beginResetModel();
	reset_lua_state();

	if (conflict.registrations.empty())
	{
		endResetModel();
		return;
	}

	const auto severity_foreground = severity_to_conflict_this(conflict.severity);
	const auto severity_background = severity_to_conflict_all(conflict.severity);

	for (const auto & reg : conflict.registrations)
	{
		m_column_names.push_back(reg.mod_name);
		m_plugin_conflict_this.push_back(severity_foreground);
	}

	const auto col_count = conflict.registrations.size();

	auto build_values = [&](auto field_getter) -> std::vector<std::string>
	{
		std::vector<std::string> values(col_count);
		for (size_t col = 0; col < col_count; ++col)
			values[col] = field_getter(conflict.registrations[col]);

		return values;
	};

	view_node_t classification_row;
	classification_row.label = "Classification";
	classification_row.values = build_values([](const handler_registration_t & r)
	{ return lua_classification_text(r.classification).toStdString(); });
	classification_row.all_identical = check_all_identical(classification_row.values);
	classification_row.row_conflict_all = severity_background;
	classification_row.cell_conflict_this.assign(col_count, severity_foreground);
	m_rows.push_back(std::move(classification_row));

	view_node_t body_row;
	body_row.label = "Handler Body";
	body_row.values = build_values([](const handler_registration_t & r) { return r.handler_body; });
	body_row.all_identical = true;
	body_row.row_conflict_all = conflict_all_t::only_one;
	m_rows.push_back(std::move(body_row));

	endResetModel();
}

void view_tree_model_t::set_lua_registration(const handler_registration_t & registration)
{
	beginResetModel();
	reset_lua_state();

	m_column_names.push_back(registration.mod_name);

	auto make_row = [](const std::string & label, const std::string & value) -> view_node_t
	{
		view_node_t row;
		row.label = label;
		row.values = { value };
		row.row_conflict_all = conflict_all_t::only_one;
		row.all_identical = false;
		return row;
	};

	m_rows.push_back(make_row("Interface", registration.interface_name));
	m_rows.push_back(make_row("Method", registration.method_name));
	m_rows.push_back(make_row("Type Argument", registration.type_argument));
	m_rows.push_back(make_row("Script Path", registration.script_path));
	m_rows.push_back(make_row("Line", std::to_string(registration.line_number)));

	const auto class_text = lua_classification_text(registration.classification);
	m_rows.push_back(make_row("Classification", class_text.toStdString()));

	m_rows.push_back(make_row("Callback", registration.callback_expression));
	m_rows.push_back(make_row("Handler Body", registration.handler_body));

	endResetModel();
}

size_t view_tree_model_t::record_index_for_column(int visual_column) const
{
	const int col = visual_column - 1;
	if (col < 0 || col >= static_cast<int>(m_record_versions.size()))
		return 0;

	return m_record_versions[col].record_index;
}

bool view_tree_model_t::is_active_column(int section) const
{
	if (!m_has_active_column)
		return false;

	return (section - 1) == m_active_col_index;
}

int view_tree_model_t::active_column() const
{
	if (!m_has_active_column)
		return -1;

	return m_active_col_index + 1;
}

void view_tree_model_t::set_hide_no_conflict(bool hide)
{
	beginResetModel();
	m_hide_no_conflict = hide;
	m_filter_dirty = true;
	endResetModel();
}

void view_tree_model_t::set_show_deleted_strikeout(bool value)
{
	m_show_deleted_strikeout = value;
	emit dataChanged(QModelIndex(), QModelIndex(), { Qt::FontRole });
}

void view_tree_model_t::set_show_optional_placeholders(bool value)
{
	if (m_show_optional_placeholders == value)
		return;

	m_show_optional_placeholders = value;

	if (!m_scan_for_header || m_record_type.empty())
		return;

	const auto * entry = m_scan_for_header->find(m_record_type, m_record_id);
	if (!entry)
		return;

	set_record(*m_scan_for_header, *entry);
}

void view_tree_model_t::append_optional_placeholders(size_t col_count)
{
	if (m_record_type == "CELL")
		return;

	const auto & composition = record_composition(m_record_type);
	if (composition.empty())
		return;

	std::set<std::string> present_types;
	for (const auto & row : m_rows)
	{
		if (!row.type.empty())
			present_types.insert(row.type);
	}

	bool added_any = false;
	for (const auto & entry : composition)
	{
		if (entry.kind == sub_record_kind_t::repeatable)
			continue;

		if (present_types.count(entry.sub_type) > 0)
			continue;

		view_node_t row;
		row.type = entry.sub_type;
		row.label = make_sub_label(entry.sub_type, m_record_type, 0);
		row.is_optional_placeholder = true;
		row.row_conflict_all = conflict_all_t::only_one;
		row.values.assign(col_count, non_existent_value);
		row.cell_conflict_this.assign(col_count, conflict_this_t::unknown);
		m_rows.push_back(std::move(row));
		added_any = true;
	}

	if (added_any)
		sort_rows_by_canonical_order();
}

const std::vector<view_tree_model_t::view_node_t> & view_tree_model_t::visible_rows() const
{
	if (!m_hide_no_conflict)
		return m_rows;

	if (!m_filter_dirty)
		return m_filtered_rows;

	m_filtered_rows.clear();
	for (const auto & row : m_rows)
	{
		if (!row.all_identical)
			m_filtered_rows.push_back(row);
	}

	m_filter_dirty = false;
	return m_filtered_rows;
}

const view_tree_model_t::view_node_t * view_tree_model_t::node_from_index(const QModelIndex & index) const
{
	if (!index.isValid())
		return nullptr;

	auto * parent_ptr = static_cast<view_node_t *>(index.internalPointer());
	if (!parent_ptr)
	{
		const auto & vrows = visible_rows();
		if (index.row() < 0 || index.row() >= static_cast<int>(vrows.size()))
			return nullptr;

		return &vrows[index.row()];
	}

	if (index.row() < 0 || index.row() >= static_cast<int>(parent_ptr->children.size()))
		return nullptr;

	return &parent_ptr->children[index.row()];
}

static bool is_data_sub_record(const view_tree_model_t::view_node_t & node)
{
	static const std::string data_suffix = " - Data";
	return node.label.size() >= data_suffix.size() &&
	       node.label.compare(node.label.size() - data_suffix.size(), data_suffix.size(), data_suffix) == 0;
}

static bool hoists_single_leaf_child(const view_tree_model_t::view_node_t & node)
{
	const bool is_group = !node.type.empty() && node.size == 0 && !node.children.empty();
	const bool single_leaf_child = node.children.size() == 1 && node.children[0].children.empty();
	const bool child_is_flag_bit = single_leaf_child && node.children[0].bit_index >= 0;
	return single_leaf_child && !is_group && !is_data_sub_record(node) && !child_is_flag_bit && !node.is_info_chain;
}

std::string view_tree_model_t::full_value_at(const QModelIndex & index) const
{
	const auto * node = node_from_index(index);
	if (!node)
		return {};

	const int column = index.column();
	if (column < 1)
		return {};

	if (hoists_single_leaf_child(*node))
	{
		const int col = column - 1;
		if (col < 0 || col >= static_cast<int>(node->children[0].values.size()))
			return {};

		return node->children[0].values[col];
	}

	if (!node->children.empty())
		return {};

	const int col = column - 1;
	if (col < 0 || col >= static_cast<int>(node->values.size()))
		return {};

	return node->values[col];
}

QModelIndex view_tree_model_t::index(int row, int column, const QModelIndex & parent) const
{
	if (!hasIndex(row, column, parent))
		return {};

	if (!parent.isValid())
		return createIndex(row, column, nullptr);

	const auto * parent_node = node_from_index(parent);
	if (!parent_node)
		return {};

	if (row < 0 || row >= static_cast<int>(parent_node->children.size()))
		return {};

	return createIndex(row, column, const_cast<view_node_t *>(parent_node));
}

QModelIndex view_tree_model_t::parent(const QModelIndex & child) const
{
	if (!child.isValid())
		return {};

	auto * parent_ptr = static_cast<view_node_t *>(child.internalPointer());
	if (!parent_ptr)
		return {};

	const auto & vrows = visible_rows();
	for (int i = 0; i < static_cast<int>(vrows.size()); ++i)
	{
		if (&vrows[i] == parent_ptr)
			return createIndex(i, 0, nullptr);
	}

	for (int i = 0; i < static_cast<int>(vrows.size()); ++i)
	{
		const auto & top = vrows[i];
		for (int j = 0; j < static_cast<int>(top.children.size()); ++j)
		{
			if (&top.children[j] == parent_ptr)
				return createIndex(j, 0, const_cast<view_node_t *>(&top));
		}

		for (int j = 0; j < static_cast<int>(top.children.size()); ++j)
		{
			const auto & mid = top.children[j];
			for (int k = 0; k < static_cast<int>(mid.children.size()); ++k)
			{
				if (&mid.children[k] == parent_ptr)
					return createIndex(k, 0, const_cast<view_node_t *>(&mid));
			}
		}
	}

	return {};
}

int view_tree_model_t::rowCount(const QModelIndex & parent) const
{
	if (parent.column() > 0)
		return 0;

	if (!parent.isValid())
		return static_cast<int>(visible_rows().size());

	const auto * node = node_from_index(parent);
	if (!node)
		return 0;

	if (hoists_single_leaf_child(*node))
		return 0;

	return static_cast<int>(node->children.size());
}

int view_tree_model_t::columnCount(const QModelIndex &) const
{
	return static_cast<int>(m_column_names.size()) + 1;
}

static bool is_cell_not_present(const std::string & value)
{
	return value == non_existent_value;
}

static QString truncate_for_display(const std::string & value)
{
	if (value == non_existent_value)
		return {};

	auto text = QString::fromStdString(value);
	const int newline_pos = text.indexOf('\n');
	if (newline_pos >= 0)
		text = text.left(newline_pos);

	static constexpr int max_display_length = 120;
	if (text.size() > max_display_length)
		text = text.left(max_display_length) + QChar(0x2026);

	return text;
}

static QVariant sub_record_display(const view_tree_model_t::view_node_t & row, int column)
{
	if (column == 0)
		return QString::fromStdString(row.label);

	if (hoists_single_leaf_child(row))
	{
		const int col = column - 1;
		if (col < 0 || col >= static_cast<int>(row.children[0].values.size()))
			return {};

		return truncate_for_display(row.children[0].values[col]);
	}

	if (!row.children.empty() && !row.show_group_value)
		return {};

	const int col = column - 1;
	if (col < 0 || col >= static_cast<int>(row.values.size()))
		return {};

	return truncate_for_display(row.values[col]);
}

static QString sub_record_tooltip(const view_tree_model_t::view_node_t & row, int column)
{
	const auto & source = hoists_single_leaf_child(row) ? row.children[0] : row;
	const int col = column - 1;
	if (col < 0 || col >= static_cast<int>(source.tooltips.size()))
		return {};

	return QString::fromStdString(source.tooltips[col]);
}
static QVariant sub_record_background(const view_tree_model_t::view_node_t & row, int column)
{
	if (row.row_conflict_all < conflict_all_t::no_conflict)
		return {};

	const auto & theme = theme_system_t::instance();

	if (column > 0)
	{
		const int col = column - 1;
		if (col >= 0 && col < static_cast<int>(row.values.size()) && is_cell_not_present(row.values[col]))
		{
			const auto active = theme.active_theme();
			const auto raw = conflict_all_color_raw(row.row_conflict_all, active);
			if (active == theme_t::dark)
				return QBrush(darker_hsl(raw, 0.78));

			return QBrush(lighter_hsl(raw, 0.93));
		}
	}

	return QBrush(theme.conflict_all_background(row.row_conflict_all));
}

static QVariant sub_record_foreground(const view_tree_model_t::view_node_t & row, int column)
{
	const auto & cell_conflicts = row.cell_conflict_this;
	const auto & theme = theme_system_t::instance();

	if (column == 0)
	{
		conflict_this_t worst = conflict_this_t::unknown;
		for (const auto & status : cell_conflicts)
			worst = tree_source_t::accumulate_worst_this(worst, status);

		return QBrush(theme.conflict_this_foreground(tree_source_t::resolve_foreground_class(worst)));
	}

	const int col = column - 1;
	if (col < 0 || col >= static_cast<int>(cell_conflicts.size()))
		return {};

	return QBrush(theme.conflict_this_foreground(cell_conflicts[col]));
}

namespace {

struct row_lock_context_t
{
	bool is_field_row = false;
	std::string sub_type;
	int occurrence = 0;
	int active_col_index = -1;
};

bool group_lock_matches(const merge_lock_t & lock, const view_tree_model_t::view_node_t & row, int active_col_index)
{
	if (active_col_index < 0 || active_col_index >= static_cast<int>(row.binary_ranges.size()))
		return false;

	const auto & range = row.binary_ranges[active_col_index];
	return range.start >= 0 && lock.group_start >= 0 && range.start >= lock.group_start &&
	       range.end_pos <= lock.group_end;
}

bool lock_matches_row(
    const merge_lock_t & lock,
    const view_tree_model_t::view_node_t & row,
    const row_lock_context_t & context)
{
	switch (lock.scope)
	{
	case lock_scope_t::whole_record:
		return false;

	case lock_scope_t::sub_record:
		return !context.is_field_row && lock.sub_type == row.type && lock.occurrence == row.occurrence;

	case lock_scope_t::field:
		return context.is_field_row && row.bit_index < 0 && lock.sub_type == context.sub_type &&
		       lock.occurrence == context.occurrence && lock.field_index == row.schema_field_index;

	case lock_scope_t::bit:
		return context.is_field_row && row.bit_index >= 0 && lock.sub_type == context.sub_type &&
		       lock.occurrence == context.occurrence && lock.field_index == row.schema_field_index &&
		       lock.bit_index == row.bit_index;

	case lock_scope_t::group:
		return group_lock_matches(lock, row, context.active_col_index);
	}

	return false;
}

} // namespace

bool view_tree_model_t::row_is_locked(const view_node_t & row, const QModelIndex & index) const
{
	if (m_record_locks.empty())
		return false;

	row_lock_context_t context;
	context.is_field_row = index.parent().isValid();
	context.sub_type = row.type;
	context.occurrence = row.occurrence;
	context.active_col_index = m_active_col_index;

	if (context.is_field_row)
	{
		const auto * parent = node_from_index(index.parent());
		if (parent != nullptr)
		{
			context.sub_type = parent->type;
			context.occurrence = parent->occurrence;
		}
	}

	for (const auto & lock : m_record_locks)
	{
		if (lock_matches_row(lock, row, context))
			return true;
	}

	return false;
}

exclusion_mark_t view_tree_model_t::sub_record_mark_for(const QModelIndex & index, const view_node_t & node) const
{
	if (index.internalPointer() != nullptr || node.type.empty())
		return {};

	return merged_patch_exclusion::sub_record_mark(m_exclusions, m_record_type, node.type);
}

QVariant view_tree_model_t::data(const QModelIndex & index, int role) const
{
	if (!index.isValid())
		return {};

	const auto * node = node_from_index(index);
	if (!node)
		return {};

	switch (role)
	{
	case Qt::DisplayRole:
	{
		const auto text = sub_record_display(*node, index.column());
		if (index.column() != 0)
			return text;

		const auto prefix = merged_patch_exclusion_text::excluded_prefix(sub_record_mark_for(index, *node));
		if (prefix.isEmpty())
			return text;

		return prefix + text.toString();
	}

	case Qt::ToolTipRole:
		if (index.column() != 0)
			return sub_record_tooltip(*node, index.column());

		return merged_patch_exclusion_text::reasons(sub_record_mark_for(index, *node));

	case Qt::BackgroundRole:
	{
		if (is_active_column(index.column()) && row_is_locked(*node, index))
			return m_appearance.locked_background();

		if (node->is_optional_placeholder)
			return QBrush(theme_system_t::instance().get_color(color_name_t::optional_placeholder_background));

		return sub_record_background(*node, index.column());
	}

	case Qt::ForegroundRole:
	{
		if (is_active_column(index.column()) && row_is_locked(*node, index))
			return m_appearance.locked_text();

		if (node->is_optional_placeholder)
			return QBrush(theme_system_t::instance().get_color(color_name_t::optional_placeholder_text));

		return sub_record_foreground(*node, index.column());
	}

	case Qt::FontRole:
	{
		if (m_show_deleted_strikeout && node->is_deleted)
		{
			QFont font;
			font.setStrikeOut(true);
			return font;
		}

		return {};
	}

	case field_def_role:
	{
		const view_node_t * target = node;
		std::string lookup_type = node->type;
		size_t lookup_size = node->size;

		if (hoists_single_leaf_child(*node))
			target = &node->children[0];

		if (target->schema_field_index >= 0 && !target->type.empty())
		{
			lookup_type = target->type;
			lookup_size = target->size;
		}
		else if (lookup_type.empty())
		{
			auto * parent_ptr = static_cast<view_node_t *>(index.internalPointer());
			if (!parent_ptr)
				return {};

			lookup_type = parent_ptr->type;
			lookup_size = parent_ptr->size;
		}

		if (lookup_type.empty() || lookup_size == 0)
		{
			if (lookup_type.empty())
				return {};

			if (target->schema_field_index < 0)
				return {};

			const auto & schemas = all_schemas();
			for (const auto & s : schemas)
			{
				if (s.sub_type != lookup_type)
					continue;

				if (std::strcmp(s.parent_type, "*") != 0 && s.parent_type != m_record_type)
					continue;

				if (target->schema_field_index >= static_cast<int>(s.field_count))
					continue;

				const auto & candidate = s.fields[target->schema_field_index];
				if (target->label != candidate.name)
					continue;

				if (target->bit_index >= 0)
				{
					auto & bit_field = m_bool_bit_field;
					bit_field.name = candidate.name;
					bit_field.type = field_type_t::bool_bit;
					bit_field.offset = candidate.offset;
					bit_field.size = target->bit_index;
					bit_field.enum_names = nullptr;
					bit_field.flag_names = nullptr;
					bit_field.flag_count = 0;
					bit_field.group = nullptr;
					return QVariant::fromValue(static_cast<const field_def_t *>(&bit_field));
				}

				return QVariant::fromValue(&s.fields[target->schema_field_index]);
			}

			return {};
		}

		if (target->schema_field_index >= 0)
		{
			const auto * schema = find_schema(m_record_type, lookup_type, lookup_size);
			if (schema && target->schema_field_index < static_cast<int>(schema->field_count))
			{
				if (target->bit_index >= 0)
				{
					auto & bit_field = m_bool_bit_field;
					const auto & parent_field = schema->fields[target->schema_field_index];
					bit_field.name = parent_field.name;
					bit_field.type = field_type_t::bool_bit;
					bit_field.offset = parent_field.offset;
					bit_field.size = target->bit_index;
					bit_field.enum_names = nullptr;
					bit_field.flag_names = nullptr;
					bit_field.flag_count = 0;
					bit_field.group = nullptr;
					return QVariant::fromValue(static_cast<const field_def_t *>(&bit_field));
				}

				return QVariant::fromValue(&schema->fields[target->schema_field_index]);
			}
		}

		auto & synthetic = m_synthetic_fields[lookup_type];
		synthetic.name = m_synthetic_fields.find(lookup_type)->first.c_str();
		synthetic.type = field_type_t::raw;
		synthetic.offset = 0;
		synthetic.size = lookup_size;
		synthetic.enum_names = nullptr;
		synthetic.flag_names = nullptr;
		synthetic.flag_count = 0;
		synthetic.group = nullptr;
		return QVariant::fromValue(static_cast<const field_def_t *>(&synthetic));
	}

	case sub_record_occurrence_role:
	{
		auto * parent_ptr = static_cast<view_node_t *>(index.internalPointer());

		const view_node_t * sub_record_node = node;
		if (node->schema_field_index >= 0 && parent_ptr)
			sub_record_node = parent_ptr;

		if (sub_record_node->type.empty())
			return {};

		int ref_index = -1;
		auto parent_idx = parent(index);

		while (parent_idx.isValid())
		{
			const auto * ancestor = node_from_index(parent_idx);
			if (!ancestor)
				break;

			if (ancestor->type == "FRMR" && !ancestor->label.empty() && ancestor->label[0] == '#')
			{
				ref_index = std::stoi(ancestor->label.substr(1));
				break;
			}

			parent_idx = parent(parent_idx);
		}

		sub_record_occurrence_t result;
		result.sub_type = sub_record_node->type;
		result.occurrence = sub_record_node->occurrence;
		result.object_ref_index = ref_index;
		return QVariant::fromValue(result);
	}

	default:
		return {};
	}
}

QVariant view_tree_model_t::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (orientation != Qt::Horizontal)
		return {};

	if (role == Qt::DisplayRole)
	{
		if (section == 0)
			return {};

		const int col = section - 1;
		if (col < 0 || col >= static_cast<int>(m_column_names.size()))
			return {};

		const auto & name = m_column_names[col];
		QString prefix;

		if (col < static_cast<int>(m_column_plugin_indices.size()))
			prefix = m_appearance.plugin_prefix(m_column_plugin_indices[col]);

		return prefix + QString::fromStdString(name);
	}

	if (role == Qt::ToolTipRole)
	{
		const int col = section - 1;
		if (col < 0 || col >= static_cast<int>(m_column_plugin_indices.size()))
			return {};

		return m_appearance.plugin_exclusion_tooltip(m_column_plugin_indices[col]);
	}

	if (role == Qt::ForegroundRole)
	{
		if (section == 0)
			return {};

		const int col = section - 1;
		if (col < 0 || col >= static_cast<int>(m_plugin_conflict_this.size()))
			return {};

		if (m_column_names.size() <= 1)
			return {};

		return m_appearance.foreground_brush(m_plugin_conflict_this[col]);
	}

	return {};
}

Qt::ItemFlags view_tree_model_t::flags(const QModelIndex & index) const
{
	if (!index.isValid())
		return Qt::NoItemFlags;

	Qt::ItemFlags result = Qt::ItemIsEnabled | Qt::ItemIsSelectable;

	if (index.column() > 0 && index.column() <= static_cast<int>(m_column_plugin_indices.size()))
	{
		if (!is_active_column(index.column()))
			result |= Qt::ItemIsDragEnabled;

		if (is_active_column(index.column()))
			result |= Qt::ItemIsDropEnabled;
	}

	return result;
}

Qt::DropActions view_tree_model_t::supportedDragActions() const
{
	return Qt::CopyAction;
}

QMimeData * view_tree_model_t::mimeData(const QModelIndexList & indexes) const
{
	Q_UNUSED(indexes);
	return nullptr;
}

Qt::DropActions view_tree_model_t::supportedDropActions() const
{
	return Qt::CopyAction;
}

bool view_tree_model_t::canDropMimeData(const QMimeData * data, Qt::DropAction, int, int, const QModelIndex &) const
{
	if (!data)
		return false;

	if (data->hasFormat("application/x-yampt-record"))
		return true;

	if (data->hasFormat("application/x-yampt-subrecord"))
		return true;

	return false;
}

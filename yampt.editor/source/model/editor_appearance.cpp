#include "editor_appearance.hpp"
#include "../view/merged_patch_exclusion_text.hpp"
#include "../view/plugin_icon.hpp"
#include <theme_system.hpp>
#include <QCoreApplication>
#include <QStringList>

void editor_appearance_t::set_scan(plugin_scan_t * scan)
{
	m_scan = scan;
}

void editor_appearance_t::set_patch_plugins(const std::set<std::string> * patch)
{
	m_patch_plugins = patch;
}

void editor_appearance_t::set_merge_exclusions(const merge_exclusions_t * exclusions)
{
	m_exclusions = exclusions;
}

QString editor_appearance_t::plugin_tooltip(int plugin_idx) const
{
	if (m_scan == nullptr)
		return {};

	QStringList lines;
	const auto & path = m_scan->plugin_path(plugin_idx);
	if (plugin_icon::path_is_overwrite(path))
		lines << QCoreApplication::translate("yEditor", "Loaded from the MO2 overwrite folder: %1")
		             .arg(QString::fromStdString(path));

	const auto & skipped = m_scan->shadowed_copies(m_scan->plugin_filename(plugin_idx));
	if (!skipped.empty())
	{
		if (lines.isEmpty())
			lines << QCoreApplication::translate("yEditor", "Loaded from: %1").arg(QString::fromStdString(path));
		lines << QCoreApplication::translate("yEditor", "Not used, overridden by the copy above:");
		for (const auto & copy : skipped)
			lines << QString::fromStdString(copy);
	}

	if (m_exclusions != nullptr)
	{
		const auto reasons = merged_patch_exclusion_text::reasons(
		    merged_patch_exclusion::plugin_mark(*m_exclusions, m_scan->plugin_filename(plugin_idx)));
		if (!reasons.isEmpty())
			lines << reasons;
	}

	return lines.join('\n');
}

QString editor_appearance_t::plugin_prefix(int plugin_idx) const
{
	if (m_scan == nullptr)
		return {};

	plugin_meta_t meta;
	meta.filename = m_scan->plugin_filename(plugin_idx);
	meta.path = m_scan->plugin_path(plugin_idx);
	meta.is_guard = m_patch_plugins != nullptr && m_patch_plugins->count(meta.filename) != 0;
	meta.is_active = m_scan->is_active_plugin(plugin_idx);

	auto flags = tree_source_t::icon_flags(meta);
	if (m_exclusions != nullptr)
		flags.is_excluded = merged_patch_exclusion::plugin_mark(*m_exclusions, meta.filename).is_marked();
	return plugin_icon::prefix(flags);
}

QBrush editor_appearance_t::foreground_brush(conflict_this_t cls) const
{
	return QBrush(theme_system_t::instance().conflict_this_foreground(cls));
}

QBrush editor_appearance_t::background_brush(conflict_all_t cls) const
{
	return QBrush(theme_system_t::instance().conflict_all_background(cls));
}

QBrush editor_appearance_t::locked_background() const
{
	return QBrush(theme_system_t::instance().get_color(color_name_t::locked_background));
}

QBrush editor_appearance_t::locked_text() const
{
	return QBrush(theme_system_t::instance().get_color(color_name_t::locked_text));
}

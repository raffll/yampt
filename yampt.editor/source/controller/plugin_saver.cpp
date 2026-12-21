#include "plugin_saver.hpp"
#include "../session/merged_patch_name.hpp"
#include "../session/plugin_session.hpp"
#include "editor_settings.hpp"
#include "save_routing.hpp"
#include "save_target.hpp"
#include <scanner/merge_exclusions.hpp>
#include <filesystem>
#include <string_view>
#include <QDir>
#include <QFileInfo>

static constexpr std::string_view loaded_tes3_record_id = "";

plugin_saver_t::plugin_saver_t(plugin_session_t & session, const editor_settings_t & settings, log_fn_t log_fn)
    : m_session(session)
    , m_settings(settings)
    , m_log(std::move(log_fn))
{}

void plugin_saver_t::set_navigation_rebuild_callback(navigation_rebuild_fn_t rebuild_fn)
{
	m_navigation_rebuild = std::move(rebuild_fn);
}

void plugin_saver_t::set_automation_mode(bool enabled)
{
	m_automation_mode = enabled;
}

void plugin_saver_t::note_copy_source(int plugin_idx)
{
	m_copy_sources.note(m_session.scan(), plugin_idx);
}

void plugin_saver_t::clear_copy_sources()
{
	m_copy_sources.clear();
}

std::string plugin_saver_t::resolve_active_output_path() const
{
	return save_target::output_path(m_session.scan(), resolve_output_directory());
}

std::string plugin_saver_t::resolve_output_directory() const
{
	return save_target::output_directory(
	    m_session.load_base_path(), save_target::relative_output_directory(m_session.load_source(), m_settings));
}

void plugin_saver_t::save_active_plugin()
{
	if (m_automation_mode)
	{
		m_log("[info] automation: merged patch kept in memory, not written to disk");
		return;
	}

	const auto output_path = resolve_active_output_path();
	if (output_path.empty())
	{
		m_log(
		    "[error] cannot save active plugin: output path is empty (load_base_path=" + m_session.load_base_path() +
		    ")");
		return;
	}

	auto output_dir = QDir(QFileInfo(QString::fromStdString(output_path)).absolutePath());
	output_dir.mkpath(".");

	const auto output_filename = std::filesystem::path(output_path).filename().string();
	const std::string description =
	    output_filename == merged_patch::filename ? "Auto-generated merged patch" : "Created with yEditor";
	const bool saved = is_editor_created_plugin(output_filename)
	                       ? save_active_to_file(output_path, { "yEditor", description })
	                       : save_loaded_plugin_to_file(output_path);
	if (saved)
		m_log(
		    "[info] saved " + output_path + " (" + std::to_string(m_session.scan().active_record_count()) +
		    " records)");
	else
		m_log("[error] failed to save " + output_path);
}

void plugin_saver_t::recompute_header_conflict(const std::string & merge_filename)
{
	m_session.scan().recompute_single_conflict("TES3", merge_filename);
	if (m_navigation_rebuild)
		m_navigation_rebuild();
}

bool plugin_saver_t::save_active_to_file(const std::string & output_path, const header_text_t & header_text)
{
	auto & scan = m_session.scan();
	auto & builder = m_session.patch_builder();

	if (!scan.has_active())
		return false;

	const auto masters = build_master_list();
	std::vector<std::string> master_filenames;
	for (const auto & master : masters)
		master_filenames.push_back(master.filename);
	scan.rebase_active_masters(master_filenames);

	fill_patch_builder_from_active();
	const auto merge_filename = std::filesystem::path(output_path).filename().string();
	const bool tes3_is_new = (scan.find_active_content("TES3", merge_filename) == nullptr);

	const auto header_content = patch_builder_t::build_tes3_header(
	    header_text.author, header_text.description, builder.record_count(), masters);

	scan.copy_record_to_active_raw("TES3", merge_filename, header_content);

	const bool saved = builder.save(output_path, header_text.author, header_text.description, masters);

	if (saved && tes3_is_new)
		recompute_header_conflict(merge_filename);

	return saved;
}

bool plugin_saver_t::is_editor_created_plugin(const std::string & filename) const
{
	return save_routing::decide_save_path(filename, m_session.created_plugins()) ==
	       save_routing::save_path_t::created_plugin;
}

void plugin_saver_t::fill_patch_builder_from_active()
{
	auto & builder = m_session.patch_builder();
	const auto arranged = dialogue_arranger::arrange_active(m_session.scan());

	builder.clear();
	for (const auto & record : arranged.records)
	{
		if (record.rec_type == "TES3")
			continue;

		builder.add_record_raw(record.rec_type, record.record_id, record.content);
	}

	log_dialogue_arrangement(arranged);
}

void plugin_saver_t::log_dialogue_arrangement(const dialogue_arranger::arrange_result_t & arranged)
{
	if (!arranged.inserted_topics.empty())
		m_log(
		    "[info] dialogue: added " + std::to_string(arranged.inserted_topics.size()) +
		    " parent topics from the winning plugins");

	for (const auto & topic : arranged.missing_topics)
		m_log("[error] dialogue topic \"" + topic + "\" not found; its responses are written without a topic");
}

bool plugin_saver_t::save_loaded_plugin_to_file(const std::string & output_path)
{
	auto & scan = m_session.scan();
	if (!scan.has_active())
		return false;

	const auto * original_ptr = scan.find_active_content("TES3", std::string(loaded_tes3_record_id));
	if (original_ptr == nullptr)
	{
		m_log("[error] cannot save " + output_path + ": the original plugin header was not found");
		return false;
	}

	const std::string original_header = *original_ptr;
	fill_patch_builder_from_active();

	auto & builder = m_session.patch_builder();
	patch_builder_t::header_update_t update;
	update.record_count = builder.record_count();
	update.extra_masters = m_copy_sources.masters(scan);

	const auto header_content = patch_builder_t::update_tes3_header(original_header, update);
	if (!header_content)
	{
		m_log("[error] cannot save " + output_path + ": the original plugin header could not be parsed");
		return false;
	}

	const auto merge_filename = std::filesystem::path(output_path).filename().string();
	const bool tes3_is_new = (scan.find_active_content("TES3", merge_filename) == nullptr);
	scan.copy_record_to_active_raw("TES3", merge_filename, *header_content);

	const bool saved = builder.save_with_header(output_path, *header_content);
	if (saved && tes3_is_new)
		recompute_header_conflict(merge_filename);

	return saved;
}

std::vector<patch_builder_t::master_entry_t> plugin_saver_t::build_master_list() const
{
	merge_exclusions_t exclusions;
	exclusions.set_rules(merge_exclusions_t::parse(m_settings.merge_excludes));
	return save_target::master_list(m_session.scan(), exclusions);
}

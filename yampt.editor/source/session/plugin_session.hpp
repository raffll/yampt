#pragma once

#include <scanner/plugin_scan.hpp>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <QObject>

class patch_builder_t;

class plugin_session_t : public QObject
{
	Q_OBJECT

public:
	explicit plugin_session_t(QObject * parent = nullptr);
	~plugin_session_t() override;

	enum class load_source_t
	{
		none,
		folder,
		openmw_cfg,
		mo2_profile
	};

	static std::vector<std::string> list_folder_plugins(const std::string & folder_path);
	void load_from_folder(const std::vector<std::string> & paths, const std::string & base_path);
	void load_from_mo2_profile(const QString & profile_dir);
	void load_from_openmw_cfg(const QString & cfg_path);
	void unload_all();

	void set_ignored_conflict_sub_records(const sub_record_key_set_t & ignored);
	plugin_scan_t & scan();
	const plugin_scan_t & scan() const;
	patch_builder_t & patch_builder();

	void save_session_state(const QString & ini_path);
	void restore_session_state(const QString & ini_path);

	void register_created_plugin(const std::string & filename);
	const std::set<std::string> & created_plugins() const;

	// Guard patch is hidden until it follows its requirements (.kiro/docs/reference/guard-patch-requirements.md).
	// While off, patch_plugins() is empty everywhere (merge, icons, menu); saved marks are kept untouched.
	static constexpr bool guard_patch_enabled = false;

	const std::set<std::string> & patch_plugins() const;
	const std::set<std::string> & stored_patch_plugins() const;
	void set_patch_plugins(const std::set<std::string> & patch);

	load_source_t load_source() const;
	const std::string & load_base_path() const;

	const std::vector<std::string> & lua_data_paths() const;
	const std::vector<std::string> & lua_mod_names() const;
	// The copy of the plugin the game loads, by the rules of the current load source, or an empty string.
	std::string game_plugin_copy(const std::string & filename) const;

signals:
	void plugins_loaded();
	void plugins_unloaded();
	void log_message(const std::string & message);
	void load_progress(int done, int total);
	void load_phase(const std::string & label);

private:
	struct mo2_resolve_context_t
	{
		std::vector<std::string> enabled_mods;
		QString mods_path;
		QString game_data_path;
		QString overwrite_path;
	};

	std::vector<std::string> parse_mo2_profile(const QString & profile_dir);
	std::vector<std::string> read_load_order(const QString & profile_dir);
	QString resolve_game_data_path(const QString & mo2_root_path);
	void append_output_plugins(std::vector<std::string> & paths, const QString & output_dir);
	void append_output_plugins_from_data_dirs(
	    std::vector<std::string> & paths,
	    const std::vector<std::string> & data_dirs);
	std::vector<std::string> parse_openmw_cfg(const QString & cfg_path);
	std::vector<std::string> resolve_mo2_plugins(
	    const std::vector<std::string> & plugin_names,
	    const mo2_resolve_context_t & context);
	std::vector<std::string> resolve_openmw_content(
	    const std::vector<std::string> & content_names,
	    const std::vector<std::string> & data_dirs);
	static std::string resolve_single_content(
	    const std::string & content_name,
	    const std::vector<std::string> & data_dirs);
	void load_plugins_internal(const std::vector<std::string> & paths);
	void unload_if_loaded();
	void reset_scan();
	void warn_missing_masters();
	void restore_folder_session();
	void restore_active_plugin(const std::string & active_path);
	void build_lua_paths_for_mo2(const QString & profile_dir);
	void build_lua_paths_for_openmw(const QString & cfg_path);

	plugin_scan_t m_scan;
	sub_record_key_set_t m_ignored_conflict_sub_records;
	std::unique_ptr<patch_builder_t> m_patch_builder;

	std::set<std::string> m_patch_plugins;
	std::set<std::string> m_created_plugins;
	load_source_t m_load_source = load_source_t::none;
	std::string m_load_base_path;
	std::vector<std::string> m_lua_data_paths;
	std::vector<std::string> m_lua_mod_names;
	plugin_scan_t::shadowed_copies_t m_shadowed_copies;
	mo2_resolve_context_t m_mo2_context;
	std::vector<std::string> m_openmw_data_dirs;
};

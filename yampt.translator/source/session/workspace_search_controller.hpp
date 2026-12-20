#pragma once
#include "../editor/workspace_search.hpp"
#include "session.hpp"
#include <functional>
#include <string>
class log_view_t;
class workspace_search_view_t;
class QString;

struct workspace_search_callbacks_t
{
	std::function<bool(const std::string & document_path)> open_document;
	std::function<void()> show_records;
	std::function<bool(const table_row_t & wanted)> select_row;
};

struct workspace_search_deps_t
{
	session_t & session;
	workspace_search_view_t & view;
	log_view_t & log_view;
	workspace_search_callbacks_t callbacks;
};

class workspace_search_controller_t
{
public:
	explicit workspace_search_controller_t(workspace_search_deps_t deps);
	void on_search_requested(const QString & phrase);
	void on_result_activated(const workspace_search::search_hit_t & hit);

private:
	workspace_search_deps_t m_deps;
};
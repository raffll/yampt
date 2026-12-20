#include "workspace_search_controller.hpp"
#include "../view/log_view.hpp"
#include "../view/workspace_search_view.hpp"
#include <QString>

namespace {
constexpr size_t max_result_count = 1000;
} // namespace

workspace_search_controller_t::workspace_search_controller_t(workspace_search_deps_t deps)
    : m_deps(std::move(deps))
{}

void workspace_search_controller_t::on_search_requested(const QString & phrase)
{
	std::vector<workspace_search::searchable_document_t> documents;
	for (const auto * document : m_deps.session.all())
		documents.push_back({ document->path(), document->build_rows() });
	const auto result = workspace_search::search_documents(
	    documents, { .phrase = phrase.toStdString(), .max_hit_count = max_result_count });
	m_deps.view.show_results(result);
}

void workspace_search_controller_t::on_result_activated(const workspace_search::search_hit_t & hit)
{
	if (!m_deps.callbacks.open_document(hit.document_path))
	{
		m_deps.log_view.append_log("search", "[warning] could not open \"" + hit.document_path + "\"\r\n");
		return;
	}
	m_deps.callbacks.show_records();
	if (m_deps.callbacks.select_row(hit.row))
		return;
	m_deps.log_view.append_log(
	    "search",
	    "[warning] \"" + hit.row.key_text + "\" in \"" + hit.document_path + "\" is hidden by the current filters\r\n");
}
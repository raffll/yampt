#include "match_highlight_delegate.hpp"
#include "../editor/row_filter.hpp"
#include "../model/record_table_model.hpp"
#include <optional>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QTextDocument>

namespace {
const QString match_open_tag = "<span style=\"background-color:#ffd54f;color:#000000\">";
const QString match_close_tag = "</span>";

QString escape_piece(const QString & text)
{
	return text.toHtmlEscaped();
}

QString highlight_html(const std::string & text, const std::vector<match_range_t> & ranges)
{
	QString html;
	size_t position = 0;
	for (const auto & range : ranges)
	{
		const auto before = std::string_view(text).substr(position, range.byte_offset - position);
		const auto matched = std::string_view(text).substr(range.byte_offset, range.byte_length);
		html += escape_piece(QString::fromUtf8(before.data(), static_cast<qsizetype>(before.size())));
		html += match_open_tag;
		html += escape_piece(QString::fromUtf8(matched.data(), static_cast<qsizetype>(matched.size())));
		html += match_close_tag;
		position = range.byte_offset + range.byte_length;
	}
	const auto rest = std::string_view(text).substr(position);
	html += escape_piece(QString::fromUtf8(rest.data(), static_cast<qsizetype>(rest.size())));
	static const QRegularExpression line_break("\r\n|\r|\n");
	return html.replace(line_break, " ");
}

std::optional<search_column_t> searched_column_of(table_col_t logical_column)
{
	switch (logical_column)
	{
	case col_key:
		return search_column_t::key;
	case col_original:
		return search_column_t::original;
	case col_translation:
		return search_column_t::translation;
	case col_id:
	case col_status:
	case col_dictionary:
	case col_count:
		return std::nullopt;
	}
	return std::nullopt;
}

std::vector<match_range_t> ranges_for_cell(const row_filter_t & row_filter, const QModelIndex & index)
{
	const auto * table_model = qobject_cast<const record_table_model_t *>(index.model());
	if (!table_model || !row_filter.has_query())
		return {};

	const auto column = searched_column_of(table_model->columns().at(index.column()));
	if (!column || !row_filter.searches_column(*column))
		return {};

	return row_filter.match_ranges(index.data(Qt::DisplayRole).toString().toStdString());
}

} // namespace

match_highlight_delegate_t::match_highlight_delegate_t(const row_filter_t & row_filter, QObject * parent)
    : QStyledItemDelegate(parent)
    , m_row_filter(row_filter)
{}

void match_highlight_delegate_t::paint(
    QPainter * painter,
    const QStyleOptionViewItem & option,
    const QModelIndex & index) const
{
	QStyleOptionViewItem styled_option = option;
	initStyleOption(&styled_option, index);
	const auto cell_text = styled_option.text.toStdString();
	const auto ranges = ranges_for_cell(m_row_filter, index);
	if (ranges.empty())
	{
		QStyledItemDelegate::paint(painter, option, index);
		return;
	}

	styled_option.text.clear();
	const auto * style = styled_option.widget ? styled_option.widget->style() : QApplication::style();
	style->drawControl(QStyle::CE_ItemViewItem, &styled_option, painter, styled_option.widget);
	const auto text_rectangle =
	    style->subElementRect(QStyle::SE_ItemViewItemText, &styled_option, styled_option.widget);
	QTextDocument document;
	document.setDefaultFont(styled_option.font);
	document.setDocumentMargin(0);
	document.setHtml(highlight_html(cell_text, ranges));
	QAbstractTextDocumentLayout::PaintContext paint_context;
	const auto text_role = (styled_option.state & QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text;
	paint_context.palette.setColor(QPalette::Text, styled_option.palette.color(text_role));
	painter->save();
	const auto horizontal_margin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, &styled_option, styled_option.widget) + 1;
	const auto vertical_offset = (text_rectangle.height() - static_cast<int>(document.size().height())) / 2;
	painter->translate(text_rectangle.left() + horizontal_margin, text_rectangle.top() + vertical_offset);
	painter->setClipRect(QRect(QPoint(0, -vertical_offset), text_rectangle.size()));
	document.documentLayout()->draw(painter, paint_context);
	painter->restore();
}
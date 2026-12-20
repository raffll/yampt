#include "match_highlight_delegate.hpp"
#include "../editor/workspace_search.hpp"
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QTextDocument>

namespace {
constexpr int first_highlighted_column = 1;
const QString match_open_tag = "<span style=\"background-color:#ffd54f;color:#000000\">";
const QString match_close_tag = "</span>";

QString escape_piece(const QString & text)
{
	return text.toHtmlEscaped();
}

QString highlight_html(const std::string & text, const std::string & phrase)
{
	const auto ranges = workspace_search::find_match_ranges(text, phrase);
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
} // namespace

match_highlight_delegate_t::match_highlight_delegate_t(QObject * parent)
    : QStyledItemDelegate(parent)
{}

void match_highlight_delegate_t::set_phrase(const std::string & phrase)
{
	m_phrase = phrase;
}

void match_highlight_delegate_t::paint(
    QPainter * painter,
    const QStyleOptionViewItem & option,
    const QModelIndex & index) const
{
	if (index.column() < first_highlighted_column)
	{
		QStyledItemDelegate::paint(painter, option, index);
		return;
	}
	QStyleOptionViewItem styled_option = option;
	initStyleOption(&styled_option, index);
	const auto cell_text = styled_option.text.toStdString();
	styled_option.text.clear();
	const auto * style = styled_option.widget ? styled_option.widget->style() : QApplication::style();
	style->drawControl(QStyle::CE_ItemViewItem, &styled_option, painter, styled_option.widget);
	const auto text_rectangle =
	    style->subElementRect(QStyle::SE_ItemViewItemText, &styled_option, styled_option.widget);
	QTextDocument document;
	document.setDefaultFont(styled_option.font);
	document.setHtml(highlight_html(cell_text, m_phrase));
	QAbstractTextDocumentLayout::PaintContext paint_context;
	const auto text_role = (styled_option.state & QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text;
	paint_context.palette.setColor(QPalette::Text, styled_option.palette.color(text_role));
	painter->save();
	painter->translate(text_rectangle.topLeft());
	painter->setClipRect(QRect(QPoint(0, 0), text_rectangle.size()));
	document.documentLayout()->draw(painter, paint_context);
	painter->restore();
}
#include "spell_context_menu.hpp"
#include "../editor/spell_checker.hpp"
#include "../editor/spell_word_utils.hpp"
#include "../highlighter/editor_highlighter.hpp"
#include "../view/translation_edit_view.hpp"
#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QTextCursor>

spell_context_menu_t::spell_context_menu_t(spell_checker_t * checker, editor_highlighter_t * highlighter)
    : m_checker(checker)
    , m_highlighter(highlighter)
{}

bool spell_context_menu_t::show_menu(translation_edit_view_t * editor, const QPoint & position)
{
	if (editor->isReadOnly() || !m_highlighter->spell_check_active())
		return false;

	const auto span =
	    spell_word_utils::find_word_span(editor->toPlainText(), editor->cursorForPosition(position).position());
	if (span.start == span.end)
		return false;

	const auto word = editor->toPlainText().mid(span.start, span.end - span.start).toStdString();
	if (m_checker->check_word(word))
		return false;

	QMenu menu;
	for (const auto & suggestion : spell_word_utils::limit_suggestions(m_checker->suggest(word)))
		menu.addAction(QString::fromStdString(suggestion));
	menu.addSeparator();
	auto * add_action = menu.addAction(QCoreApplication::translate("yTranslator", "Add to dictionary"));
	add_action->setToolTip(QCoreApplication::translate("yTranslator", "Stop marking this word as misspelled"));
	const auto * selected = menu.exec(editor->viewport()->mapToGlobal(position));
	if (!selected)
		return true;

	if (selected == add_action)
	{
		m_checker->add_to_user_dict(word);
		m_highlighter->rehighlight();
		return true;
	}

	QTextCursor cursor = editor->textCursor();
	cursor.setPosition(span.start);
	cursor.setPosition(span.end, QTextCursor::KeepAnchor);
	cursor.insertText(selected->text());
	return true;
}
#pragma once

#include <utility/domain_types.hpp>
#include <QPlainTextEdit>

class QKeyEvent;
class QContextMenuEvent;
class QMimeData;
class spell_context_menu_t;

class translation_edit_view_t : public QPlainTextEdit
{
	Q_OBJECT

public:
	explicit translation_edit_view_t(QWidget * parent = nullptr);

	void set_block_multiline(bool value);
	void set_auto_capitalize(bool value);
	void set_record_type(rec_type_t type);
	void set_spell_context_menu(spell_context_menu_t * spell_menu);

	using QPlainTextEdit::blockBoundingGeometry;
	using QPlainTextEdit::blockBoundingRect;
	using QPlainTextEdit::contentOffset;
	using QPlainTextEdit::firstVisibleBlock;

protected:
	void keyPressEvent(QKeyEvent * event) override;
	void insertFromMimeData(const QMimeData * source) override;
	void contextMenuEvent(QContextMenuEvent * event) override;

signals:
	void navigate_next();
	void navigate_prev();

private:
	bool handle_navigation_keys(QKeyEvent * event);
	bool handle_multiline_guard(QKeyEvent * event);
	void apply_auto_capitalize();

	bool m_block_multiline = false;
	bool m_auto_capitalize = false;
	rec_type_t m_record_type = rec_type_t::unknown;
	spell_context_menu_t * m_spell_context_menu = nullptr;
};

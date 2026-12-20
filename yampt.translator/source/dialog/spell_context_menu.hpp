#pragma once
class translation_edit_view_t;
class QPoint;
class editor_highlighter_t;
class spell_checker_t;

class spell_context_menu_t
{
public:
	spell_context_menu_t(spell_checker_t * checker, editor_highlighter_t * highlighter);
	bool show_menu(translation_edit_view_t * editor, const QPoint & position);

private:
	spell_checker_t * m_checker = nullptr;
	editor_highlighter_t * m_highlighter = nullptr;
};
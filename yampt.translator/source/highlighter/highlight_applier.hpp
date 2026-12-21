#pragma once

#include <vector>
#include <QList>
#include <QTextEdit>

inline constexpr int highlight_kind_property = QTextFormat::UserProperty;

struct highlight_position_t;
class translation_edit_view_t;

struct extra_selections_state_t
{
	QList<QTextEdit::ExtraSelection> annotations;
	QList<QTextEdit::ExtraSelection> grammar;
	QList<QTextEdit::ExtraSelection> adapted_diff;
	QList<QTextEdit::ExtraSelection> overflow;
};

class highlight_applier_t
{
public:
	static QList<QTextEdit::ExtraSelection> build_selections(
	    translation_edit_view_t * editor,
	    const std::vector<highlight_position_t> & highlights);

	static void apply(translation_edit_view_t * editor, const extra_selections_state_t & state);
};

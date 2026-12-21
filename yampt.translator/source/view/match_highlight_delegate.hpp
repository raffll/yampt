#pragma once
#include <QStyledItemDelegate>

class row_filter_t;

class match_highlight_delegate_t : public QStyledItemDelegate
{
public:
	match_highlight_delegate_t(const row_filter_t & row_filter, QObject * parent);

	void paint(QPainter * painter, const QStyleOptionViewItem & option, const QModelIndex & index) const override;

private:
	const row_filter_t & m_row_filter;
};

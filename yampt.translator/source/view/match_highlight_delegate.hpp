#pragma once
#include <string>
#include <QStyledItemDelegate>

class match_highlight_delegate_t : public QStyledItemDelegate
{
public:
	explicit match_highlight_delegate_t(QObject * parent = nullptr);
	void set_phrase(const std::string & phrase);
	void paint(QPainter * painter, const QStyleOptionViewItem & option, const QModelIndex & index) const override;

private:
	std::string m_phrase;
};
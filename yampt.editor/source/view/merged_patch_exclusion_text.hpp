#pragma once
#include <scanner/merged_patch_exclusion.hpp>
#include <QCoreApplication>
#include <QString>
#include <QStringList>

namespace merged_patch_exclusion_text {
inline QString excluded_label()
{
	return QCoreApplication::translate("yEditor", "[Excluded]");
}

inline QString excluded_prefix(const exclusion_mark_t & mark)
{
	if (!mark.is_marked())
		return {};

	return excluded_label() + " ";
}

inline QString reason(const exclusion_hit_t & hit)
{
	const auto target = QString::fromStdString(hit.rule_target);
	switch (hit.reason)
	{
	case exclusion_reason_t::rule_file:
		return QCoreApplication::translate("yEditor", "Excluded by rule file:%1").arg(target);
	case exclusion_reason_t::rule_record_id:
		return QCoreApplication::translate("yEditor", "Excluded by rule id:%1").arg(target);
	case exclusion_reason_t::rule_record_type:
		return QCoreApplication::translate("yEditor", "Excluded by rule type:%1").arg(target);
	case exclusion_reason_t::rule_sub_record:
		return QCoreApplication::translate("yEditor", "Excluded by rule sub:%1").arg(target);
	}
	return {};
}

inline QString reasons(const exclusion_mark_t & mark)
{
	QStringList lines;
	for (const auto & hit : mark.hits)
		lines << reason(hit);
	return lines.join('\n');
}
} // namespace merged_patch_exclusion_text

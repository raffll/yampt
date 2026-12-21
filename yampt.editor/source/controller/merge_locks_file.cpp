#include "merge_locks_file.hpp"
#include "../session/merged_patch_name.hpp"
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QSettings>

namespace merge_locks_file {

std::string path_in_directory(const std::string & output_directory)
{
	if (output_directory.empty())
		return {};

	const auto locks_name = std::string(merged_patch::filename) + std::string(merged_patch::locks_suffix);
	return QDir(QString::fromStdString(output_directory)).filePath(QString::fromStdString(locks_name)).toStdString();
}

void save(const std::string & path, const std::vector<merge_lock_t> & locks)
{
	if (path.empty())
		return;

	QFile::remove(QString::fromStdString(path));

	if (locks.empty())
		return;

	QSettings sidecar(QString::fromStdString(path), QSettings::IniFormat);
	sidecar.beginWriteArray("locks");
	for (int i = 0; i < static_cast<int>(locks.size()); ++i)
	{
		const auto & lock = locks[static_cast<size_t>(i)];
		sidecar.setArrayIndex(i);
		sidecar.setValue("rec_type", QString::fromStdString(lock.rec_type));
		sidecar.setValue("record_id", QString::fromStdString(lock.record_id));
		sidecar.setValue("scope", static_cast<int>(lock.scope));
		sidecar.setValue("sub_type", QString::fromStdString(lock.sub_type));
		sidecar.setValue("occurrence", lock.occurrence);
		sidecar.setValue("field_index", lock.field_index);
		sidecar.setValue("bit_index", lock.bit_index);
		sidecar.setValue("sub_size", static_cast<qulonglong>(lock.sub_size));
		sidecar.setValue("group_start", lock.group_start);
		sidecar.setValue("group_end", lock.group_end);
		sidecar.setValue(
		    "frozen",
		    QString::fromLatin1(
		        QByteArray(lock.frozen_content.data(), static_cast<int>(lock.frozen_content.size())).toBase64()));
	}

	sidecar.endArray();
}

std::vector<merge_lock_t> load(const std::string & path)
{
	if (path.empty() || !QFile::exists(QString::fromStdString(path)))
		return {};

	QSettings sidecar(QString::fromStdString(path), QSettings::IniFormat);
	std::vector<merge_lock_t> locks;

	const int size = sidecar.beginReadArray("locks");
	for (int i = 0; i < size; ++i)
	{
		sidecar.setArrayIndex(i);
		merge_lock_t lock;

		const int scope_value = sidecar.value("scope").toInt();
		if (!merge_lock_scope::scope_from_value(scope_value, lock.scope))
		{
			app_logger_t::add_log(
			    "[debug] skipping lock with invalid scope " + std::to_string(scope_value) + " in " + path + "\r\n",
			    true);
			continue;
		}

		lock.rec_type = sidecar.value("rec_type").toString().toStdString();
		lock.record_id = sidecar.value("record_id").toString().toStdString();
		lock.sub_type = sidecar.value("sub_type").toString().toStdString();
		lock.occurrence = sidecar.value("occurrence").toInt();
		lock.field_index = sidecar.value("field_index", -1).toInt();
		lock.bit_index = sidecar.value("bit_index", -1).toInt();
		lock.sub_size = static_cast<size_t>(sidecar.value("sub_size", 0).toULongLong());
		lock.group_start = sidecar.value("group_start", -1).toInt();
		lock.group_end = sidecar.value("group_end", -1).toInt();

		const auto decoded = QByteArray::fromBase64(sidecar.value("frozen").toString().toLatin1());
		lock.frozen_content.assign(decoded.constData(), static_cast<size_t>(decoded.size()));

		if (lock.scope == lock_scope_t::group)
			lock.group_members =
			    sub_record_merge_t::group_members_in_range(lock.frozen_content, lock.group_start, lock.group_end);

		locks.push_back(std::move(lock));
	}

	sidecar.endArray();
	return locks;
}

} // namespace merge_locks_file

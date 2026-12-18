#ifndef GUI_OPERATIONS_H
#define GUI_OPERATIONS_H
#include <QtCore>
#include "modules.h"

namespace GuiOps {
QString text(const std::string &value);
std::string bytes(const QString &value);
bool validCode(const QString &value);
QStringList classes(const DataStore &db);
// 所有业务文件先序列化；逐文件原子替换，失败时恢复已替换文件。
bool save(const DataStore &db, const QStringList &classNames, QString &error);
bool readText(const QString &path, QString &content, QString &error);
bool writeFile(const QString &path, const QByteArray &content, QString &error);
bool importScores(DataStore &next, const QString &path, QString &report, QString &error);
bool importAccounts(DataStore &next, const QString &path, QString &report, QString &error);
bool validate(const DataStore &db, QString &error);
bool backup(const DataStore &db, const QString &name, QString &error);
bool restore(const QString &name, DataStore &next, QStringList &classNames, QString &error);
bool personalReport(const DataStore &db, const QString &id, const QString &code,
                    const QString &path, QString &error);
bool classReports(const DataStore &db, const QString &cls, const QString &directory,
                  QString &error);
} // namespace GuiOps
#endif

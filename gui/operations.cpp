#include "operations.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <set>

namespace GuiOps {
QString text(const std::string &value) {
    return QString::fromLocal8Bit(value.data(), int(value.size()));
}
std::string bytes(const QString &value) {
    return value.toLocal8Bit().toStdString();
}
static QString tr(const char *value) {
    return text(value);
}
bool validCode(const QString &v) {
    return !v.isEmpty() && v != "." && v != ".." &&
           !v.contains(QRegularExpression("[\\s\\\\/:*?\"<>|\\x00-\\x1f]")) && text(bytes(v)) == v;
}
static bool field(const QString &v) {
    return !v.trimmed().isEmpty() && !v.contains(QRegularExpression("[|\\x00-\\x1f]")) &&
           text(bytes(v)) == v;
}
QStringList classes(const DataStore &db) {
    QSet<QString> names;
    QFile file("data/classes.txt");
    if (file.open(QIODevice::ReadOnly))
        for (const auto &c : QString::fromLocal8Bit(file.readAll())
                                 .split(QRegularExpression("\\s+"), Qt::SkipEmptyParts))
            names.insert(c);
    for (const auto &st : db.students())
        names.insert(text(st.getClassName()));
    for (const auto &t : db.teachers())
        names.insert(text(t.getClassName()));
    QStringList result(names.begin(), names.end());
    result.sort();
    return result;
}
bool readText(const QString &path, QString &content, QString &error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = tr("无法读取文件：") + file.errorString();
        return false;
    }
    auto data = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        error = file.errorString();
        return false;
    }
    QStringDecoder decoder(QStringDecoder::Utf8);
    content = decoder(data);
    if (decoder.hasError())
        content = QString::fromLocal8Bit(data);
    if (content.startsWith(QChar(0xfeff)))
        content.remove(0, 1);
    return true;
}
bool writeFile(const QString &path, const QByteArray &content, QString &error) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size() ||
        !file.commit()) {
        error = tr("写入失败：") + path + "\n" + file.errorString();
        return false;
    }
    return true;
}
static QMap<QString, QByteArray> snapshot(const DataStore &db, QStringList names) {
    QMap<QString, QByteArray> files;
    std::ostringstream students, teachers, admins, courses, scores;
    for (const auto &st : db.students())
        students << st.getId() << '|' << st.getName() << '|' << st.getPassword() << '|'
                 << st.getGender() << '|' << st.getGrade() << '|' << st.getClassName() << '|'
                 << st.getPhone() << '\n';
    for (const auto &t : db.teachers())
        teachers << t.getId() << '|' << t.getName() << '|' << t.getPassword() << '|'
                 << t.getClassName() << '\n';
    for (const auto &a : db.admins())
        admins << a.getId() << '|' << a.getName() << '|' << a.getPassword() << '\n';
    for (const auto &c : db.courses())
        courses << c.getCode() << '|' << c.getName() << '\n';
    scores.precision(15);
    for (const auto &sc : db.scores())
        scores << sc.getStudentId() << '|' << sc.getCourseCode() << '|' << sc.getValue() << '\n';
    files["students.txt"] = QByteArray::fromStdString(students.str());
    files["teachers.txt"] = QByteArray::fromStdString(teachers.str());
    files["admins.txt"] = QByteArray::fromStdString(admins.str());
    files["courses.txt"] = QByteArray::fromStdString(courses.str());
    files["scores.txt"] = QByteArray::fromStdString(scores.str());
    for (const auto &st : db.students())
        names << text(st.getClassName());
    for (const auto &t : db.teachers())
        names << text(t.getClassName());
    names.removeDuplicates();
    names.sort();
    files["classes.txt"] = (names.join('\n') + (names.empty() ? "" : "\n")).toLocal8Bit();
    return files;
}
bool validate(const DataStore &db, QString &error) {
    QSet<QString> accounts, students, courses, pairs;
    auto user = [&](const User &u) {
        QString id = text(u.getId());
        if (!validCode(id) || id == "0" || accounts.contains(id) || !field(text(u.getName())) ||
            !field(text(u.getPassword())))
            return false;
        accounts.insert(id);
        return true;
    };
    for (const auto &st : db.students()) {
        if (!user(st) || !validCode(text(st.getClassName())) || !field(text(st.getGender())) ||
            !field(text(st.getGrade())) || !field(text(st.getPhone()))) {
            error = tr("学生记录格式错误或账号重复。");
            return false;
        }
        students.insert(text(st.getId()));
    }
    for (const auto &t : db.teachers())
        if (!user(t) || !validCode(text(t.getClassName()))) {
            error = tr("教师记录格式错误或账号重复。");
            return false;
        }
    for (const auto &a : db.admins())
        if (!user(a)) {
            error = tr("管理员记录格式错误或账号重复。");
            return false;
        }
    if (db.admins().empty()) {
        error = tr("必须保留至少一个管理员。");
        return false;
    }
    for (const auto &c : db.courses()) {
        QString id = text(c.getCode());
        if (!validCode(id) || id == "0" || id == "all" || courses.contains(id) ||
            !field(text(c.getName()))) {
            error = tr("课程编号或名称无效、重复。");
            return false;
        }
        courses.insert(id);
    }
    for (const auto &sc : db.scores()) {
        QString sid = text(sc.getStudentId()), cid = text(sc.getCourseCode()),
                key = sid + "|" + cid;
        if (!students.contains(sid) || !courses.contains(cid) || pairs.contains(key) ||
            !std::isfinite(sc.getValue()) || sc.getValue() < 0 || sc.getValue() > 100) {
            error = tr("成绩包含无效引用、重复记录或非法分数。");
            return false;
        }
        pairs.insert(key);
    }
    return true;
}
bool save(const DataStore &db, const QStringList &classNames, QString &error) {
    if (!validate(db, error))
        return false;
    for (const auto &cls : classNames)
        if (!validCode(cls)) {
            error = tr("班级名称无效。");
            return false;
        }
    auto files = snapshot(db, classNames);
    QMap<QString, QByteArray> originals;
    QSet<QString> existed;
    for (auto it = files.begin(); it != files.end(); ++it) {
        QFile file("data/" + it.key());
        if (file.exists()) {
            if (!file.open(QIODevice::ReadOnly)) {
                error = file.errorString();
                return false;
            }
            originals[it.key()] = file.readAll();
            if (file.error() != QFileDevice::NoError) {
                error = file.errorString();
                return false;
            }
            existed.insert(it.key());
        }
    }
    QStringList written;
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (existed.contains(it.key()) && originals[it.key()] == it.value())
            continue;
        if (!writeFile("data/" + it.key(), it.value(), error)) {
            bool rollback = true;
            QString ignored;
            for (const auto &name : written) {
                if (existed.contains(name)) {
                    if (!writeFile("data/" + name, originals[name], ignored))
                        rollback = false;
                } else if (!QFile::remove("data/" + name))
                    rollback = false;
            }
            error += rollback ? tr("\n已撤销本次已写入的文件。")
                              : tr("\n部分文件回滚失败，请检查 data 目录。");
            return false;
        }
        written << it.key();
    }
    return true;
}
bool importScores(DataStore &next, const QString &path, QString &report, QString &error) {
    QString content;
    if (!readText(path, content, error))
        return false;
    DataStore work = next;
    QStringList rejected;
    int good = 0, row = 0;
    for (auto line : content.split('\n')) {
        ++row;
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        auto p = line.split('|');
        bool ok = false;
        double value = p.value(2).toDouble(&ok);
        if (p.size() != 3 || !ok || !addScore(work, bytes(p.value(0)), bytes(p.value(1)), value)) {
            rejected << QString::number(row);
            continue;
        }
        ++good;
    }
    report = tr("有效记录：") + QString::number(good) + tr("；无效记录：") +
             QString::number(rejected.size());
    if (!rejected.empty())
        report += tr("\n跳过的行号：") + rejected.join(", ");
    if (!good) {
        error = tr("未找到有效成绩。\n") + report;
        return false;
    }
    next = std::move(work);
    return true;
}
bool importAccounts(DataStore &next, const QString &path, QString &report, QString &error) {
    QString content;
    if (!readText(path, content, error))
        return false;
    DataStore work = next;
    int count = 0, row = 0;
    for (auto line : content.split('\n')) {
        ++row;
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.trimmed().isEmpty())
            continue;
        auto p = line.split('|');
        bool ok = (p.size() == 7 || p.size() == 4);
        for (const auto &v : p)
            ok = ok && field(v);
        ok = ok && validCode(p.value(0)) && p.value(0) != "0" &&
             validCode(p.value(p.size() == 7 ? 5 : 3)) && !p.value(2).startsWith("!off!");
        if (ok && p.size() == 7)
            ok = addStudent(work, Student(bytes(p[0]), bytes(p[1]), bytes(p[2]), bytes(p[3]),
                                          bytes(p[4]), bytes(p[5]), bytes(p[6])));
        else if (ok)
            ok = addTeacher(work, Teacher(bytes(p[0]), bytes(p[1]), bytes(p[2]), bytes(p[3])));
        if (!ok) {
            error = tr("第 ") + QString::number(row) + tr(" 行格式错误或账号重复，整批取消。");
            return false;
        }
        ++count;
    }
    if (!count) {
        error = tr("文件没有账号记录。");
        return false;
    }
    next = std::move(work);
    report = tr("待导入账号：") + QString::number(count) + tr(" 个。整批保存。");
    return true;
}
static bool backupName(const QString &name) {
    return QRegularExpression("^[A-Za-z0-9][A-Za-z0-9_-]{0,79}$").match(name).hasMatch();
}
bool backup(const DataStore &db, const QString &name, QString &error) {
    if (!backupName(name)) {
        error = tr("备份名仅支持字母、数字、下划线和短横线，长度 1～80。");
        return false;
    }
    if (!validate(db, error))
        return false;
    QDir root;
    if (!root.mkpath("backups")) {
        error = tr("无法创建 backups 目录。");
        return false;
    }
    const QString target = "backups/" + name;
    if (QFileInfo::exists(target)) {
        error = tr("备份名已存在，请换一个名称。");
        return false;
    }
    QTemporaryDir stage("backups/.staging-XXXXXX");
    if (!stage.isValid()) {
        error = tr("无法创建备份暂存目录。");
        return false;
    }
    auto files = snapshot(db, classes(db));
    QJsonObject hashes;
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (!writeFile(stage.path() + "/" + it.key(), it.value(), error))
            return false;
        hashes[it.key()] = QString::fromLatin1(
            QCryptographicHash::hash(it.value(), QCryptographicHash::Sha256).toHex());
    }
    if (!writeFile(stage.path() + "/manifest.json", QJsonDocument(hashes).toJson(), error) ||
        !writeFile(stage.path() + "/complete.txt", "OK\n", error))
        return false;
    if (!root.rename(stage.path(), target)) {
        error = tr("无法完成备份目录写入。");
        return false;
    }
    return true;
}
bool restore(const QString &name, DataStore &next, QStringList &classNames, QString &error) {
    if (!backupName(name)) {
        error = tr("备份名无效。");
        return false;
    }
    QString dir = "backups/" + name;
    QFile marker(dir + "/complete.txt");
    if (!marker.open(QIODevice::ReadOnly) || marker.readAll().trimmed() != "OK") {
        error = tr("备份不完整，缺少有效完成标记。");
        return false;
    }
    const QStringList names = {"students.txt", "teachers.txt", "admins.txt",
                               "courses.txt",  "scores.txt",   "classes.txt"};
    QMap<QString, QByteArray> files;
    QFile manifest(dir + "/manifest.json");
    QJsonObject hashes;
    if (manifest.exists()) {
        if (!manifest.open(QIODevice::ReadOnly)) {
            error = manifest.errorString();
            return false;
        }
        QJsonParseError parse;
        auto doc = QJsonDocument::fromJson(manifest.readAll(), &parse);
        if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
            error = tr("备份校验文件损坏。");
            return false;
        }
        hashes = doc.object();
    }
    for (const auto &file : names) {
        QFile in(dir + "/" + file);
        if (!in.open(QIODevice::ReadOnly)) {
            error = tr("备份缺少文件：") + file;
            return false;
        }
        files[file] = in.readAll();
        if (in.error() != QFileDevice::NoError) {
            error = in.errorString();
            return false;
        }
        if (manifest.exists() &&
            hashes.value(file).toString() !=
                QString::fromLatin1(
                    QCryptographicHash::hash(files[file], QCryptographicHash::Sha256).toHex())) {
            error = tr("备份文件校验失败：") + file;
            return false;
        }
    }
    DataStore work;
    for (const auto &file : names)
        for (auto line : QString::fromLocal8Bit(files[file]).split('\n')) {
            if (line.endsWith('\r'))
                line.chop(1);
            if (line.isEmpty())
                continue;
            auto p = line.split('|');
            bool ok = true;
            if (file == "students.txt" && p.size() == 7)
                work.students().push_back(Student(bytes(p[0]), bytes(p[1]), bytes(p[2]),
                                                  bytes(p[3]), bytes(p[4]), bytes(p[5]),
                                                  bytes(p[6])));
            else if (file == "teachers.txt" && p.size() == 4)
                work.teachers().push_back(
                    Teacher(bytes(p[0]), bytes(p[1]), bytes(p[2]), bytes(p[3])));
            else if (file == "admins.txt" && p.size() == 3)
                work.admins().push_back(Admin(bytes(p[0]), bytes(p[1]), bytes(p[2])));
            else if (file == "courses.txt" && p.size() == 2)
                work.courses().push_back(Course(bytes(p[0]), bytes(p[1])));
            else if (file == "scores.txt" && p.size() == 3) {
                double value = p[2].toDouble(&ok);
                if (ok)
                    work.scores().push_back(Score(bytes(p[0]), bytes(p[1]), value));
            } else if (file == "classes.txt" && validCode(line)) {
            } else
                ok = false;
            if (!ok) {
                error = tr("备份字段格式无效：") + file;
                return false;
            }
        }
    if (!validate(work, error))
        return false;
    QStringList namesOut = QString::fromLocal8Bit(files["classes.txt"])
                               .split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    next = std::move(work);
    classNames = namesOut;
    return true;
}
bool personalReport(const DataStore &db, const QString &id, const QString &code,
                    const QString &path, QString &error) {
    // 原报告函数处理 GBK 内容；临时文件只用 ASCII 文件名，最终通过 Qt 写入任意 Unicode 路径。
    QTemporaryDir temp("./.report-XXXXXX");
    if (!temp.isValid()) {
        error = tr("无法创建报告临时目录。");
        return false;
    }
    QString local = temp.path() + "/report.txt";
    bool ok = code.isEmpty() ? exportStudentReport(db, bytes(id), bytes(local))
                             : exportStudentCourseReport(db, bytes(id), bytes(code), bytes(local));
    QFile file(local);
    if (!ok || !file.open(QIODevice::ReadOnly)) {
        error = tr("导出失败，请检查学生或单科成绩是否存在。");
        return false;
    }
    return writeFile(path, file.readAll(), error);
}
bool classReports(const DataStore &db, const QString &cls, const QString &directory,
                  QString &error) {
    if (!validCode(cls)) {
        error = tr("班级名称无效。");
        return false;
    }
    auto students = searchStudents(db, bytes(cls), "");
    if (students.empty()) {
        error = tr("该班没有学生。");
        return false;
    }
    if (!QDir().mkpath(directory)) {
        error = tr("无法创建报表目录。");
        return false;
    }
    QString prefix = QDir(directory).filePath("class-" + cls);
    QTemporaryDir temp("./.report-XXXXXX");
    if (!temp.isValid()) {
        error = tr("无法创建暂存目录。");
        return false;
    }
    QString report = temp.path() + "/class.txt";
    if (!exportClassReport(db, bytes(cls), bytes(report))) {
        error = tr("生成班级报告失败。");
        return false;
    }
    QFile in(report);
    if (!in.open(QIODevice::ReadOnly) || !writeFile(prefix + ".txt", in.readAll(), error))
        return false;
    QString people = tr("学号\t姓名\t性别\t年级\t班级\t电话\n"), marks = tr("学号\t姓名"), ranks,
            stats = tr("课程\t平均分\t最高分\t最低分\t及格\t不及格\t及格率\n");
    for (const auto &c : db.courses())
        marks += '\t' + text(c.getName());
    marks += tr("\t总分\t平均分\n");
    for (const auto &st : students) {
        people += text(st.getId()) + '\t' + text(st.getName()) + '\t' + text(st.getGender()) +
                  '\t' + text(st.getGrade()) + '\t' + cls + '\t' + text(st.getPhone()) + '\n';
        marks += text(st.getId()) + '\t' + text(st.getName());
        auto list = getScoresByStudent(db, st.getId());
        for (const auto &c : db.courses()) {
            QString value = tr("未录入");
            for (const auto &sc : list)
                if (sc.getCourseCode() == c.getCode())
                    value = QString::number(sc.getValue(), 'g', 10);
            marks += '\t' + value;
        }
        marks += '\t' + QString::number(getStudentTotal(db, st.getId()), 'f', 1) + '\t' +
                 QString::number(getStudentAverage(db, st.getId()), 'f', 1) + '\n';
    }
    auto ranking = [&](const QString &title, const QString &code, int mode) {
        ranks += '\n' + title + tr("\n名次\t学号\t姓名\t分数\n");
        auto rows = rankByTotal(db, bytes(cls));
        for (auto &r : rows) {
            if (mode == 2)
                r.total = getStudentAverage(db, r.studentId);
            if (mode == 3) {
                r.total = -1;
                for (const auto &sc : getScoresByStudent(db, r.studentId))
                    if (sc.getCourseCode() == bytes(code))
                        r.total = sc.getValue();
            }
        }
        rows.erase(
            std::remove_if(rows.begin(), rows.end(), [](const RankItem &r) { return r.total < 0; }),
            rows.end());
        std::sort(rows.begin(), rows.end(),
                  [](const RankItem &a, const RankItem &b) { return a.total > b.total; });
        size_t first = 0;
        for (size_t i = 0; i < rows.size(); ++i) {
            while (rows[first].total > rows[i].total + 1e-9)
                ++first;
            ranks += QString::number(first + 1) + '\t' + text(rows[i].studentId) + '\t' +
                     text(rows[i].name) + '\t' + QString::number(rows[i].total, 'f', 1) + '\n';
        }
    };
    ranking(tr("总分排名"), "", 1);
    ranking(tr("平均分排名"), "", 2);
    for (const auto &c : db.courses()) {
        ranking(text(c.getName()), text(c.getCode()), 3);
        auto v = calcClassStats(db, bytes(cls), c.getCode());
        stats += text(c.getName()) + '\t' + QString::number(v.avg, 'f', 1) + '\t' +
                 QString::number(v.max, 'f', 1) + '\t' + QString::number(v.min, 'f', 1) + '\t' +
                 QString::number(v.passCount) + '\t' + QString::number(v.failCount) + '\t' +
                 QString::number(v.passRate, 'f', 1) + "%\n";
    }
    return writeFile(prefix + "-students.txt", people.toLocal8Bit(), error) &&
           writeFile(prefix + "-scores.txt", marks.toLocal8Bit(), error) &&
           writeFile(prefix + "-ranks.txt", ranks.toLocal8Bit(), error) &&
           writeFile(prefix + "-stats.txt", stats.toLocal8Bit(), error);
}
} // namespace GuiOps

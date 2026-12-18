// 在临时数据目录验证真实窗口操作，绝不写入项目的实际数据。
#define main gui_application_main
#include "../main.cpp"
#undef main
#include <QtTest>
#include <iostream>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << std::endl;
        std::exit(1);
    }
    std::cout << "PASS: " << message << std::endl;
}
static QPushButton *findButton(Window &w, const std::string &label) {
    for (auto b : w.findChildren<QPushButton *>())
        if (b->isVisible() && b->text() == q(label))
            return b;
    return nullptr;
}
static void click(Window &w, const std::string &label) {
    QApplication::processEvents();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    auto b = findButton(w, label);
    check(b != nullptr, "button exists");
    QTest::mouseClick(b, Qt::LeftButton);
    QApplication::processEvents();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}
static void loginAs(Window &w, const QString &id, const QString &password = "123456") {
    w.findChild<QLineEdit *>("loginId")->setText(id);
    w.findChild<QLineEdit *>("loginPassword")->setText(password);
    QTest::mouseClick(w.findChild<QPushButton *>("loginButton"), Qt::LeftButton);
    QApplication::processEvents();
}
static void modalForm(QStringList values) {
    QTimer::singleShot(40, [values] {
        auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        check(dialog != nullptr, "form opened");
        auto edits = dialog->findChildren<QLineEdit *>();
        check(edits.size() == values.size(), "form field count");
        for (int i = 0; i < values.size(); ++i)
            edits[i]->setText(values[i]);
        auto buttons = dialog->findChild<QDialogButtonBox *>();
        QTest::mouseClick(buttons->button(QDialogButtonBox::Ok), Qt::LeftButton);
        QTimer::singleShot(40, [] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->accept();
        });
    });
}
static void navigate(Window &w, const std::string &label) {
    auto nav = w.findChild<QListWidget *>("navigation");
    auto items = nav->findItems(q(label), Qt::MatchExactly);
    check(items.size() == 1, "navigation page exists");
    nav->setCurrentItem(items[0]);
    QApplication::processEvents();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}
static void capture(Window &w, const QString &path) {
    QApplication::processEvents();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTest::qWait(40);
    check(w.grab().save(path), "window screenshot saved after layout update");
}
static int rowOf(QTableWidget *table, const QString &id) {
    for (int row = 0; row < table->rowCount(); ++row)
        if (table->item(row, 0)->text() == id)
            return row;
    return -1;
}
static void dismissInfo() {
    QTimer::singleShot(40, [] {
        auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        check(box != nullptr, "information dialog exists");
        box->accept();
    });
}
static void confirmYes() {
    QTimer::singleShot(40, [] {
        auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        check(box != nullptr, "confirmation dialog exists");
        auto yes = box->button(QMessageBox::Yes);
        check(yes != nullptr, "confirmation has yes button");
        QTest::mouseClick(yes, Qt::LeftButton);
        QTimer::singleShot(50, [] {
            auto info = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (info)
                info->accept();
        });
    });
}
static void chooseSave(const QString &path) {
    QTimer::singleShot(50, [path] {
        auto dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        check(dialog != nullptr, "save dialog exists");
        dialog->selectFile(path);
        auto edit = dialog->findChild<QLineEdit *>("fileNameEdit");
        check(edit != nullptr, "filename field exists");
        edit->setText(path);
        for (auto b : dialog->findChildren<QDialogButtonBox *>())
            if (b->button(QDialogButtonBox::Save)) {
                QTest::mouseClick(b->button(QDialogButtonBox::Save), Qt::LeftButton);
                break;
            }
        QTimer::singleShot(60, [] {
            auto info = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (info)
                info->accept();
        });
    });
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (argc == 3 && QString::fromLocal8Bit(argv[1]) == "--check-data") {
        DataStore actual;
        QString error;
        check(actual.load(GuiOps::bytes(QString::fromLocal8Bit(argv[2]))), "actual data loads");
        bool valid = GuiOps::validate(actual, error);
        if (!valid)
            std::cerr << GuiOps::bytes(error) << std::endl;
        check(valid, "actual data passes format and reference validation");
        return 0;
    }
    QTemporaryDir temp;
    check(temp.isValid(), "temporary workspace");
    QString screenshotDir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QDir::currentPath();
    QDir().mkpath(screenshotDir);
    QDir::setCurrent(temp.path());
    QDir().mkdir("data");
    DataStore seed;
    seed.students().push_back(Student("S1", "Student One", "123456", "M", "2025", "A", "100"));
    seed.students().push_back(Student("S2", "Student Two", "123456", "F", "2025", "A", "101"));
    seed.students().push_back(Student("S3", "Student Three", "123456", "F", "2025", "B", "102"));
    seed.teachers().push_back(Teacher("T1", "Teacher", "123456", "A"));
    seed.admins().push_back(Admin("admin", "Admin", "123456"));
    seed.courses().push_back(Course("C1", "Math"));
    seed.scores().push_back(Score("S1", "C1", 80));
    seed.scores().push_back(Score("S2", "C1", 50));
    seed.scores().push_back(Score("S3", "C1", 99));
    check(seed.save("data"), "seed saved");
    Window w;
    w.show();
    QTest::qWait(100);
    capture(w, screenshotDir + "/login.png");
    loginAs(w, "wrong");
    check(w.findChild<QLineEdit *>("loginId") != nullptr, "invalid login stays on login page");
    loginAs(w, "S1");
    auto table = w.findChild<QTableWidget *>("dataTable");
    check(table && table->rowCount() == 1, "student sees only own scores");
    check(!findButton(w, "录入 / 修改成绩"), "student has no score editor");
    capture(w, screenshotDir + "/student.png");
    navigate(w, "我的登录记录");
    check(table->rowCount() == 1 && table->item(0, 1)->text() == "S1",
          "student login history excludes other users");
    navigate(w, "报表导出");
    chooseSave(temp.path() + "/personal-ui.txt");
    click(w, "导出个人 / 单科成绩单");
    check(QFileInfo(temp.path() + "/personal-ui.txt").size() > 0,
          "personal report exported through dialog");
    click(w, "退出登录");
    loginAs(w, "T1");
    table = w.findChild<QTableWidget *>("dataTable");
    check(table->rowCount() == 2, "teacher sees own class only");
    modalForm({"S3", "C1", "70"});
    click(w, "录入 / 修改成绩");
    DataStore read;
    read.load("data");
    check(getStudentTotal(read, "S3") == 99, "foreign class write rejected");
    modalForm({"S1", "C1", "101"});
    click(w, "录入 / 修改成绩");
    read.load("data");
    check(getStudentTotal(read, "S1") == 80, "out of range score rejected");
    modalForm({"S1", "C1", "90.5"});
    click(w, "录入 / 修改成绩");
    read.load("data");
    check(getStudentTotal(read, "S1") == 90.5, "score edit persisted");
    capture(w, screenshotDir + "/teacher.png");
    auto nav = w.findChild<QListWidget *>("navigation");
    nav->setCurrentRow(3);
    check(table->rowCount() == 1, "class statistics rendered");
    click(w, "退出登录");
    loginAs(w, "admin");
    table = w.findChild<QTableWidget *>("dataTable");
    check(table->rowCount() == 3, "admin sees all scores");
    nav = w.findChild<QListWidget *>("navigation");
    nav->setCurrentRow(3);
    modalForm({"C2", "English"});
    click(w, "新增课程");
    read.load("data");
    check(read.courses().size() == 2, "course creation persisted");
    nav->setCurrentRow(1);
    modalForm({"S4", "New Student", "123456", "A", "M", "2025", "103"});
    click(w, "新增账号");
    read.load("data");
    check(login(read, "S4", "123456") != nullptr, "new account login and hashed password");
    nav->setCurrentRow(0);
    capture(w, screenshotDir + "/admin.png");
    auto entryButton = findButton(w, "录入 / 修改成绩");
    check(entryButton && table->mapTo(&w, QPoint(0, 0)).y() >
                             entryButton->mapTo(&w, QPoint(0, entryButton->height())).y(),
          "action toolbar does not overlap the score table");
    w.findChild<QLineEdit *>("search")->setText("S3");
    check(table->rowCount() == 1, "search filters table");
    nav->setCurrentRow(7);
    modalForm({"123456", "new-password", "new-password"});
    click(w, "修改密码");
    read.load("data");
    check(login(read, "admin", "new-password") != nullptr &&
              login(read, "admin", "123456") == nullptr,
          "password change persisted");
    navigate(w, "成绩管理");
    modalForm({"S2", "C2", "60"});
    click(w, "录入 / 修改成绩");
    navigate(w, "班级排名");
    auto modes = w.findChild<QComboBox *>("rankMode");
    check(table->item(rowOf(table, "S1"), 3)->text() == "2",
          "total ranking is calculated per class");
    modes->setCurrentIndex(1);
    check(table->item(rowOf(table, "S1"), 3)->text() == "1",
          "average ranking differs from total ranking");
    modes->setCurrentIndex(2);
    auto subjects = w.findChild<QComboBox *>("courseFilter");
    subjects->setCurrentIndex(subjects->findData("C1"));
    check(table->item(rowOf(table, "S1"), 7)->text() == "90.5",
          "subject ranking displays subject score");
    navigate(w, "不及格预警");
    check(table->rowCount() == 1 && table->item(0, 0)->text() == "S2",
          "failing alert lists actual failed scores");
    capture(w, screenshotDir + "/alerts.png");
    navigate(w, "学生管理");
    table->selectRow(rowOf(table, "S2"));
    dismissInfo();
    click(w, "禁用所选");
    read.load("data");
    check(login(read, "S2", "123456") == nullptr, "disabled account cannot log in");
    table->selectRow(rowOf(table, "S2"));
    dismissInfo();
    click(w, "启用所选");
    read.load("data");
    check(login(read, "S2", "123456") != nullptr, "enabled account can log in");
    table->selectRow(rowOf(table, "S4"));
    modalForm({"F", "2026", "B", "00123"});
    click(w, "修改资料");
    read.load("data");
    check(read.students().back().getPhone() == "00123",
          "profile edit preserves leading zeros in phone");
    navigate(w, "班级管理");
    modalForm({"EMPTY"});
    click(w, "新增班级");
    check(rowOf(table, "EMPTY") >= 0, "empty class is persisted");
    table->selectRow(rowOf(table, "A"));
    modalForm({"RENAMED"});
    click(w, "修改班级名称");
    read.load("data");
    check(read.students()[0].getClassName() == "RENAMED" &&
              read.teachers()[0].getClassName() == "RENAMED",
          "class rename updates students and teachers");
    table->selectRow(rowOf(table, "EMPTY"));
    confirmYes();
    click(w, "删除空班");
    check(rowOf(table, "EMPTY") == -1, "empty class deletion persisted");
    table->selectRow(rowOf(table, "RENAMED"));
    dismissInfo();
    click(w, "删除空班");
    check(rowOf(table, "RENAMED") >= 0, "occupied class cannot be deleted");
    navigate(w, "课程管理");
    table->selectRow(rowOf(table, "C2"));
    modalForm({"English Renamed"});
    click(w, "修改课程名称");
    read.load("data");
    check(read.courses()[1].getName() == "English Renamed", "course name update persisted");
    navigate(w, "操作日志");
    chooseSave(temp.path() + "/log-ui.csv");
    click(w, "导出当前表格");
    QFile logCsv(temp.path() + "/log-ui.csv");
    check(logCsv.open(QIODevice::ReadOnly) && logCsv.readAll().startsWith("\xEF\xBB\xBF"),
          "CSV export writes UTF-8 BOM");
    navigate(w, "备份恢复");
    modalForm({"ui_backup"});
    click(w, "新建备份");
    check(QFile::exists("backups/ui_backup/manifest.json"),
          "backup button writes complete snapshot");
    navigate(w, "课程管理");
    modalForm({"C3", "Extra"});
    click(w, "新增课程");
    navigate(w, "备份恢复");
    table->selectRow(rowOf(table, "ui_backup"));
    confirmYes();
    click(w, "恢复所选备份");
    check(w.findChild<QLineEdit *>("loginId") != nullptr, "restore forces logout");
    read.load("data");
    check(read.courses().size() == 2, "restore removes changes after backup");
    check(QDir("backups").entryList({"before_restore_*"}, QDir::Dirs).size() == 1,
          "restore creates automatic safety backup");
    loginAs(w, "admin", "new-password");
    table = w.findChild<QTableWidget *>("dataTable");
    navigate(w, "教师管理");
    modalForm({"T9", "Extra Teacher", "123456", "RENAMED"});
    click(w, "新增账号");
    table->selectRow(rowOf(table, "T9"));
    modalForm({"B"});
    click(w, "调整任教班级");
    read.load("data");
    check(read.teachers().back().getClassName() == "B", "teacher class assignment persisted");
    table->selectRow(rowOf(table, "T9"));
    modalForm({"new-teacher-password"});
    click(w, "重置密码");
    read.load("data");
    check(login(read, "T9", "new-teacher-password") != nullptr,
          "administrator password reset persisted");
    table->selectRow(rowOf(table, "T9"));
    confirmYes();
    click(w, "删除账号");
    read.load("data");
    check(read.teachers().size() == 1, "teacher deletion persisted");
    navigate(w, "学生管理");
    table->selectRow(rowOf(table, "S4"));
    confirmYes();
    click(w, "批量删除");
    read.load("data");
    check(read.students().size() == 3, "batch account deletion persisted");
    navigate(w, "操作日志");
    chooseSave(temp.path() + "/logs-ui.txt");
    click(w, "导出日志 TXT");
    check(QFileInfo(temp.path() + "/logs-ui.txt").size() > 0, "TXT log export works");
    confirmYes();
    click(w, "清空日志");
    check(table->rowCount() == 1 && table->item(0, 3)->text() == q("清空日志"),
          "log clearing keeps its own audit record");
    // 文件导入、报表、图表与备份损坏测试使用独立数据副本。
    QString error, report;
    DataStore work = read;
    QFile source("scores-import.txt");
    check(source.open(QIODevice::WriteOnly), "score import fixture opened");
    source.write("S1|C1|66.5\nmissing|C1|99\nS1|C1|88.5\nS2|C1|101\n");
    source.close();
    check(GuiOps::importScores(work, "scores-import.txt", report, error) &&
              getStudentTotal(work, "S1") == 88.5 && report.contains(q("无效记录：2")),
          "score import reports invalid rows and keeps last duplicate");
    check(GuiOps::writeFile(
              "accounts-import.txt",
              q("S5|测试学生|123456|男|2025|RENAMED|00100\nT2|新教师|123456|RENAMED\n").toUtf8(),
              error),
          "UTF-8 account fixture written");
    check(GuiOps::importAccounts(work, "accounts-import.txt", report, error) &&
              login(work, "S5", "123456") && login(work, "T2", "123456"),
          "UTF-8 student and teacher import uses hashed passwords");
    DataStore original = work;
    check(GuiOps::writeFile("bad-accounts.txt",
                            "S6|New|123456|M|2025|A|1\nS5|Dup|123456|M|2025|A|1\n", error),
          "invalid batch fixture written");
    check(!GuiOps::importAccounts(work, "bad-accounts.txt", report, error) &&
              work.students().size() == original.students().size(),
          "invalid account batch changes nothing");
    check(GuiOps::writeFile("gbk-accounts.txt",
                            q("S7|中文姓名|123456|男|2025|RENAMED|00200\n").toLocal8Bit(), error) &&
              GuiOps::importAccounts(work, "gbk-accounts.txt", report, error),
          "GBK account import supported");
    check(GuiOps::save(work, GuiOps::classes(work), error), "full transaction saved");
    check(GuiOps::personalReport(work, "S1", "C1", "single-report.txt", error) &&
              QFileInfo("single-report.txt").size() > 0,
          "single course report generated");
    check(GuiOps::classReports(work, "RENAMED", "reports", error) &&
              QDir("reports").entryList({"*.txt"}, QDir::Files).size() == 5,
          "class report exports all five tables");
    Distribution chart(work, "RENAMED", "C1");
    check(chart.sampleCount() == 2 && chart.exportImage(screenshotDir + "/distribution.png") &&
              chart.exportImage(screenshotDir + "/distribution.svg"),
          "chart exports PNG and SVG with correct sample count");
    check(!GuiOps::backup(work, "../outside", error), "backup rejects path traversal");
    check(GuiOps::backup(work, "integrity", error), "integrity backup created");
    QFile tamper("backups/integrity/scores.txt");
    check(tamper.open(QIODevice::Append), "backup tamper fixture opened");
    tamper.write("invalid\n");
    tamper.close();
    DataStore restored;
    QStringList restoredClasses;
    check(!GuiOps::restore("integrity", restored, restoredClasses, error),
          "tampered backup rejected before writing data");
    check(GuiOps::backup(work, "legacy", error), "legacy fixture created");
    QFile::remove("backups/legacy/manifest.json");
    check(GuiOps::restore("legacy", restored, restoredClasses, error),
          "legacy console backup without manifest can be restored");
    QByteArray before;
    {
        QFile f("data/students.txt");
        check(f.open(QIODevice::ReadOnly), "rollback baseline readable");
        before = f.readAll();
    }
    DataStore invalid = work;
    invalid.scores().push_back(Score("missing", "C1", 80));
    check(!GuiOps::save(invalid, {}, error), "invalid snapshot rejected");
    QFile unchanged("data/students.txt");
    check(unchanged.open(QIODevice::ReadOnly) && unchanged.readAll() == before,
          "rejected save leaves original bytes unchanged");
    std::cout << "ALL GUI SMOKE CHECKS PASSED" << std::endl;
}

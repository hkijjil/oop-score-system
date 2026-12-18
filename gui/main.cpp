// Qt 图形界面：沿用已有业务接口，文件操作集中在 operations.cpp。
#include <QtWidgets>
#include <functional>
#include <set>
#include "modules.h"
#include "ui_mainwindow.h"
#include "operations.h"
#include "distribution.h"

static QString q(const std::string &s) {
    return QString::fromLocal8Bit(s.data(), int(s.size()));
}
static std::string s(const QString &t) {
    return t.toLocal8Bit().toStdString();
}
static QString num(double v) {
    return QString::number(v, 'f', 1);
}
static QString scoreText(double v) {
    return QString::number(v, 'g', 10);
}

class Window : public QMainWindow {
    Ui::MainWindow ui;
    DataStore db;
    std::string account, roleText, className;
    Role role = Role::STUDENT;
    QLabel *heading = nullptr, *summary = nullptr;
    QLineEdit *keyword = nullptr;
    QComboBox *course = nullptr;
    QComboBox *classFilter = nullptr, *rankMode = nullptr;
    QTableWidget *table = nullptr;
    QListWidget *nav = nullptr;
    QHBoxLayout *actions = nullptr;
    QHBoxLayout *extraActions = nullptr;
    QString section;

  public:
    Window() {
        ui.setupUi(this);
        setMinimumSize(980, 660);
        setStyleSheet(QString::fromUtf8(R"(
            QWidget {font-family:'Microsoft YaHei UI';font-size:14px;color:#24324a;}
            QMainWindow,QStackedWidget {background:#f3f6fb;}
            QFrame#card {background:white;border:1px solid #e2e8f2;border-radius:16px;}
            QLabel#brand {font-size:28px;font-weight:700;color:#173f83;}
            QLabel#heading {font-size:25px;font-weight:700;}
            QLabel#muted {color:#6b7b91;}
            QLineEdit,QComboBox,QDoubleSpinBox {background:white;border:1px solid #cfd8e6;border-radius:7px;padding:9px;min-height:22px;}
            QPushButton {background:#2563eb;color:white;border:0;border-radius:7px;padding:10px 18px;min-height:20px;}
            QPushButton:hover {background:#1d4ed8;}
            QPushButton:disabled {background:#a8b8d4;}
            QListWidget {background:#152d50;color:#cbd8ee;border:0;padding:16px;font-size:15px;outline:0;}
            QListWidget::item {padding:15px 12px;border-radius:7px;margin:3px 0;}
            QListWidget::item:selected {background:#2b61aa;color:white;}
            QTableWidget {background:white;alternate-background-color:#f8faff;border:1px solid #e1e7f0;border-radius:8px;gridline-color:#edf1f7;selection-background-color:#dbeafe;selection-color:#153b70;}
            QHeaderView::section {background:#eaf0f8;color:#4d5e78;padding:12px;border:0;font-weight:600;}
            QTableWidget::item {padding:7px;}
            QStatusBar {color:#70819b;background:white;}
        )"));
        if (!db.load("data")) {
            QMessageBox::critical(this, q("数据加载失败"),
                                  q("请从项目目录启动，并检查 data 文件夹。"));
            QTimer::singleShot(0, qApp, &QApplication::quit);
        }
        loginPage();
    }

  private:
    // 页面切换后销毁旧控件，登录用户仅保存编号，数据保存后不会持有失效指针。
    void clearPages() {
        while (ui.pages->count()) {
            QWidget *w = ui.pages->widget(0);
            ui.pages->removeWidget(w);
            w->deleteLater();
        }
    }
    QPushButton *button(const std::string &text, QBoxLayout *layout, std::function<void()> fn) {
        auto b = new QPushButton(q(text));
        layout->addWidget(b);
        connect(b, &QPushButton::clicked, this, fn);
        return b;
    }
    void info(const QString &text) { QMessageBox::information(this, q("提示"), text); }
    void loginPage() {
        clearPages();
        account.clear();
        auto page = new QWidget;
        auto outer = new QHBoxLayout(page);
        outer->addStretch();
        auto card = new QFrame;
        card->setObjectName("card");
        card->setFixedWidth(440);
        auto box = new QVBoxLayout(card);
        box->setContentsMargins(40, 42, 40, 42);
        box->setSpacing(18);
        auto title = new QLabel(q("学生成绩管理系统"));
        title->setObjectName("brand");
        box->addWidget(title);
        auto sub = new QLabel(q("第 9 组  /  面向对象程序设计课程实践"));
        sub->setObjectName("muted");
        box->addWidget(sub);
        box->addSpacing(16);
        box->addWidget(new QLabel(q("账号")));
        auto id = new QLineEdit;
        id->setObjectName("loginId");
        id->setPlaceholderText(q("请输入学号、工号或管理员账号"));
        box->addWidget(id);
        box->addWidget(new QLabel(q("密码")));
        auto pwd = new QLineEdit;
        pwd->setObjectName("loginPassword");
        pwd->setEchoMode(QLineEdit::Password);
        box->addWidget(pwd);
        auto error = new QLabel;
        error->setStyleSheet("color:#dc2626;");
        error->setWordWrap(true);
        box->addWidget(error);
        auto enter = button("登录系统", box, [=] {
            if (id->text().trimmed().isEmpty() || pwd->text().isEmpty()) {
                error->setText(q("请填写账号和密码。"));
                return;
            }
            User *u = login(db, s(id->text().trimmed()), s(pwd->text()));
            if (!u) {
                error->setText(q("账号或密码错误，或账号已停用。"));
                pwd->clear();
                return;
            }
            account = u->getId();
            role = u->getRole();
            roleText = u->roleName();
            className.clear();
            if (role == Role::STUDENT)
                className = dynamic_cast<Student *>(u)->getClassName();
            if (role == Role::TEACHER)
                className = dynamic_cast<Teacher *>(u)->getClassName();
            logAction(account, roleText, "登录", "Qt界面");
            shell(q(u->getName()));
        });
        enter->setObjectName("loginButton");
        connect(pwd, &QLineEdit::returnPressed, enter, &QPushButton::click);
        connect(id, &QLineEdit::returnPressed, pwd, qOverload<>(&QLineEdit::setFocus));
        auto hint = new QLabel(q("系统根据账号自动识别学生、教师或管理员身份"));
        hint->setObjectName("muted");
        hint->setWordWrap(true);
        box->addWidget(hint);
        auto col = new QVBoxLayout;
        col->addStretch();
        col->addWidget(card);
        col->addStretch();
        outer->addLayout(col);
        outer->addStretch();
        ui.pages->addWidget(page);
        id->setFocus();
        statusBar()->showMessage(q("Qt Widgets · 本地数据管理"));
    }
    void shell(const QString &name) {
        clearPages();
        auto page = new QWidget;
        auto row = new QHBoxLayout(page);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(0);
        nav = new QListWidget;
        nav->setFixedWidth(210);
        nav->setObjectName("navigation");
        QStringList items;
        if (role == Role::STUDENT)
            items = {q("我的成绩"), q("班级排名"),     q("个人信息"),
                     q("修改密码"), q("我的登录记录"), q("报表导出")};
        else if (role == Role::TEACHER)
            items = {q("班级成绩"), q("学生资料"),   q("班级排名"), q("成绩统计"),
                     q("修改密码"), q("不及格预警"), q("分数分布"), q("报表导出")};
        else
            items = {q("成绩管理"), q("学生管理"),   q("教师管理"), q("课程管理"), q("班级排名"),
                     q("成绩统计"), q("操作日志"),   q("修改密码"), q("班级管理"), q("账号总览"),
                     q("分数分布"), q("不及格预警"), q("报表导出"), q("备份恢复")};
        nav->addItems(items);
        row->addWidget(nav);
        auto content = new QWidget;
        auto box = new QVBoxLayout(content);
        box->setContentsMargins(30, 26, 30, 24);
        box->setSpacing(18);
        auto top = new QHBoxLayout;
        auto brand = new QLabel(q("教务工作台"));
        brand->setObjectName("brand");
        top->addWidget(brand);
        top->addStretch();
        top->addWidget(new QLabel(name + "  /  " + q(roleText)));
        button("退出登录", top, [this] {
            logAction(account, roleText, "退出登录", "Qt界面");
            loginPage();
        });
        box->addLayout(top);
        heading = new QLabel;
        heading->setObjectName("heading");
        box->addWidget(heading);
        summary = new QLabel;
        summary->setWordWrap(true);
        summary->setObjectName("muted");
        box->addWidget(summary);
        auto filters = new QHBoxLayout;
        keyword = new QLineEdit;
        keyword->setObjectName("search");
        keyword->setPlaceholderText(q("搜索学号、姓名、班级或课程"));
        filters->addWidget(keyword);
        classFilter = new QComboBox;
        classFilter->setObjectName("classFilter");
        classFilter->setMinimumWidth(110);
        filters->addWidget(classFilter);
        rankMode = new QComboBox;
        rankMode->setObjectName("rankMode");
        rankMode->addItems({q("总分排名"), q("平均分排名"), q("单科排名")});
        filters->addWidget(rankMode);
        course = new QComboBox;
        course->setObjectName("courseFilter");
        course->setMinimumWidth(160);
        filters->addWidget(course);
        button("刷新", filters, [this] { refresh(); });
        box->addLayout(filters);
        actions = new QHBoxLayout;
        box->addLayout(actions);
        extraActions = new QHBoxLayout;
        box->addLayout(extraActions);
        table = new QTableWidget;
        table->setObjectName("dataTable");
        table->setAlternatingRowColors(true);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        table->verticalHeader()->hide();
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setSortingEnabled(true);
        box->addWidget(table, 1);
        row->addWidget(content, 1);
        ui.pages->addWidget(page);
        connect(nav, &QListWidget::currentTextChanged, this, [this](const QString &t) {
            section = t;
            QSignalBlocker blocked(keyword);
            keyword->clear();
            setActions();
            if (section != q("修改密码"))
                logAction(account, roleText, "查询页面", s(section));
            refresh();
        });
        connect(keyword, &QLineEdit::textChanged, this, [this] { refresh(); });
        connect(course, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
        connect(classFilter, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
        connect(rankMode, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
        nav->setCurrentRow(0);
    }
    bool allowed(const std::string &id) const {
        for (const auto &st : db.students())
            if (st.getId() == id)
                return role == Role::ADMIN ||
                       (role == Role::STUDENT ? id == account : st.getClassName() == className);
        return false;
    }
    QString selected(int col = 0) {
        int row = table->currentRow();
        return row >= 0 && table->item(row, col) ? table->item(row, col)->text() : QString();
    }
    void headers(QStringList names) {
        table->setSortingEnabled(false);
        table->clear();
        table->setRowCount(0);
        table->setColumnCount(names.size());
        table->setHorizontalHeaderLabels(names);
    }
    void addRow(QStringList values, bool warning = false) {
        if (!keyword->text().isEmpty() &&
            !values.join(" ").contains(keyword->text(), Qt::CaseInsensitive))
            return;
        int row = table->rowCount();
        table->insertRow(row);
        const QStringList numeric = {q("成绩"),       q("总分"),     q("平均分"),   q("绩点"),
                                     q("名次"),       q("最高分"),   q("最低分"),   q("及格人数"),
                                     q("不及格人数"), q("及格率 %"), q("单科分数"), q("学生人数"),
                                     q("教师人数"),   q("单科名次")};
        for (int i = 0; i < values.size(); ++i) {
            auto item = new QTableWidgetItem;
            bool ok = false;
            double value = values[i].toDouble(&ok);
            if (ok && numeric.contains(table->horizontalHeaderItem(i)->text()))
                item->setData(Qt::DisplayRole, value);
            else
                item->setText(values[i]);
            if (warning)
                item->setForeground(QColor("#dc2626"));
            table->setItem(row, i, item);
        }
    }
    void updateCourses() {
        QString old = course->currentData().toString();
        QSignalBlocker blocker(course);
        course->clear();
        course->addItem(q("全部课程"), "");
        for (const auto &c : db.courses()) {
            course->addItem(q(c.getName()), q(c.getCode()));
        }
        int index = course->findData(old);
        course->setCurrentIndex(index < 0 ? 0 : index);
    }
    void refresh() {
        QString previous = classFilter->currentData().toString();
        {
            QSignalBlocker blocker(classFilter);
            classFilter->clear();
            classFilter->addItem(q("全部班级"), "");
            for (const auto &cls : GuiOps::classes(db))
                classFilter->addItem(cls, cls);
            int idx = classFilter->findData(previous);
            classFilter->setCurrentIndex(idx < 0 ? 0 : idx);
        }
        QString cls = role == Role::ADMIN ? classFilter->currentData().toString() : q(className);
        updateCourses();
        heading->setText(section);
        QString code = course->currentData().toString();
        bool ranking = section == q("班级排名");
        rankMode->setVisible(ranking);
        if (ranking && rankMode->currentIndex() != 2)
            code.clear();
        course->setVisible(section.contains(q("成绩")) || section == q("分数分布") ||
                           section == q("不及格预警") || section == q("报表导出") ||
                           (ranking && rankMode->currentIndex() == 2));
        classFilter->setVisible(role == Role::ADMIN && section != q("修改密码") &&
                                section != q("操作日志") && section != q("备份恢复") &&
                                section != q("课程管理"));
        auto matchClass = [&](const std::string &id) {
            if (!allowed(id))
                return false;
            for (const auto &st : db.students())
                if (st.getId() == id)
                    return cls.isEmpty() || q(st.getClassName()) == cls;
            return false;
        };
        bool scores = section.contains(q("成绩")) && !section.contains(q("统计"));
        if (scores) {
            headers({q("学号"), q("姓名"), q("班级"), q("课程号"), q("课程"), q("成绩"), q("状态"),
                     q("单科名次")});
            for (const auto &sc : db.scores())
                if (matchClass(sc.getStudentId()) &&
                    (code.isEmpty() || q(sc.getCourseCode()) == code)) {
                    for (const auto &st : db.students())
                        if (st.getId() == sc.getStudentId())
                            addRow({q(st.getId()), q(st.getName()), q(st.getClassName()),
                                    q(sc.getCourseCode()), q(courseNameOf(db, sc.getCourseCode())),
                                    scoreText(sc.getValue()),
                                    q(sc.getValue() < 60 ? "不及格" : "及格"),
                                    QString::number(
                                        getClassRankByCourse(db, st.getId(), sc.getCourseCode()))},
                                   sc.getValue() < 60);
                }
        } else if (section.contains(q("学生")) || section == q("个人信息")) {
            headers({q("学号"), q("姓名"), q("性别"), q("年级"), q("班级"), q("电话"), q("状态")});
            for (const auto &st : db.students())
                if (matchClass(st.getId()))
                    addRow({q(st.getId()), q(st.getName()), q(st.getGender()), q(st.getGrade()),
                            q(st.getClassName()), q(st.getPhone()),
                            q(st.getPassword().find("!off!") == 0 ? "已停用" : "正常")});
        } else if (section == q("教师管理")) {
            headers({q("工号"), q("姓名"), q("班级"), q("状态")});
            for (const auto &t : db.teachers())
                if (cls.isEmpty() || q(t.getClassName()) == cls)
                    addRow({q(t.getId()), q(t.getName()), q(t.getClassName()),
                            q(t.getPassword().find("!off!") == 0 ? "已停用" : "正常")});
        } else if (section == q("课程管理")) {
            headers({q("课程号"), q("课程名称")});
            for (const auto &c : db.courses())
                addRow({q(c.getCode()), q(c.getName())});
        } else if (section == q("班级排名")) {
            headers({q("学号"), q("姓名"), q("班级"), q("名次"), q("总分"), q("平均分"), q("绩点"),
                     q("单科分数")});
            for (const auto &st : db.students())
                if ((cls.isEmpty() || q(st.getClassName()) == cls) &&
                    !getScoresByStudent(db, st.getId()).empty() &&
                    (rankMode->currentIndex() != 2 ||
                     (!code.isEmpty() && getClassRankByCourse(db, st.getId(), s(code)) > 0))) {
                    QString mark = "-";
                    for (const auto &sc : getScoresByStudent(db, st.getId()))
                        if (q(sc.getCourseCode()) == code)
                            mark = scoreText(sc.getValue());
                    int pos = rankMode->currentIndex() == 1 ? getClassRankByAverage(db, st.getId())
                              : rankMode->currentIndex() == 2
                                  ? getClassRankByCourse(db, st.getId(), s(code))
                                  : getClassRankByTotal(db, st.getId());
                    addRow({q(st.getId()), q(st.getName()), q(st.getClassName()),
                            QString::number(pos), num(getStudentTotal(db, st.getId())),
                            num(getStudentAverage(db, st.getId())),
                            num(getStudentGPA(db, st.getId())), mark});
                }
        } else if (section == q("成绩统计") || section == q("分数分布")) {
            headers({q("班级"), q("课程"), q("平均分"), q("最高分"), q("最低分"), q("及格人数"),
                     q("不及格人数"), q("及格率 %")});
            std::set<std::string> classes;
            for (const auto &st : db.students())
                if (cls.isEmpty() || q(st.getClassName()) == cls)
                    classes.insert(st.getClassName());
            for (const auto &cls : classes)
                for (const auto &c : db.courses())
                    if (code.isEmpty() || code == q(c.getCode())) {
                        auto st = calcClassStats(db, cls, c.getCode());
                        if (st.passCount + st.failCount)
                            addRow({q(cls), q(c.getName()), num(st.avg), num(st.max), num(st.min),
                                    QString::number(st.passCount), QString::number(st.failCount),
                                    num(st.passRate)});
                    }
        } else if (section == q("操作日志") || section == q("我的登录记录")) {
            headers({q("时间"), q("账号"), q("角色"), q("操作"), q("详情")});
            QFile file("data/logs.txt");
            if (file.open(QIODevice::ReadOnly))
                for (auto line :
                     QString::fromLocal8Bit(file.readAll()).split('\n', Qt::SkipEmptyParts)) {
                    auto parts = line.trimmed().split('|');
                    if (parts.size() >= 5 &&
                        (role == Role::ADMIN || (parts[1] == q(account) &&
                                                 parts[2] == q(roleText) && parts[3] == q("登录"))))
                        addRow(parts.mid(0, 5));
                }
        } else if (section == q("不及格预警")) {
            headers({q("学号"), q("姓名"), q("班级"), q("课程号"), q("课程"), q("成绩")});
            for (const auto &st : db.students())
                if (matchClass(st.getId()))
                    for (const auto &sc : getScoresByStudent(db, st.getId()))
                        if (sc.getValue() < 60 && (code.isEmpty() || code == q(sc.getCourseCode())))
                            addRow({q(st.getId()), q(st.getName()), q(st.getClassName()),
                                    q(sc.getCourseCode()), q(courseNameOf(db, sc.getCourseCode())),
                                    scoreText(sc.getValue())},
                                   true);
        } else if (section == q("班级管理")) {
            headers({q("班级"), q("学生人数"), q("教师人数")});
            for (const auto &name : GuiOps::classes(db))
                if (cls.isEmpty() || cls == name) {
                    int teachers = 0;
                    for (const auto &t : db.teachers())
                        if (q(t.getClassName()) == name)
                            ++teachers;
                    addRow({name, QString::number(searchStudents(db, s(name), "").size()),
                            QString::number(teachers)});
                }
        } else if (section == q("账号总览")) {
            headers({q("账号"), q("姓名"), q("角色"), q("班级"), q("状态")});
            auto row = [&](const User &u, const QString &name) {
                if (cls.isEmpty() || name == cls)
                    addRow({q(u.getId()), q(u.getName()), q(u.roleName()), name,
                            q(u.getPassword().find("!off!") == 0 ? "已停用" : "正常")});
            };
            for (const auto &st : db.students())
                row(st, q(st.getClassName()));
            for (const auto &t : db.teachers())
                row(t, q(t.getClassName()));
            for (const auto &a : db.admins())
                row(a, "-");
        } else if (section == q("备份恢复")) {
            headers({q("备份名称"), q("时间"), q("完整标记")});
            QDir dir("backups");
            for (const auto &entry :
                 dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
                if (!entry.fileName().startsWith('.'))
                    addRow({entry.fileName(), entry.lastModified().toString("yyyy-MM-dd HH:mm:ss"),
                            q(QFile::exists(entry.filePath() + "/complete.txt") ? "可校验恢复"
                                                                                : "不完整")});
        } else if (section == q("报表导出")) {
            headers({q("学号"), q("姓名"), q("班级"), q("总分"), q("平均分"), q("绩点")});
            for (const auto &st : db.students())
                if (matchClass(st.getId()))
                    addRow({q(st.getId()), q(st.getName()), q(st.getClassName()),
                            num(getStudentTotal(db, st.getId())),
                            num(getStudentAverage(db, st.getId())),
                            num(getStudentGPA(db, st.getId()))});
        } else {
            headers({q("账号"), q("操作说明")});
            addRow({q(account), q("点击“修改密码”，验证旧密码后设置新密码。")});
        }
        table->setSortingEnabled(true);
        if (section == q("班级排名"))
            table->sortItems(3, Qt::AscendingOrder);
        QString text = q("当前显示 ") + QString::number(table->rowCount()) + q(" 条记录");
        if (section == q("班级排名"))
            text += q("    ") + rankMode->currentText() +
                    q(" · 各班独立排名，同分并列；点击表头可切换升降序");
        if (role == Role::STUDENT && section == q("我的成绩"))
            text += q("    总分 ") + num(getStudentTotal(db, account)) + q("  ·  平均 ") +
                    num(getStudentAverage(db, account)) + q("  ·  绩点 ") +
                    num(getStudentGPA(db, account)) + q("  ·  总分排名 ") +
                    QString::number(getClassRankByTotal(db, account)) + q("  ·  平均分排名 ") +
                    QString::number(getClassRankByAverage(db, account));
        if (section == q("不及格预警") && table->rowCount() == 0)
            text += q("    当前范围暂无不及格成绩");
        summary->setText(text);
        statusBar()->showMessage(q("数据目录：") + QDir::currentPath() + "/data");
    }
    // 通用表单统一校验分隔符，避免损坏竖线分隔的数据文件。
    QStringList form(const std::string &title, QStringList labels, QStringList values = {},
                     QSet<int> passwords = {}) {
        QDialog dialog(this);
        dialog.setWindowTitle(q(title));
        auto box = new QVBoxLayout(&dialog);
        auto fields = new QFormLayout;
        QList<QLineEdit *> edits;
        for (int i = 0; i < labels.size(); ++i) {
            auto edit = new QLineEdit(values.value(i));
            if (passwords.contains(i))
                edit->setEchoMode(QLineEdit::Password);
            fields->addRow(labels[i], edit);
            edits << edit;
        }
        box->addLayout(fields);
        auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText(q("确认"));
        buttons->button(QDialogButtonBox::Cancel)->setText(q("取消"));
        box->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            for (auto edit : edits)
                if (edit->text().trimmed().isEmpty() ||
                    edit->text().contains(QRegularExpression("[|\\r\\n]"))) {
                    QMessageBox::warning(&dialog, q("输入有误"),
                                         q("请填完整，内容不能包含竖线或换行。"));
                    return;
                }
            dialog.accept();
        });
        dialog.setMinimumWidth(420);
        if (dialog.exec() != QDialog::Accepted)
            return {};
        QStringList result;
        for (int i = 0; i < edits.size(); ++i)
            result << (passwords.contains(i) ? edits[i]->text() : edits[i]->text().trimmed());
        return result;
    }
    void commit(DataStore &next, bool ok, const std::string &action,
                const std::string &detail = "") {
        if (!ok) {
            info(q("操作失败，请检查编号是否重复、记录是否存在及输入是否合法。"));
            return;
        }
        QString error;
        if (!GuiOps::save(next, GuiOps::classes(next), error)) {
            info(error);
            return;
        }
        db = std::move(next);
        logAction(account, roleText, action, detail);
        refresh();
        info(q("已保存。"));
    }
    void scoreEdit() {
        auto values = form("录入 / 修改成绩", {q("学号"), q("课程号"), q("成绩（0～100）")},
                           {selected(), selected(3), selected(5)});
        if (values.empty())
            return;
        if (!allowed(s(values[0]))) {
            info(q("该学生不存在或不属于你的班级。"));
            return;
        }
        bool ok;
        double value = values[2].toDouble(&ok);
        DataStore next = db;
        bool changed = ok && addScore(next, s(values[0]), s(values[1]), value);
        commit(next, changed, "录入成绩", s(values[0] + " " + values[1]));
    }
    void profileEdit() {
        QString id = selected();
        if (id.isEmpty()) {
            info(q("请先选择学生。"));
            return;
        }
        if (!allowed(s(id)))
            return;
        for (auto st : db.students())
            if (q(st.getId()) == id) {
                QStringList labels = {q("性别"), q("年级"), q("班级"), q("电话")};
                // 编辑前校验本班权限；转班后该生将从教师列表中移出。
                auto values = form(
                    "修改学生资料", labels,
                    {q(st.getGender()), q(st.getGrade()), q(st.getClassName()), q(st.getPhone())});
                if (values.empty())
                    return;
                if (!GuiOps::validCode(values[2])) {
                    info(q("班级名称无效。"));
                    return;
                }
                DataStore next = db;
                for (auto &item : next.students())
                    if (item.getId() == st.getId()) {
                        item.setGender(s(values[0]));
                        item.setGrade(s(values[1]));
                        item.setClassName(s(values[2]));
                        item.setPhone(s(values[3]));
                    }
                commit(next, true, "修改学生资料", st.getId());
                return;
            }
    }
    void accountAdd(bool teacher) {
        QStringList labels = {q("账号"), q("姓名"), q("初始密码"), q("班级")};
        if (!teacher)
            labels << q("性别") << q("年级") << q("电话");
        auto v = form(teacher ? "新增教师" : "新增学生", labels, {}, {2});
        if (v.empty())
            return;
        if (!GuiOps::validCode(v[0]) || v[0] == "0" || !GuiOps::validCode(v[3]) ||
            v[2].startsWith("!off!")) {
            info(q("账号或班级名无效，或密码含保留前缀。"));
            return;
        }
        DataStore next = db;
        bool ok = teacher ? addTeacher(next, Teacher(s(v[0]), s(v[1]), s(v[2]), s(v[3])))
                          : addStudent(next, Student(s(v[0]), s(v[1]), s(v[2]), s(v[4]), s(v[5]),
                                                     s(v[3]), s(v[6])));
        commit(next, ok, teacher ? "新增教师" : "新增学生", s(v[0]));
    }
    void removeSelected() {
        QString id = selected();
        if (id.isEmpty()) {
            info(q("请先选择记录。"));
            return;
        }
        if (QMessageBox::question(this, q("确认删除"),
                                  q("确定删除 ") + id + q("？关联成绩也会删除。")) !=
            QMessageBox::Yes)
            return;
        DataStore next = db;
        bool ok = false;
        if (section == q("学生管理"))
            ok = removeStudent(next, s(id));
        else if (section == q("教师管理"))
            ok = removeTeacher(next, s(id));
        else if (section == q("课程管理"))
            ok = removeCourse(next, s(id));
        else if (allowed(s(id)))
            ok = removeScore(next, s(id), s(selected(3)));
        commit(next, ok, "删除记录", s(id));
    }
    void passwordChange() {
        auto v = form("修改密码", {q("旧密码"), q("新密码"), q("确认新密码")}, {}, {0, 1, 2});
        if (v.empty())
            return;
        if (v[1] != v[2]) {
            info(q("两次新密码不一致。"));
            return;
        }
        if (!login(db, account, s(v[0]))) {
            info(q("旧密码错误。"));
            return;
        }
        DataStore next = db;
        bool changed = resetPassword(next, account, s(v[1]));
        commit(next, changed, "修改密码", "成功");
    }
    void exportTable() {
        QString path = QFileDialog::getSaveFileName(this, q("导出当前表格"), section + ".csv",
                                                    q("CSV 文件 (*.csv)"), nullptr,
                                                    QFileDialog::DontUseNativeDialog);
        if (path.isEmpty())
            return;
        QByteArray bytes("\xEF\xBB\xBF");
        for (int row = -1; row < table->rowCount(); ++row) {
            QStringList fields;
            for (int col = 0; col < table->columnCount(); ++col) {
                QString text = row < 0 ? table->horizontalHeaderItem(col)->text()
                                       : table->item(row, col)->text();
                if (text.startsWith('=') || text.startsWith('+') || text.startsWith('-') ||
                    text.startsWith('@'))
                    text.prepend('\'');
                text.replace('"', "\"\"");
                fields << '"' + text + '"';
            }
            bytes += (fields.join(',') + "\r\n").toUtf8();
        }
        QString error;
        if (!GuiOps::writeFile(path, bytes, error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "导出表格", s(section));
        info(q("表格已导出。"));
    }
    QStringList selectedIds() const {
        QStringList ids;
        for (const auto &index : table->selectionModel()->selectedRows())
            if (table->item(index.row(), 0))
                ids << table->item(index.row(), 0)->text();
        ids.removeDuplicates();
        return ids;
    }
    void importFile(bool accounts) {
        if (role != Role::ADMIN)
            return;
        QString path = QFileDialog::getOpenFileName(
            this, q(accounts ? "批量导入账号（UTF-8 或 GBK）" : "批量导入成绩（UTF-8 或 GBK）"), "",
            q("文本文件 (*.txt *.csv);;所有文件 (*)"), nullptr, QFileDialog::DontUseNativeDialog);
        if (path.isEmpty())
            return;
        DataStore next = db;
        QString report, error;
        bool ok = accounts ? GuiOps::importAccounts(next, path, report, error)
                           : GuiOps::importScores(next, path, report, error);
        if (!ok) {
            info(error);
            return;
        }
        if (QMessageBox::question(
                this, q("确认导入"),
                report + q(accounts ? "\n确认保存这些账号？"
                                    : "\n同一学号、课程的成绩会覆盖旧分数。确认保存？")) !=
            QMessageBox::Yes)
            return;
        commit(next, true, accounts ? "批量导入账号" : "批量导入成绩",
               s(report.section('\n', 0, 0)));
    }
    void batchAccounts(int mode) {
        if (role != Role::ADMIN)
            return;
        auto ids = selectedIds();
        if (ids.empty()) {
            info(q("请先选择学生或教师，按 Ctrl / Shift 可多选。"));
            return;
        }
        if (mode == 0 && QMessageBox::question(this, q("批量删除确认"),
                                               q("删除所选账号和关联成绩：\n") + ids.join(", ")) !=
                             QMessageBox::Yes)
            return;
        DataStore next = db;
        for (const auto &id : ids) {
            User *target = nullptr;
            for (auto &st : next.students())
                if (st.getId() == s(id))
                    target = &st;
            for (auto &t : next.teachers())
                if (t.getId() == s(id))
                    target = &t;
            if (!target) {
                info(q("选择包含非学生／教师账号，整批取消。"));
                return;
            }
            if (mode == 0) {
                if (!removeStudent(next, s(id)))
                    removeTeacher(next, s(id));
            } else {
                std::string pwd = target->getPassword();
                if (pwd.find("!off!") == 0)
                    pwd = pwd.substr(5);
                target->setPassword(mode == 1 ? "!off!" + pwd : pwd);
            }
        }
        commit(next, true,
               mode == 0   ? "批量删除账号"
               : mode == 1 ? "禁用账号"
                           : "启用账号",
               s(ids.join(" ")));
    }
    void teacherClass() {
        if (role != Role::ADMIN)
            return;
        QString id = selected();
        if (id.isEmpty()) {
            info(q("请先选择教师。"));
            return;
        }
        auto v = form("调整任教班级", {q("班级")}, {selected(2)});
        if (v.empty())
            return;
        if (!GuiOps::validCode(v[0])) {
            info(q("班级名称无效。"));
            return;
        }
        DataStore next = db;
        bool found = false;
        for (auto &t : next.teachers())
            if (q(t.getId()) == id) {
                t = Teacher(t.getId(), t.getName(), t.getPassword(), s(v[0]));
                found = true;
            }
        commit(next, found, "调整任教班级", s(id + " " + v[0]));
    }
    void courseRename() {
        if (role != Role::ADMIN)
            return;
        QString id = selected();
        if (id.isEmpty()) {
            info(q("请先选择课程。"));
            return;
        }
        auto v = form("修改课程名称", {q("课程名称")}, {selected(1)});
        if (v.empty())
            return;
        DataStore next = db;
        bool found = false;
        for (auto &c : next.courses())
            if (q(c.getCode()) == id) {
                c = Course(c.getCode(), s(v[0]));
                found = true;
            }
        commit(next, found, "修改课程名称", s(id));
    }
    void classEdit(int mode) {
        if (role != Role::ADMIN)
            return;
        QString name = selected(), to;
        if (mode != 0 && name.isEmpty()) {
            info(q("请先选择班级。"));
            return;
        }
        if (mode < 2) {
            auto v = form(mode == 0 ? "新增班级" : "修改班级名称", {q("班级名称")},
                          mode == 0 ? QStringList{} : QStringList{name});
            if (v.empty())
                return;
            to = v[0];
            if (!GuiOps::validCode(to)) {
                info(q("班级名称无效。"));
                return;
            }
        }
        QStringList names = GuiOps::classes(db);
        DataStore next = db;
        if (mode == 0) {
            if (names.contains(to)) {
                info(q("班级已存在。"));
                return;
            }
            names << to;
        }
        if (mode == 1) {
            if (to == name)
                return;
            if (names.contains(to)) {
                info(q("新班级名称已存在。"));
                return;
            }
            names.removeAll(name);
            names << to;
            for (auto &st : next.students())
                if (q(st.getClassName()) == name)
                    st.setClassName(s(to));
            for (auto &t : next.teachers())
                if (q(t.getClassName()) == name)
                    t = Teacher(t.getId(), t.getName(), t.getPassword(), s(to));
        }
        if (mode == 2) {
            for (const auto &st : db.students())
                if (q(st.getClassName()) == name) {
                    info(q("班内仍有学生，不能删除。"));
                    return;
                }
            for (const auto &t : db.teachers())
                if (q(t.getClassName()) == name) {
                    info(q("班内仍有教师，请先调整任教班级。"));
                    return;
                }
            if (QMessageBox::question(this, q("确认删除空班"), name) != QMessageBox::Yes)
                return;
            names.removeAll(name);
        }
        QString error;
        if (!GuiOps::save(next, names, error)) {
            info(error);
            return;
        }
        db = std::move(next);
        logAction(account, roleText, "班级管理", s(name + " -> " + to));
        refresh();
        info(q("班级已保存。"));
    }
    void logsClear() {
        if (role != Role::ADMIN)
            return;
        if (QMessageBox::question(this, q("确认清空日志"),
                                  q("将清空全部历史操作日志，是否继续？")) != QMessageBox::Yes)
            return;
        QString error;
        if (!GuiOps::writeFile("data/logs.txt", {}, error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "清空日志", "完成");
        refresh();
        info(q("历史日志已清空，本次清空操作已记录。"));
    }
    void logsExport() {
        QString path =
            QFileDialog::getSaveFileName(this, q("导出当前日志"), "logs.txt", q("文本文件 (*.txt)"),
                                         nullptr, QFileDialog::DontUseNativeDialog);
        if (path.isEmpty())
            return;
        QString content;
        for (int row = 0; row < table->rowCount(); ++row) {
            QStringList fields;
            for (int col = 0; col < table->columnCount(); ++col)
                fields << table->item(row, col)->text();
            content += fields.join('|') + '\n';
        }
        QString error;
        if (!GuiOps::writeFile(path, content.toLocal8Bit(), error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "导出日志", s(section));
        info(q("日志已导出（GBK 文本）。"));
    }
    void backupCreate() {
        if (role != Role::ADMIN)
            return;
        auto v = form("新建数据备份", {q("备份名称")},
                      {QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")});
        if (v.empty())
            return;
        QString error;
        if (!GuiOps::backup(db, v[0], error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "备份", s(v[0]));
        refresh();
        info(q("备份完成。"));
    }
    void backupRestore() {
        if (role != Role::ADMIN)
            return;
        QString name = selected();
        if (name.isEmpty()) {
            info(q("请先选择备份。"));
            return;
        }
        DataStore next;
        QStringList names;
        QString error;
        if (!GuiOps::restore(name, next, names, error)) {
            info(error);
            return;
        }
        if (QMessageBox::question(this, q("恢复备份确认"),
                                  q("恢复将覆盖当前业务数据并退出登录。系统会先自动备份当前数据，操"
                                    "作日志会保留。\n备份：") +
                                      name) != QMessageBox::Yes)
            return;
        QString safety =
            "before_restore_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
        if (!GuiOps::backup(db, safety, error) || !GuiOps::save(next, names, error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "恢复备份", s(name + "; safety=" + safety));
        db = std::move(next);
        info(q("恢复完成，请重新登录。\n恢复前的数据保存在：backups/") + safety);
        loginPage();
    }
    void reportPersonal() {
        QString id = role == Role::STUDENT ? q(account) : selected();
        if (id.isEmpty() || !allowed(s(id))) {
            info(q("请先选择有权限查看的学生。"));
            return;
        }
        QString code = course->currentData().toString();
        QString path = QFileDialog::getSaveFileName(
            this, q("导出个人成绩单"),
            "student-" + id + (code.isEmpty() ? "" : "-" + code) + ".txt", q("文本文件 (*.txt)"),
            nullptr, QFileDialog::DontUseNativeDialog);
        if (path.isEmpty())
            return;
        QString error;
        if (!GuiOps::personalReport(db, id, code, path, error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "导出个人成绩单", s(id + " " + code));
        info(q("成绩单已导出（GBK 文本）。"));
    }
    void reportClass() {
        if (role == Role::STUDENT)
            return;
        QString cls = role == Role::TEACHER ? q(className) : classFilter->currentData().toString();
        if (cls.isEmpty()) {
            auto names = GuiOps::classes(db);
            if (names.empty()) {
                info(q("暂无班级。"));
                return;
            }
            bool ok;
            cls = QInputDialog::getItem(this, q("导出班级报表"), q("班级"), names, 0, false, &ok);
            if (!ok)
                return;
        }
        QString directory = QFileDialog::getExistingDirectory(this, q("选择导出目录"), "",
                                                              QFileDialog::ShowDirsOnly |
                                                                  QFileDialog::DontUseNativeDialog);
        if (directory.isEmpty())
            return;
        QStringList existing;
        for (const auto &suffix :
             QStringList{".txt", "-students.txt", "-scores.txt", "-ranks.txt", "-stats.txt"})
            if (QFile::exists(QDir(directory).filePath("class-" + cls + suffix)))
                existing << suffix;
        if (!existing.empty() &&
            QMessageBox::question(this, q("覆盖已有报表"),
                                  q("所选目录已有该班级报表，是否覆盖？")) != QMessageBox::Yes)
            return;
        QString error;
        if (!GuiOps::classReports(db, cls, directory, error)) {
            info(error);
            return;
        }
        logAction(account, roleText, "导出班级成绩单", s(cls));
        info(q("已导出班级汇总、学生信息、全科成绩、各类排名和统计，共 5 个 TXT 文件。"));
    }
    void chartShow() {
        QStringList names = role == Role::ADMIN ? GuiOps::classes(db) : QStringList{q(className)};
        if (names.empty() || db.courses().empty()) {
            info(q("请先添加班级和课程。"));
            return;
        }
        QDialog dialog(this);
        dialog.setWindowTitle(q("分数分布图"));
        auto layout = new QVBoxLayout(&dialog);
        auto filters = new QHBoxLayout;
        auto cls = new QComboBox;
        cls->addItems(names);
        QString current = classFilter->currentData().toString();
        if (names.contains(current))
            cls->setCurrentText(current);
        auto subject = new QComboBox;
        for (const auto &c : db.courses())
            subject->addItem(q(c.getName()), q(c.getCode()));
        int index = subject->findData(course->currentData());
        if (index >= 0)
            subject->setCurrentIndex(index);
        filters->addWidget(cls);
        filters->addWidget(subject);
        layout->addLayout(filters);
        Distribution *chart = nullptr;
        auto redraw = [&] {
            if (chart) {
                layout->removeWidget(chart);
                delete chart;
            }
            chart = new Distribution(db, cls->currentText(), subject->currentData().toString());
            layout->insertWidget(1, chart, 1);
        };
        redraw();
        auto buttons = new QHBoxLayout;
        button("保存 PNG / SVG", buttons, [&] {
            if (!chart->sampleCount()) {
                info(q("当前范围暂无成绩，不能导出图表。"));
                return;
            }
            QString selectedFilter;
            QString path =
                QFileDialog::getSaveFileName(&dialog, q("保存图表"), "distribution.png",
                                             q("PNG 图片 (*.png);;SVG 矢量图 (*.svg)"),
                                             &selectedFilter, QFileDialog::DontUseNativeDialog);
            if (path.isEmpty())
                return;
            if (!path.endsWith(".png", Qt::CaseInsensitive) &&
                !path.endsWith(".svg", Qt::CaseInsensitive))
                path += selectedFilter.contains("svg") ? ".svg" : ".png";
            if (chart->exportImage(path)) {
                logAction(account, roleText, "导出分布图",
                          s(cls->currentText() + " " + subject->currentData().toString()));
                info(q("图表已保存。"));
            } else
                info(q("图表保存失败。"));
        });
        button("关闭", buttons, [&] { dialog.accept(); });
        layout->addLayout(buttons);
        connect(cls, &QComboBox::currentIndexChanged, &dialog, [&] { redraw(); });
        connect(subject, &QComboBox::currentIndexChanged, &dialog, [&] { redraw(); });
        dialog.resize(930, 600);
        dialog.exec();
    }
    void setActions() {
        for (auto layout : {actions, extraActions})
            while (auto item = layout->takeAt(0)) {
                if (item->widget())
                    item->widget()->deleteLater();
                delete item;
            }
        if (section == q("修改密码")) {
            button("修改密码", actions, [this] { passwordChange(); });
        }
        if (role != Role::STUDENT && (section == q("成绩管理") || section == q("班级成绩"))) {
            button("录入 / 修改成绩", actions, [this] { scoreEdit(); });
            if (role == Role::ADMIN)
                button("删除成绩", actions, [this] { removeSelected(); });
        }
        if (section == q("学生资料") || section == q("学生管理"))
            button("修改资料", actions, [this] { profileEdit(); });
        if (role == Role::ADMIN) {
            if (section == q("学生管理") || section == q("教师管理")) {
                button("新增账号", actions, [this] { accountAdd(section == q("教师管理")); });
                button("删除账号", actions, [this] { removeSelected(); });
                button("重置密码", actions, [this] {
                    QString id = selected();
                    if (id.isEmpty()) {
                        info(q("请先选择账号。"));
                        return;
                    }
                    auto v = form("重置密码", {q("新密码")}, {}, {0});
                    if (v.empty())
                        return;
                    DataStore next = db;
                    bool ok = resetPassword(next, s(id), s(v[0]));
                    commit(next, ok, "重置密码", s(id));
                });
            }
            if (section == q("课程管理")) {
                button("新增课程", actions, [this] {
                    auto v = form("新增课程", {q("课程号"), q("课程名称")});
                    if (v.empty())
                        return;
                    if (!GuiOps::validCode(v[0]) || v[0] == "0" || v[0] == "all") {
                        info(q("课程号无效。"));
                        return;
                    }
                    DataStore next = db;
                    bool ok = addCourse(next, Course(s(v[0]), s(v[1])));
                    commit(next, ok, "新增课程", s(v[0]));
                });
                button("修改课程名称", actions, [this] { courseRename(); });
                button("删除课程", actions, [this] { removeSelected(); });
            }
            if (section == q("成绩管理"))
                button("批量导入成绩", extraActions, [this] { importFile(false); });
            if (section == q("学生管理") || section == q("教师管理")) {
                button("批量导入账号", extraActions, [this] { importFile(true); });
                button("批量删除", extraActions, [this] { batchAccounts(0); });
                button("禁用所选", extraActions, [this] { batchAccounts(1); });
                button("启用所选", extraActions, [this] { batchAccounts(2); });
                if (section == q("教师管理"))
                    button("调整任教班级", extraActions, [this] { teacherClass(); });
            }
            if (section == q("班级管理")) {
                button("新增班级", actions, [this] { classEdit(0); });
                button("修改班级名称", actions, [this] { classEdit(1); });
                button("删除空班", actions, [this] { classEdit(2); });
            }
            if (section == q("账号总览"))
                button("重置密码", actions, [this] {
                    QString id = selected();
                    if (id.isEmpty()) {
                        info(q("请先选择账号。"));
                        return;
                    }
                    auto v = form("重置密码", {q("新密码")}, {}, {0});
                    if (v.empty())
                        return;
                    DataStore next = db;
                    bool ok = resetPassword(next, s(id), s(v[0]));
                    commit(next, ok, "重置密码", s(id));
                });
            if (section == q("操作日志"))
                button("清空日志", actions, [this] { logsClear(); });
            if (section == q("备份恢复")) {
                button("新建备份", actions, [this] { backupCreate(); });
                button("恢复所选备份", actions, [this] { backupRestore(); });
            }
        }
        if (section == q("操作日志") || section == q("我的登录记录"))
            button("导出日志 TXT", actions, [this] { logsExport(); });
        if (section == q("分数分布") || section == q("成绩统计"))
            button("查看饼图和柱状图", actions, [this] { chartShow(); });
        if (section == q("报表导出")) {
            button("导出个人 / 单科成绩单", actions, [this] { reportPersonal(); });
            if (role != Role::STUDENT)
                button("导出班级完整报表", actions, [this] { reportClass(); });
        }
        actions->addStretch();
        if (section != q("修改密码"))
            button("导出当前表格", actions, [this] { exportTable(); });
        extraActions->addStretch();
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("ScoreSystem");
    // 支持从项目目录或 bin/qt 中双击启动，不修改其他进程的工作目录。
    if (!QFile::exists("data/students.txt")) {
        QDir dir(QCoreApplication::applicationDirPath());
        for (int i = 0; i < 4; ++i) {
            if (dir.exists("data/students.txt")) {
                QDir::setCurrent(dir.absolutePath());
                break;
            }
            dir.cdUp();
        }
    }
    Window window;
    window.show();
    return app.exec();
}

// Qt 核心界面：沿用已有业务接口，避免在界面层另造一份数据。
#include <QtWidgets>
#include <functional>
#include <set>
#include "modules.h"
#include "ui_mainwindow.h"

static QString q(const std::string& s) { return QString::fromLocal8Bit(s.data(),int(s.size())); }
static std::string s(const QString& t) { return t.toLocal8Bit().toStdString(); }
static QString num(double v) { return QString::number(v,'f',1); }

class Window : public QMainWindow {
    Ui::MainWindow ui;
    DataStore db;
    std::string account, roleText, className;
    Role role=Role::STUDENT;
    QLabel *heading=nullptr, *summary=nullptr;
    QLineEdit *keyword=nullptr;
    QComboBox *course=nullptr;
    QTableWidget *table=nullptr;
    QListWidget *nav=nullptr;
    QHBoxLayout *actions=nullptr;
    QString section;
public:
    Window() {
        ui.setupUi(this);
        setMinimumSize(980,660);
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
            QMessageBox::critical(this,q("数据加载失败"),q("请从项目目录启动，并检查 data 文件夹。"));
            QTimer::singleShot(0,qApp,&QApplication::quit);
        }
        loginPage();
    }
private:
    // 页面切换后销毁旧控件，登录用户仅保存编号，数据保存后不会持有失效指针。
    void clearPages() {
        while(ui.pages->count()) { QWidget* w=ui.pages->widget(0); ui.pages->removeWidget(w); w->deleteLater(); }
    }
    QPushButton* button(const std::string& text,QBoxLayout* layout,std::function<void()> fn) {
        auto b=new QPushButton(q(text)); layout->addWidget(b); connect(b,&QPushButton::clicked,this,fn); return b;
    }
    void info(const QString& text) { QMessageBox::information(this,q("提示"),text); }
    void loginPage() {
        clearPages(); account.clear();
        auto page=new QWidget; auto outer=new QHBoxLayout(page); outer->addStretch();
        auto card=new QFrame; card->setObjectName("card"); card->setFixedWidth(440);
        auto box=new QVBoxLayout(card); box->setContentsMargins(40,42,40,42); box->setSpacing(18);
        auto title=new QLabel(q("学生成绩管理系统")); title->setObjectName("brand"); box->addWidget(title);
        auto sub=new QLabel(q("第 9 组  /  面向对象程序设计课程实践")); sub->setObjectName("muted"); box->addWidget(sub); box->addSpacing(16);
        box->addWidget(new QLabel(q("账号"))); auto id=new QLineEdit; id->setObjectName("loginId"); id->setPlaceholderText(q("请输入学号、工号或管理员账号")); box->addWidget(id);
        box->addWidget(new QLabel(q("密码"))); auto pwd=new QLineEdit; pwd->setObjectName("loginPassword"); pwd->setEchoMode(QLineEdit::Password); box->addWidget(pwd);
        auto error=new QLabel; error->setStyleSheet("color:#dc2626;"); error->setWordWrap(true); box->addWidget(error);
        auto enter=button("登录系统",box,[=] {
            if(id->text().trimmed().isEmpty()||pwd->text().isEmpty()) { error->setText(q("请填写账号和密码。")); return; }
            User* u=login(db,s(id->text().trimmed()),s(pwd->text()));
            if(!u) { error->setText(q("账号或密码错误，或账号已停用。")); pwd->clear(); return; }
            account=u->getId(); role=u->getRole(); roleText=u->roleName(); className.clear();
            if(role==Role::STUDENT) className=dynamic_cast<Student*>(u)->getClassName();
            if(role==Role::TEACHER) className=dynamic_cast<Teacher*>(u)->getClassName();
            logAction(account,roleText,"登录","Qt界面"); shell(q(u->getName()));
        }); enter->setObjectName("loginButton");
        connect(pwd,&QLineEdit::returnPressed,enter,&QPushButton::click);
        connect(id,&QLineEdit::returnPressed,pwd,qOverload<>(&QLineEdit::setFocus));
        auto hint=new QLabel(q("系统根据账号自动识别学生、教师或管理员身份")); hint->setObjectName("muted"); hint->setWordWrap(true); box->addWidget(hint);
        auto col=new QVBoxLayout; col->addStretch(); col->addWidget(card); col->addStretch(); outer->addLayout(col); outer->addStretch(); ui.pages->addWidget(page); id->setFocus();
        statusBar()->showMessage(q("Qt Widgets · 本地数据管理"));
    }
    void shell(const QString& name) {
        clearPages(); auto page=new QWidget; auto row=new QHBoxLayout(page); row->setContentsMargins(0,0,0,0); row->setSpacing(0);
        nav=new QListWidget; nav->setFixedWidth(210); nav->setObjectName("navigation");
        QStringList items;
        if(role==Role::STUDENT) items={q("我的成绩"),q("班级排名"),q("个人信息"),q("修改密码")};
        else if(role==Role::TEACHER) items={q("班级成绩"),q("学生资料"),q("班级排名"),q("成绩统计"),q("修改密码")};
        else items={q("成绩管理"),q("学生管理"),q("教师管理"),q("课程管理"),q("班级排名"),q("成绩统计"),q("操作日志"),q("修改密码")};
        nav->addItems(items); row->addWidget(nav);
        auto content=new QWidget; auto box=new QVBoxLayout(content); box->setContentsMargins(30,26,30,24); box->setSpacing(18);
        auto top=new QHBoxLayout; auto brand=new QLabel(q("教务工作台")); brand->setObjectName("brand"); top->addWidget(brand); top->addStretch(); top->addWidget(new QLabel(name+"  /  "+q(roleText)));
        button("退出登录",top,[this]{logAction(account,roleText,"退出登录","Qt界面"); loginPage();}); box->addLayout(top);
        heading=new QLabel; heading->setObjectName("heading"); box->addWidget(heading);
        summary=new QLabel; summary->setWordWrap(true); summary->setObjectName("muted"); box->addWidget(summary);
        auto filters=new QHBoxLayout; keyword=new QLineEdit; keyword->setObjectName("search"); keyword->setPlaceholderText(q("搜索学号、姓名、班级或课程")); filters->addWidget(keyword);
        course=new QComboBox; course->setMinimumWidth(180); filters->addWidget(course); button("刷新",filters,[this]{refresh();}); box->addLayout(filters);
        actions=new QHBoxLayout; box->addLayout(actions);
        table=new QTableWidget; table->setObjectName("dataTable"); table->setAlternatingRowColors(true); table->setEditTriggers(QAbstractItemView::NoEditTriggers); table->setSelectionBehavior(QAbstractItemView::SelectRows); table->setSelectionMode(QAbstractItemView::SingleSelection); table->verticalHeader()->hide(); table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->setSortingEnabled(true); box->addWidget(table,1);
        row->addWidget(content,1); ui.pages->addWidget(page);
        connect(nav,&QListWidget::currentTextChanged,this,[this](const QString& t){section=t; keyword->clear(); setActions(); refresh();});
        connect(keyword,&QLineEdit::textChanged,this,[this]{refresh();}); connect(course,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        nav->setCurrentRow(0);
    }
    bool allowed(const std::string& id) const {
        for(const auto& st:db.students()) if(st.getId()==id) return role==Role::ADMIN || (role==Role::STUDENT ? id==account : st.getClassName()==className);
        return false;
    }
    QString selected(int col=0) { int row=table->currentRow(); return row>=0&&table->item(row,col)?table->item(row,col)->text():QString(); }
    void headers(QStringList names) { table->setSortingEnabled(false); table->clear(); table->setRowCount(0); table->setColumnCount(names.size()); table->setHorizontalHeaderLabels(names); }
    void addRow(QStringList values,bool warning=false) {
        if(!keyword->text().isEmpty() && !values.join(" ").contains(keyword->text(),Qt::CaseInsensitive)) return;
        int row=table->rowCount(); table->insertRow(row);
        const QStringList numeric={q("成绩"),q("总分"),q("平均分"),q("绩点"),q("名次"),q("最高分"),q("最低分"),q("及格人数"),q("不及格人数"),q("及格率 %")};
        for(int i=0;i<values.size();++i) { auto item=new QTableWidgetItem; bool ok=false; double value=values[i].toDouble(&ok); if(ok&&numeric.contains(table->horizontalHeaderItem(i)->text())) item->setData(Qt::DisplayRole,value); else item->setText(values[i]); if(warning)item->setForeground(QColor("#dc2626")); table->setItem(row,i,item); }
    }
    void updateCourses() {
        QString old=course->currentData().toString(); QSignalBlocker blocker(course); course->clear(); course->addItem(q("全部课程"),"");
        for(const auto& c:db.courses()) { course->addItem(q(c.getName()),q(c.getCode())); }
        int index=course->findData(old); course->setCurrentIndex(index<0?0:index);
    }
    void refresh() {
        updateCourses(); heading->setText(section); QString code=course->currentData().toString();
        course->setVisible(section.contains(q("成绩"))||section==q("班级排名"));
        bool scores=section.contains(q("成绩"))&&!section.contains(q("统计"));
        if(scores) {
            headers({q("学号"),q("姓名"),q("班级"),q("课程号"),q("课程"),q("成绩"),q("状态")});
            for(const auto& sc:db.scores()) if(allowed(sc.getStudentId())&&(code.isEmpty()||q(sc.getCourseCode())==code)) {
                for(const auto& st:db.students())if(st.getId()==sc.getStudentId())addRow({q(st.getId()),q(st.getName()),q(st.getClassName()),q(sc.getCourseCode()),q(courseNameOf(db,sc.getCourseCode())),num(sc.getValue()),q(sc.getValue()<60?"不及格":"及格")},sc.getValue()<60);
            }
        } else if(section.contains(q("学生"))||section==q("个人信息")) {
            headers({q("学号"),q("姓名"),q("性别"),q("年级"),q("班级"),q("电话")});
            for(const auto& st:db.students())if(allowed(st.getId()))addRow({q(st.getId()),q(st.getName()),q(st.getGender()),q(st.getGrade()),q(st.getClassName()),q(st.getPhone())});
        } else if(section==q("教师管理")) {
            headers({q("工号"),q("姓名"),q("班级"),q("状态")}); for(const auto& t:db.teachers())addRow({q(t.getId()),q(t.getName()),q(t.getClassName()),q(t.getPassword().find("!off!")==0?"已停用":"正常")});
        } else if(section==q("课程管理")) {
            headers({q("课程号"),q("课程名称")}); for(const auto& c:db.courses())addRow({q(c.getCode()),q(c.getName())});
        } else if(section==q("班级排名")) {
            headers({q("学号"),q("姓名"),q("班级"),q("名次"),q("总分"),q("平均分"),q("绩点")});
            for(const auto& st:db.students())if((role==Role::ADMIN||st.getClassName()==className)&&!getScoresByStudent(db,st.getId()).empty()&&(code.isEmpty()||getClassRankByCourse(db,st.getId(),s(code))>0))addRow({q(st.getId()),q(st.getName()),q(st.getClassName()),QString::number(code.isEmpty()?getClassRankByTotal(db,st.getId()):getClassRankByCourse(db,st.getId(),s(code))),num(getStudentTotal(db,st.getId())),num(getStudentAverage(db,st.getId())),num(getStudentGPA(db,st.getId()))});
        } else if(section==q("成绩统计")) {
            headers({q("班级"),q("课程"),q("平均分"),q("最高分"),q("最低分"),q("及格人数"),q("不及格人数"),q("及格率 %")});
            std::set<std::string> classes; for(const auto& st:db.students())if(role==Role::ADMIN||st.getClassName()==className)classes.insert(st.getClassName());
            for(const auto& cls:classes)for(const auto& c:db.courses())if(code.isEmpty()||code==q(c.getCode())) { auto st=calcClassStats(db,cls,c.getCode()); if(st.passCount+st.failCount)addRow({q(cls),q(c.getName()),num(st.avg),num(st.max),num(st.min),QString::number(st.passCount),QString::number(st.failCount),num(st.passRate)}); }
        } else if(section==q("操作日志")) {
            headers({q("时间"),q("账号"),q("角色"),q("操作"),q("详情")}); QFile file("data/logs.txt"); if(file.open(QIODevice::ReadOnly))for(auto line:QString::fromLocal8Bit(file.readAll()).split('\n',Qt::SkipEmptyParts)) { auto parts=line.trimmed().split('|'); if(parts.size()>=5)addRow(parts.mid(0,5)); }
        } else { headers({q("账号"),q("操作说明")}); addRow({q(account),q("点击“修改密码”，验证旧密码后设置新密码。")}); }
        table->setSortingEnabled(true);
        if(section==q("班级排名"))table->sortItems(3,Qt::AscendingOrder);
        QString text=q("当前显示 ")+QString::number(table->rowCount())+q(" 条记录");
        if(section==q("班级排名"))text+=code.isEmpty()?q("    按同班总分排名，同分并列"):q("    名次按所选课程计算，总分与平均分仍统计全部课程");
        if(role==Role::STUDENT&&section==q("我的成绩"))text+=q("    总分 ")+num(getStudentTotal(db,account))+q("  ·  平均分 ")+num(getStudentAverage(db,account))+q("  ·  总分排名 ")+QString::number(getClassRankByTotal(db,account));
        summary->setText(text); statusBar()->showMessage(q("数据目录：")+QDir::currentPath()+"/data");
    }
    // 通用表单统一校验分隔符，避免损坏竖线分隔的数据文件。
    QStringList form(const std::string& title,QStringList labels,QStringList values={},QSet<int> passwords={}) {
        QDialog dialog(this); dialog.setWindowTitle(q(title)); auto box=new QVBoxLayout(&dialog); auto fields=new QFormLayout; QList<QLineEdit*> edits;
        for(int i=0;i<labels.size();++i) { auto edit=new QLineEdit(values.value(i)); if(passwords.contains(i))edit->setEchoMode(QLineEdit::Password); fields->addRow(labels[i],edit); edits<<edit; }
        box->addLayout(fields); auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel); buttons->button(QDialogButtonBox::Ok)->setText(q("确认")); buttons->button(QDialogButtonBox::Cancel)->setText(q("取消")); box->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{for(auto edit:edits)if(edit->text().trimmed().isEmpty()||edit->text().contains(QRegularExpression("[|\\r\\n]"))) { QMessageBox::warning(&dialog,q("输入有误"),q("请填完整，内容不能包含竖线或换行。")); return; } dialog.accept();});
        dialog.setMinimumWidth(420); if(dialog.exec()!=QDialog::Accepted)return {}; QStringList result; for(int i=0;i<edits.size();++i)result<< (passwords.contains(i)?edits[i]->text():edits[i]->text().trimmed()); return result;
    }
    void commit(DataStore& next,bool ok,const std::string& action,const std::string& detail="") {
        if(!ok) { info(q("操作失败，请检查编号是否重复、记录是否存在及输入是否合法。")); return; }
        if(!next.save("data")) { info(q("保存失败，请检查 data 目录的写入权限。")); return; }
        db=std::move(next); logAction(account,roleText,action,detail); refresh(); info(q("已保存。"));
    }
    void scoreEdit() {
        auto values=form("录入 / 修改成绩",{q("学号"),q("课程号"),q("成绩（0～100）")},{selected(),selected(3),selected(5)}); if(values.empty())return;
        if(!allowed(s(values[0]))) { info(q("该学生不存在或不属于你的班级。")); return; }
        bool ok; double value=values[2].toDouble(&ok); DataStore next=db; bool changed=ok&&addScore(next,s(values[0]),s(values[1]),value); commit(next,changed,"录入成绩",s(values[0]+" "+values[1]));
    }
    void profileEdit() {
        QString id=selected(); if(id.isEmpty()){info(q("请先选择学生。"));return;}
        if(!allowed(s(id)))return;
        for(auto st:db.students())if(q(st.getId())==id) {
            QStringList labels={q("性别"),q("年级"),q("班级"),q("电话")};
            // 教师编辑资料时仍限制在所负责班级内。
            auto values=form("修改学生资料",labels,{q(st.getGender()),q(st.getGrade()),q(st.getClassName()),q(st.getPhone())});if(values.empty())return;
            if(role==Role::TEACHER&&s(values[2])!=className){info(q("教师不能把学生移出所负责班级。"));return;}
            DataStore next=db; for(auto& item:next.students())if(item.getId()==st.getId()){item.setGender(s(values[0]));item.setGrade(s(values[1]));item.setClassName(s(values[2]));item.setPhone(s(values[3]));}
            commit(next,true,"修改学生资料",st.getId());return;
        }
    }
    void accountAdd(bool teacher) {
        QStringList labels={q("账号"),q("姓名"),q("初始密码"),q("班级")};if(!teacher)labels<<q("性别")<<q("年级")<<q("电话");
        auto v=form(teacher?"新增教师":"新增学生",labels,{}, {2});if(v.empty())return;
        if(v[0].contains(QRegularExpression("[\\s\\\\/:*?\"<>]"))){info(q("账号不能包含空格或路径符号。"));return;}
        DataStore next=db; bool ok=teacher?addTeacher(next,Teacher(s(v[0]),s(v[1]),s(v[2]),s(v[3]))):addStudent(next,Student(s(v[0]),s(v[1]),s(v[2]),s(v[4]),s(v[5]),s(v[3]),s(v[6])));commit(next,ok,teacher?"新增教师":"新增学生",s(v[0]));
    }
    void removeSelected() {
        QString id=selected();if(id.isEmpty()){info(q("请先选择记录。"));return;}
        if(QMessageBox::question(this,q("确认删除"),q("确定删除 ")+id+q("？关联成绩也会删除。"))!=QMessageBox::Yes)return;
        DataStore next=db;bool ok=false;
        if(section==q("学生管理"))ok=removeStudent(next,s(id));
        else if(section==q("教师管理"))ok=removeTeacher(next,s(id));
        else if(section==q("课程管理"))ok=removeCourse(next,s(id));
        else if(allowed(s(id)))ok=removeScore(next,s(id),s(selected(3)));
        commit(next,ok,"删除记录",s(id));
    }
    void passwordChange() {
        auto v=form("修改密码",{q("旧密码"),q("新密码"),q("确认新密码")},{},{0,1,2});if(v.empty())return;
        if(v[1]!=v[2]){info(q("两次新密码不一致。"));return;}
        User* u=nullptr;for(auto& st:db.students())if(st.getId()==account)u=&st;for(auto& t:db.teachers())if(t.getId()==account)u=&t;for(auto& a:db.admins())if(a.getId()==account)u=&a;
        if(u&&changePassword(db,*u,s(v[0]),s(v[1]))){logAction(account,roleText,"修改密码","成功");info(q("密码修改成功。"));}else info(q("修改失败，请检查旧密码和写入权限。"));
    }
    void exportTable() {
        QString path=QFileDialog::getSaveFileName(this,q("导出当前表格"),section+".csv",q("CSV 文件 (*.csv)"));if(path.isEmpty())return;
        QFile file(path);if(!file.open(QIODevice::WriteOnly)){info(q("无法写入该文件。"));return;} QByteArray bytes("\xEF\xBB\xBF");
        for(int row=-1;row<table->rowCount();++row){QStringList fields;for(int col=0;col<table->columnCount();++col){QString text=row<0?table->horizontalHeaderItem(col)->text():table->item(row,col)->text();if(text.startsWith('=')||text.startsWith('+')||text.startsWith('-')||text.startsWith('@'))text.prepend('\'');text.replace('"',"\"\"");fields<<'"'+text+'"';}bytes+=(fields.join(',')+"\r\n").toUtf8();}if(file.write(bytes)!=bytes.size()){info(q("导出失败。"));return;}file.close();logAction(account,roleText,"导出表格",s(section));info(q("表格已导出。"));
    }
    void setActions() {
        while(auto item=actions->takeAt(0)){if(item->widget())item->widget()->deleteLater();delete item;}
        if(section==q("修改密码")){button("修改密码",actions,[this]{passwordChange();});}
        if(role!=Role::STUDENT&&(section==q("成绩管理")||section==q("班级成绩"))){button("录入 / 修改成绩",actions,[this]{scoreEdit();});if(role==Role::ADMIN)button("删除成绩",actions,[this]{removeSelected();});}
        if(section==q("学生资料")||section==q("学生管理"))button("修改资料",actions,[this]{profileEdit();});
        if(role==Role::ADMIN) {
            if(section==q("学生管理")||section==q("教师管理")){
                button("新增账号",actions,[this]{accountAdd(section==q("教师管理"));});button("删除账号",actions,[this]{removeSelected();});
                button("重置密码",actions,[this]{QString id=selected();if(id.isEmpty()){info(q("请先选择账号。"));return;}auto v=form("重置密码",{q("新密码")},{},{0});if(v.empty())return;DataStore next=db;bool ok=resetPassword(next,s(id),s(v[0]));commit(next,ok,"重置密码",s(id));});
            }
            if(section==q("课程管理")){button("新增课程",actions,[this]{auto v=form("新增课程",{q("课程号"),q("课程名称")});if(v.empty())return;DataStore next=db;bool ok=addCourse(next,Course(s(v[0]),s(v[1])));commit(next,ok,"新增课程",s(v[0]));});button("删除课程",actions,[this]{removeSelected();});}
        }
        actions->addStretch();if(section!=q("修改密码"))button("导出当前表格",actions,[this]{exportTable();});
    }
};

int main(int argc,char* argv[]) {
    QApplication app(argc,argv); app.setApplicationName("ScoreSystem");
    // 支持从项目目录或 bin/qt 中双击启动，不修改其他进程的工作目录。
    if(!QFile::exists("data/students.txt")) {
        QDir dir(QCoreApplication::applicationDirPath());
        for(int i=0;i<4;++i){if(dir.exists("data/students.txt")){QDir::setCurrent(dir.absolutePath());break;}dir.cdUp();}
    }
    Window window; window.show();return app.exec();
}

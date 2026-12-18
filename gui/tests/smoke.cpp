// 在临时数据目录验证真实窗口操作，绝不写入项目的实际数据。
#define main gui_application_main
#include "../main.cpp"
#undef main
#include <QtTest>
#include <iostream>

static void check(bool ok,const char* message) {
    if(!ok) { std::cerr<<"FAIL: "<<message<<std::endl; std::exit(1); }
    std::cout<<"PASS: "<<message<<std::endl;
}
static QPushButton* findButton(Window& w,const std::string& label) {
    for(auto b:w.findChildren<QPushButton*>())if(b->isVisible()&&b->text()==q(label))return b;
    return nullptr;
}
static void click(Window& w,const std::string& label) {
    QApplication::processEvents();QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    auto b=findButton(w,label);check(b!=nullptr,"button exists");QTest::mouseClick(b,Qt::LeftButton);QApplication::processEvents();QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
}
static void loginAs(Window& w,const QString& id) {
    w.findChild<QLineEdit*>("loginId")->setText(id);w.findChild<QLineEdit*>("loginPassword")->setText("123456");
    QTest::mouseClick(w.findChild<QPushButton*>("loginButton"),Qt::LeftButton);QApplication::processEvents();
}
static void modalForm(QStringList values) {
    QTimer::singleShot(40,[values]{
        auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());check(dialog!=nullptr,"form opened");
        auto edits=dialog->findChildren<QLineEdit*>();check(edits.size()==values.size(),"form field count");
        for(int i=0;i<values.size();++i)edits[i]->setText(values[i]);
        auto buttons=dialog->findChild<QDialogButtonBox*>();QTest::mouseClick(buttons->button(QDialogButtonBox::Ok),Qt::LeftButton);
        QTimer::singleShot(40,[]{auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());if(box)box->accept();});
    });
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);QTemporaryDir temp;check(temp.isValid(),"temporary workspace");
    QString screenshotDir=argc>1?QString::fromLocal8Bit(argv[1]):QDir::currentPath();QDir().mkpath(screenshotDir);
    QDir::setCurrent(temp.path());QDir().mkdir("data");
    DataStore seed;
    seed.students().push_back(Student("S1","Student One","123456","M","2025","A","100"));
    seed.students().push_back(Student("S2","Student Two","123456","F","2025","A","101"));
    seed.students().push_back(Student("S3","Student Three","123456","F","2025","B","102"));
    seed.teachers().push_back(Teacher("T1","Teacher","123456","A"));seed.admins().push_back(Admin("admin","Admin","123456"));
    seed.courses().push_back(Course("C1","Math"));seed.scores().push_back(Score("S1","C1",80));seed.scores().push_back(Score("S2","C1",50));seed.scores().push_back(Score("S3","C1",99));check(seed.save("data"),"seed saved");
    Window w;w.show();QTest::qWait(100);w.grab().save(screenshotDir+"/login.png");
    loginAs(w,"wrong");check(w.findChild<QLineEdit*>("loginId")!=nullptr,"invalid login stays on login page");
    loginAs(w,"S1");auto table=w.findChild<QTableWidget*>("dataTable");check(table&&table->rowCount()==1,"student sees only own scores");check(!findButton(w,"录入 / 修改成绩"),"student has no score editor");w.grab().save(screenshotDir+"/student.png");
    click(w,"退出登录");loginAs(w,"T1");table=w.findChild<QTableWidget*>("dataTable");check(table->rowCount()==2,"teacher sees own class only");
    modalForm({"S3","C1","70"});click(w,"录入 / 修改成绩");DataStore read;read.load("data");check(getStudentTotal(read,"S3")==99,"foreign class write rejected");
    modalForm({"S1","C1","101"});click(w,"录入 / 修改成绩");read.load("data");check(getStudentTotal(read,"S1")==80,"out of range score rejected");
    modalForm({"S1","C1","90.5"});click(w,"录入 / 修改成绩");read.load("data");check(getStudentTotal(read,"S1")==90.5,"score edit persisted");w.grab().save(screenshotDir+"/teacher.png");
    auto nav=w.findChild<QListWidget*>("navigation");nav->setCurrentRow(3);check(table->rowCount()==1,"class statistics rendered");
    click(w,"退出登录");loginAs(w,"admin");table=w.findChild<QTableWidget*>("dataTable");check(table->rowCount()==3,"admin sees all scores");
    nav=w.findChild<QListWidget*>("navigation");nav->setCurrentRow(3);modalForm({"C2","English"});click(w,"新增课程");read.load("data");check(read.courses().size()==2,"course creation persisted");
    nav->setCurrentRow(1);modalForm({"S4","New Student","123456","A","M","2025","103"});click(w,"新增账号");read.load("data");check(login(read,"S4","123456")!=nullptr,"new account login and hashed password");
    nav->setCurrentRow(0);w.grab().save(screenshotDir+"/admin.png");
    w.findChild<QLineEdit*>("search")->setText("S3");check(table->rowCount()==1,"search filters table");
    nav->setCurrentRow(7);modalForm({"123456","new-password","new-password"});click(w,"修改密码");read.load("data");check(login(read,"admin","new-password")!=nullptr&&login(read,"admin","123456")==nullptr,"password change persisted");
    std::cout<<"ALL GUI SMOKE CHECKS PASSED"<<std::endl;
}

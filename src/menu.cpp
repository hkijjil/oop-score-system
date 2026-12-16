// menu.cpp —— 三种角色的菜单
#include "modules.h"

#include <iostream>
#include <fstream>
#include <utility>
#include <algorithm>
#include <set>
#include <windows.h>
#include <iomanip>
#include <sstream>
#include <direct.h>   // _mkdir

using namespace std;

// 整个输入都必须是数字，避免把 89abc 当成 89。
template <typename T>
static bool readNumber(T& value) {
    string token;
    if (!(cin >> token)) return false;
    istringstream input(token);
    return (input >> value) && input.eof();
}

static int readChoice() {
    int choice;
    while (cin) {
        if (readNumber(choice)) return choice;
        if (cin) cout << "请输入菜单编号：";
    }
    return 0;  // 输入结束时退出菜单
}

// 保留一位小数，不影响 cout 的全局格式
static string fmt1(double v) {
    ostringstream oss;
    oss << fixed << setprecision(1) << v;
    return oss.str();
}

// ---------- 学生端 ----------

static void record(const User& user, const string& action, const string& detail) {
    logAction(user.getId(), user.roleName(), action, detail);
}

// Windows 控制台用红色提示，重定向到文件时保留文字标记。
static void warnFail(const string& text) {
    HANDLE handle=GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    bool console=GetConsoleScreenBufferInfo(handle,&info);
    if (console) SetConsoleTextAttribute(handle,FOREGROUND_RED|FOREGROUND_INTENSITY);
    cout << "【不及格预警】" << text << endl;
    if (console) SetConsoleTextAttribute(handle,info.wAttributes);
}

static void showMyScores(const DataStore& db, const Student& stu) {
    vector<Score> list = getScoresByStudent(db, stu.getId());
    if (list.empty()) {
        cout << "暂无成绩记录。" << endl;
        return;
    }
    for (const auto& sc : list) {
        if (sc.getValue()<60) warnFail(courseNameOf(db,sc.getCourseCode()));
        cout << "  " << courseNameOf(db, sc.getCourseCode())
             << "：" << sc.getValue() << " 分，单科第 "
             << getClassRankByCourse(db, stu.getId(), sc.getCourseCode()) << " 名" << endl;
    }
    cout << "  平均绩点 " << getStudentGPA(db, stu.getId()) << endl;
    cout << "  总分 " << getStudentTotal(db, stu.getId())
         << " 分，平均 " << fmt1(getStudentAverage(db, stu.getId())) << " 分" << endl;
}

static void showMyRank(const DataStore& db, const Student& stu) {
    int rank = getClassRankByTotal(db, stu.getId());
    if (rank == 0) {
        cout << "暂无排名数据。" << endl;
        return;
    }
    cout << "你在 " << stu.getClassName() << " 班的总分排名：第 " << rank << " 名" << endl;
    cout << "班级平均分排名：第 " << getClassRankByAverage(db, stu.getId()) << " 名" << endl;
}

bool matches(const User&,const string&);
static void changeMyPassword(DataStore& db, User& u) {
    string oldP, newP, again;
    cout << "旧密码：";
    cin >> oldP;
    if (!matches(u,oldP)) {
        cout << "旧密码不对。" << endl;
        return;
    }
    cout << "新密码：";
    cin >> newP;
    cout << "再输一次：";
    cin >> again;
    if (newP.empty() || newP != again) {
        cout << "两次不一致或为空，未修改。" << endl;
        return;
    }
    if (newP.find('|') != string::npos) {
        cout << "密码不能包含 |。" << endl;
        return;
    }
    if (changePassword(db, u, oldP, newP)) {
        cout << "密码已修改并保存。" << endl;
        record(u, "修改密码", "成功");
    } else {
        cout << "保存失败，密码未修改。" << endl;
    }
}

// 文件名只使用单个编号，防止把目录当作学号或课程号。
static bool validCode(const string& code) {
    return !code.empty() && code != "." && code != ".."
        && code.find_first_of("\\/:*?\"<>|") == string::npos;
}

static void exportPersonal(const DataStore& db, const User& user, const string& id) {
    string code;
    cout << "课程号（0 导出全部）：";
    if (!(cin >> code) || !validCode(id) || !validCode(code)) return;
    _mkdir("exports");
    string path = "exports/student-" + id;
    if (code != "0") path += "-" + code;
    path += ".txt";
    bool ok = code == "0" ? exportStudentReport(db, id, path)
                          : exportStudentCourseReport(db, id, code, path);
    if (ok) {
        cout << "已导出：" << path << endl;
        record(user, "导出个人成绩单", path);
    } else {
        cout << "导出失败，请检查学号、单科成绩或目录。" << endl;
    }
}

static void myLogins(const Student& stu) {
    ifstream in("data/logs.txt");
    string line;
    cout << "本人登录时间\n";
    while (getline(in,line)) {
        istringstream row(line);
        string time,id,role,action,result;
        getline(row,time,'|'); getline(row,id,'|'); getline(row,role,'|');
        getline(row,action,'|'); getline(row,result);
        if (id==stu.getId() && role==stu.roleName() && action=="登录")
            cout << time << "  " << result << endl;
    }
}

void studentMenu(DataStore& db, Student& stu) {
    while (true) {
        cout << "\n---- 学生端 ----" << endl;
        cout << "1. 个人信息" << endl;
        cout << "2. 我的成绩" << endl;
        cout << "3. 班级排名" << endl;
        cout << "4. 修改密码" << endl;
        cout << "5. 导出个人成绩单（全部 / 单科）\n6. 我的登录记录" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice = readChoice();

        if (choice==1 || choice==3) record(stu,choice==1?"查询个人信息":"查询排名",stu.getId());
        switch (choice) {
        case 1: cout << formatStudentProfile(db, stu.getId()); break;
        case 2: record(stu,"查询成绩",stu.getId()); showMyScores(db, stu); break;
        case 3: showMyRank(db, stu); break;
        case 4: changeMyPassword(db, stu); break;
        case 5: exportPersonal(db, stu, stu.getId()); break;
        case 6: record(stu,"查询登录记录",stu.getId()); myLogins(stu); break;
        case 0: return;
        default: cout << "无效选项。" << endl;
        }
    }
}

// ---------- 教师端 ----------

static void showStudentList(const vector<Student>& list) {
    if (list.empty()) {
        cout << "没有匹配的学生。" << endl;
        return;
    }
    cout << "学号\t\t姓名\t性别\t年级\t班级\t电话" << endl;
    for (const auto& s : list) {
        cout << s.getId() << '\t' << s.getName() << '\t'
             << s.getGender() << '\t' << s.getGrade() << '\t'
             << s.getClassName() << '\t' << s.getPhone() << endl;
    }
}

static void showCourses(const DataStore& db) {
    cout << "课程：";
    for (const auto& c : db.courses())
        cout << c.getCode() << "(" << c.getName() << ") ";
    cout << endl;
}

// 列表只显示本班学生，手动输入的学号也要核对。
static bool inMyClass(const DataStore& db, const Teacher& tea, const string& id) {
    for (const auto& s : db.students())
        if (s.getId() == id) return s.getClassName() == tea.getClassName();
    return false;
}

static void teacherStudentManage(DataStore& db, const Teacher& tea) {
    while (true) {
        cout << "\n---- 学生信息管理 ----" << endl;
        cout << "1. 查看本班全部学生" << endl;
        cout << "2. 关键词搜索（学号 / 姓名）" << endl;
        cout << "3. 修改学生信息" << endl;
        cout << "0. 返回" << endl;
        cout << "请选择：";

        int c = readChoice();
        if (c == 0) return;

        if (c==1 || c==2) record(tea,"查询学生信息",tea.getClassName());
        if (c == 1) {
            showStudentList(searchStudents(db, tea.getClassName(), ""));
        } else if (c == 2) {
            string kw;
            cout << "关键词：";
            cin >> kw;
            showStudentList(searchStudents(db, tea.getClassName(), kw));
        } else if (c == 3) {
            string id, field, value;
            cout << "学号：";
            if (!(cin >> id)) return;
            if (!inMyClass(db, tea, id)) {
                cout << "本班没有该学号。" << endl;
                continue;
            }
            cout << "字段（phone / className / grade / gender）：";
            cin >> field;
            cout << "新值：";
            if (!(cin >> value)) return;
            if (editStudentInfo(db, id, field, value)) {
                cout << "修改成功。" << endl;
                record(tea, "修改学生信息", id + " " + field);
            } else
                cout << "修改失败，请检查字段、输入值或数据文件。" << endl;
        }
    }
}

static void teacherScoreEntry(DataStore& db, const Teacher& tea) {
    showStudentList(searchStudents(db, tea.getClassName(), ""));
    showCourses(db);

    string sid, cid;
    double score;
    cout << "\n学号（0 返回）：";
    if (!(cin >> sid) || sid == "0") return;
    if (!inMyClass(db, tea, sid)) {
        cout << "本班没有该学号。" << endl;
        return;
    }
    cout << "课程号：";
    cin >> cid;
    cout << "分数（0-100）：";
    if (!readNumber(score) || !(score >= 0 && score <= 100)) {
        cout << "请输入 0 到 100 之间的数字，成绩未修改。" << endl;
        return;
    }

    if (setScore(db, sid, cid, score)) {
        cout << "成绩已保存。" << endl;
        record(tea, "录入成绩", sid + " " + cid);
    } else
        cout << "录入失败，请检查课程号或数据文件。" << endl;
}

// 排名在降序时计算，升序只改变显示顺序。
static void ranking(ostream& out, const DataStore& db, const string& cls,
                    int mode, const string& code="", bool ascending=false) {
    auto rows = rankByTotal(db, cls);
    if (mode == 2) {
        for (auto& r : rows) r.total = getStudentAverage(db, r.studentId);
    } else if (mode == 3) {
        vector<RankItem> subject;
        for (auto r : rows)
            for (const auto& sc : getScoresByStudent(db, r.studentId))
                if (sc.getCourseCode() == code) {
                    r.total = sc.getValue();
                    subject.push_back(r);
                    break;
                }
        rows.swap(subject);
    }
    sort(rows.begin(), rows.end(), [](const RankItem& x, const RankItem& y) {
        return x.total > y.total;
    });
    size_t first = 0;
    for (size_t i=0; i<rows.size(); ++i) {
        while (rows[first].total > rows[i].total + 1e-9) ++first;
        rows[i].rank = int(first)+1;
    }
    if (ascending) reverse(rows.begin(), rows.end());
    out << "\n名次\t学号\t姓名\t"
        << (mode==1 ? "总分" : mode==2 ? "平均分" : courseNameOf(db,code)) << endl;
    if (rows.empty()) out << "暂无成绩，请核对课程号。" << endl;
    for (const auto& r : rows)
        out << r.rank << '\t' << r.studentId << '\t' << r.name << '\t' << r.total << endl;
}

static void teacherRank(DataStore& db, const Teacher& tea) {
    int mode = 1;
    bool ascending = false;
    string code;
    while (cin) {
        ranking(cout, db, tea.getClassName(), mode, code, ascending);
        cout << "1. 切换升降序  2. 平均分  3. 单科  4. 总分  0. 返回：";
        int n = readChoice();
        if (!n) return;
        if (n == 1) ascending = !ascending;
        if (n == 2 || n == 4) mode = n == 2 ? 2 : 1;
        if (n == 3) {
            showCourses(db);
            cout << "课程号：";
            if (!(cin >> code)) return;
            mode = 3;
        }
    }
}

static void teacherStats(DataStore& db, const Teacher& tea) {
    showCourses(db);
    string cid;
    cout << "课程号（输入 all 看全部）：";
    cin >> cid;

    bool any = false;
    for (const auto& c : db.courses()) {
        if (cid != "all" && c.getCode() != cid) continue;
        ClassStats st = calcClassStats(db, tea.getClassName(), c.getCode());
        cout << "\n" << c.getName() << "：" << endl;
        cout << "  平均 " << fmt1(st.avg) << "  最高 " << st.max
             << "  最低 " << st.min << endl;
        cout << "  及格 " << st.passCount << " 人，不及格 " << st.failCount
             << " 人，及格率 " << fmt1(st.passRate) << "%" << endl;
        any = true;
    }
    if (!any) cout << "没有这门课。" << endl;
}

static bool classTables(const DataStore& db, const string& cls) {
    string prefix = "exports/class-" + cls + "-";
    ofstream people(prefix+"students.txt"), marks(prefix+"scores.txt"),
             ranks(prefix+"ranks.txt"), stats(prefix+"stats.txt");
    if (!people || !marks || !ranks || !stats) return false;
    people << "学号\t姓名\t性别\t年级\t班级\t电话\n";
    marks << "学号\t姓名";
    for (const auto& c : db.courses()) marks << '\t' << c.getName();
    marks << "\t总分\t平均分\n";
    for (const auto& s : searchStudents(db,cls,"")) {
        people << s.getId() << '\t' << s.getName() << '\t' << s.getGender()
               << '\t' << s.getGrade() << '\t' << cls << '\t' << s.getPhone() << '\n';
        marks << s.getId() << '\t' << s.getName();
        auto list = getScoresByStudent(db,s.getId());
        for (const auto& c : db.courses()) {
            marks << '\t';
            auto it = find_if(list.begin(),list.end(),[&](const Score& sc){
                return sc.getCourseCode()==c.getCode();
            });
            if (it == list.end()) marks << "未录入";
            else marks << it->getValue();
        }
        marks << '\t' << getStudentTotal(db,s.getId()) << '\t'
              << getStudentAverage(db,s.getId()) << '\n';
    }
    ranking(ranks,db,cls,1);
    ranking(ranks,db,cls,2);
    stats << "课程\t平均分\t最高分\t最低分\t及格\t不及格\t及格率\n";
    for (const auto& c : db.courses()) {
        ranking(ranks,db,cls,3,c.getCode());
        auto v = calcClassStats(db,cls,c.getCode());
        stats << c.getName() << '\t' << fmt1(v.avg) << '\t' << v.max << '\t' << v.min
              << '\t' << v.passCount << '\t' << v.failCount << '\t' << fmt1(v.passRate) << "%\n";
    }
    people.close(); marks.close(); ranks.close(); stats.close();
    return people && marks && ranks && stats;
}

static void exportClass(const DataStore& db, const User& user, const string& cls) {
    if (!validCode(cls) || searchStudents(db, cls, "").empty()) {
        cout << "未找到该班级的学生。" << endl;
        return;
    }
    _mkdir("exports");
    string path = "exports/class-" + cls + ".txt";
    if (exportClassReport(db, cls, path) && classTables(db,cls)) {
        cout << "已导出：" << path << endl;
        cout << "另存学生信息、全科成绩、排名和统计表到 exports 目录。" << endl;
        record(user, "导出班级成绩单", path);
    } else {
        cout << "导出失败。" << endl;
    }
}

void teacherMenu(DataStore& db, Teacher& tea) {
    while (true) {
        cout << "\n---- 教师端（" << tea.getName() << "，" << tea.getClassName() << " 班）----" << endl;
        cout << "1. 学生信息管理" << endl;
        cout << "2. 成绩录入 / 修改" << endl;
        cout << "3. 班级排名" << endl;
        cout << "4. 班级统计" << endl;
        cout << "5. 导出班级成绩单" << endl;
        cout << "6. 修改密码\n7. 本班不及格预警" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice = readChoice();

        if (choice==3 || choice==4) record(tea,choice==3?"查询排名":"查询统计",tea.getClassName());
        switch (choice) {
        case 1: teacherStudentManage(db, tea); break;
        case 2: teacherScoreEntry(db, tea); break;
        case 3: teacherRank(db, tea); break;
        case 4: teacherStats(db, tea); break;
        case 5: exportClass(db, tea, tea.getClassName()); break;
        case 6: changeMyPassword(db, tea); break;
        case 7: {
            int count=0;
            for (const auto& s:searchStudents(db,tea.getClassName(),""))
                for (const auto& sc:getScoresByStudent(db,s.getId()))
                    if (sc.getValue()<60) {
                        warnFail(s.getId()+" "+s.getName()+" "+courseNameOf(db,sc.getCourseCode())+" "+fmt1(sc.getValue()));
                        ++count;
                    }
            if (!count) cout << "本班暂无不及格成绩。" << endl;
            record(tea,"查询预警",tea.getClassName());
            break;
        }
        case 0: return;
        default: cout << "无效选项。" << endl;
        }
    }
}

// ---------- 管理员端 ----------

static bool readField(const string& prompt, string& value) {
    cout << prompt << "：";
    if (!(cin >> value)) return false;
    if (value.find('|') == string::npos) return true;
    cout << "字段中不能包含 |，已取消。" << endl;
    return false;
}

static bool confirmDelete(const string& detail) {
    cout << "将删除" << detail << "，输入 1 确认，其他数字取消：";
    return readChoice() == 1;
}

// 在副本上处理增删。若关联文件保存失败，用原数据恢复已写入的文件。
static void commitChanges(DataStore& db, DataStore& next, const Admin& user,
                          bool ok, const string& action, const string& detail) {
    if (!ok) {
        cout << "操作失败，请检查编号是否重复、记录是否存在以及输入格式。" << endl;
        return;
    }
    if (!next.save("data")) {
        if (db.save("data"))
            cout << "保存失败，已保留原数据。" << endl;
        else
            cout << "恢复失败，请检查 data 目录中的文件。" << endl;
        record(user, action + "失败", detail);
        return;
    }
    db = std::move(next);
    record(user, action, detail);
    cout << action << "成功，已保存。" << endl;
}

// 批量操作先在副本中完成，遇到无效记录整批取消。
static void batchAccounts(DataStore& db, const Admin& user, int n) {
    DataStore next = db;
    string line,detail;
    if (n==7) {
        cout << "文件路径（每行按 students.txt 或 teachers.txt 格式）：";
        if (!getline(cin >> ws,line)) return;
        ifstream in(line);
        if (!in) { cout << "无法打开文件。" << endl; return; }
        while (getline(in,line)) {
            if (line.empty()) continue;
            istringstream row(line);
            vector<string> p;
            string field;
            while (getline(row,field,'|')) p.push_back(field);
            bool ok=false;
            if ((p.size()==7 || p.size()==4) && line.back()!='|' &&
                line.find_first_of(" \t")==string::npos && validCode(p[0]) &&
                validCode(p.size()==7?p[5]:p[3]) && p[2].find("!off!")!=0 &&
                find(p.begin(),p.end(),"")==p.end()) {
                if (p.size()==7) ok=addStudent(next,Student(p[0],p[1],p[2],p[3],p[4],p[5],p[6]));
                else ok=addTeacher(next,Teacher(p[0],p[1],p[2],p[3]));
            }
            if (!ok) { cout << "账号重复或格式错误，整批取消。" << endl; return; }
            detail+=p[0]+" ";
        }
        if (in.bad()) return;
    } else {
        cout << "输入账号，多个用空格隔开，回车结束：";
        if (!getline(cin >> ws,line)) return;
        istringstream ids(line);
        string id;
        while (ids >> id) {
            User* target=nullptr;
            for (auto& x:next.students()) if (x.getId()==id) target=&x;
            for (auto& x:next.teachers()) if (x.getId()==id) target=&x;
            if (!target) { cout << "未找到学生或教师，整批取消。" << endl; return; }
            if (n==8) {
                if (!removeStudent(next,id)) removeTeacher(next,id);
            } else {
                string pwd=target->getPassword();
                if (pwd.find("!off!")==0) pwd=pwd.substr(5);
                target->setPassword(n==9?"!off!"+pwd:pwd);
            }
            detail+=id+" ";
        }
        if (n==8 && !confirmDelete("账号和关联成绩 "+detail)) return;
    }
    const string actions[]={"批量添加","批量删除","禁用账号","启用账号"};
    if (!detail.empty()) commitChanges(db,next,user,true,actions[n-7],detail);
}

static void manageAccounts(DataStore& db, const Admin& user) {
    while (cin) {
        cout << "\n---- 账号管理 ----\n1. 查看账号  2. 添加学生  3. 删除学生\n"
             << "4. 添加教师  5. 删除教师  6. 重置密码\n7. 批量添加  8. 批量删除  9. 禁用  10. 启用  0. 返回\n请选择：";
        int n = readChoice();
        if (n == 0) return;
        if (n == 1) {
            record(user,"查看账号","全部");
            showStudentList(db.students());
            for (const auto& x:db.students())
                if (x.getPassword().find("!off!")==0) cout << "已禁用 " << x.getId() << endl;
            for (const auto& x:db.teachers())
                if (x.getPassword().find("!off!")==0) cout << "已禁用 " << x.getId() << endl;
            for (const auto& t : db.teachers())
                cout << "教师 " << t.getId() << ' ' << t.getName() << ' ' << t.getClassName() << endl;
            for (const auto& a : db.admins())
                cout << "管理员 " << a.getId() << ' ' << a.getName() << endl;
            continue;
        }
        if (n>=7 && n<=10) { batchAccounts(db,user,n); continue; }
        if (n < 2 || n > 6) { cout << "无效选项。" << endl; continue; }

        string id, name, pwd, cls, gender, grade, phone;
        if (!readField("账号（学号或工号）", id)) continue;
        DataStore next = db;
        if (n == 2 || n == 4) {
            if (!validCode(id) || id == "0") { cout << "账号无效。" << endl; continue; }
            if (!readField("姓名", name) || !readField("初始密码", pwd)
                || !readField("班级", cls)) continue;
            if (pwd.find("!off!")==0) { cout << "密码含保留前缀。" << endl; continue; }
            if (!validCode(cls)) { cout << "班级无效。" << endl; continue; }
            if (n == 2) {
                if (!readField("性别", gender) || !readField("年级", grade)
                    || !readField("电话", phone)) continue;
                Student stu(id, name, pwd, gender, grade, cls, phone);
                commitChanges(db, next, user, addStudent(next, stu), "添加学生", id);
            } else {
                Teacher tea(id, name, pwd, cls);
                commitChanges(db, next, user, addTeacher(next, tea), "添加教师", id);
            }
        } else if (n == 3) {
            if (confirmDelete("学生 " + id + " 和全部相关成绩"))
                commitChanges(db, next, user, removeStudent(next, id), "删除学生", id);
        } else if (n == 5) {
            if (confirmDelete("教师 " + id))
                commitChanges(db, next, user, removeTeacher(next, id), "删除教师", id);
        } else if (readField("新密码", pwd)) {
            commitChanges(db, next, user, resetPassword(next, id, pwd), "重置密码", id);
        }
    }
}

bool saveText(const string& path, const string& content);

// 旧版没有班级文件，先从师生记录补出已有班级。
static void classes(DataStore& db,const Admin& user) {
    set<string> names;
    ifstream in("data/classes.txt");
    string name,to;
    while (in >> name) names.insert(name);
    in.close();
    for (const auto& s:db.students()) names.insert(s.getClassName());
    for (const auto& t:db.teachers()) names.insert(t.getClassName());
    for (const auto& cls:names)
        cout << cls << "  学生 " << searchStudents(db,cls,"").size() << " 人\n";
    cout << "1. 新增班级  2. 修改班级名称  3. 删除空班  0. 返回：";
    int n=readChoice();
    if (n<1 || n>3 || !readField("班级",name) || !validCode(name)) return;
    DataStore next=db;
    if (n==1) {
        if (!names.insert(name).second) { cout << "班级已存在。\n"; return; }
    } else {
        if (!names.erase(name)) { cout << "班级不存在。\n"; return; }
        if (n==2) {
            if (!readField("新班级",to) || !validCode(to) || !names.insert(to).second) {
                cout << "新名称无效或重复。\n"; return;
            }
            for (auto& s:next.students()) if (s.getClassName()==name) s.setClassName(to);
            for (auto& t:next.teachers()) if (t.getClassName()==name)
                t=Teacher(t.getId(),t.getName(),t.getPassword(),to);
        } else {
            for (const auto& t:db.teachers()) if (t.getClassName()==name) {
                cout << "请先调整该班教师。\n"; return;
            }
            if (!searchStudents(db,name,"").empty()) { cout << "班内仍有学生。\n"; return; }
            if (!confirmDelete("空班 "+name)) return;
        }
    }
    ostringstream out;
    for (const auto& cls:names) out << cls << '\n';
    if (!next.save("data") || !saveText("data/classes.txt",out.str())) {
        cout << (db.save("data")?"保存失败，已撤销。":"请核对数据文件。") << endl;
        return;
    }
    db=std::move(next);
    record(user,"班级管理",string(n==1?"新增 ":n==2?"改名 ":"删除 ")+name+" "+to);
    cout << "班级已保存。\n";
}

static void manageData(DataStore& db, const Admin& user) {
    while (cin) {
        cout << "\n---- 数据管理 ----" << endl;
        showCourses(db);
        cout << "1. 查看全部成绩  2. 修改学生资料  3. 新增课程\n"
             << "4. 删除课程  5. 录入或修改成绩  6. 删除成绩\n7. 班级管理  8. 修改课程名  0. 返回\n请选择：";
        int n = readChoice();
        if (n == 0) return;
        if (n==7) { classes(db,user); continue; }
        if (n==8) {
            string key,title;
            if (!readField("课程号",key) || !readField("新课程名",title)) continue;
            DataStore next=db;
            bool found=false;
            for (auto& c:next.courses()) if (c.getCode()==key) {
                c=Course(key,title);
                found=true;
            }
            commitChanges(db,next,user,found,"修改课程名",key);
            continue;
        }
        string id, code, field, value;
        if (n == 1) {
            record(user,"查询成绩","全部");
            cout << "学号\t\t课程号\t课程名\t成绩" << endl;
            for (const auto& sc : db.scores())
                cout << sc.getStudentId() << '\t' << sc.getCourseCode() << '\t'
                     << courseNameOf(db, sc.getCourseCode()) << '\t' << sc.getValue() << endl;
            continue;
        }
        if (n < 2 || n > 6) { cout << "无效选项。" << endl; continue; }
        if ((n == 2 || n >= 5) && !readField("学号", id)) continue;
        if (n == 2) {
            if (!readField("字段（phone / className / grade / gender）", field)
                || !readField("新值", value)) continue;
            if (editStudentInfo(db, id, field, value)) {
                record(user, "修改学生资料", id + " " + field);
                cout << "修改成功。" << endl;
            } else cout << "修改失败，请检查学号、字段或文件。" << endl;
            continue;
        }
        if (!readField("课程号", code)) continue;
        DataStore next = db;
        if (n == 3) {
            if (!validCode(code) || code == "0" || code == "all") {
                cout << "课程号无效。" << endl;
                continue;
            }
            if (readField("课程名", value))
                commitChanges(db, next, user, addCourse(next, Course(code, value)), "添加课程", code);
        } else if (n == 4) {
            if (confirmDelete("课程 " + code + " 和全部相关成绩"))
                commitChanges(db, next, user, removeCourse(next, code), "删除课程", code);
        } else if (n == 5) {
            double score;
            cout << "成绩（0-100）：";
            if (!readNumber(score) || !(score >= 0 && score <= 100)) {
                cout << "分数无效。" << endl;
                continue;
            }
            commitChanges(db, next, user, addScore(next, id, code, score), "录入成绩", id + " " + code);
        } else if (confirmDelete(id + " 的 " + code + " 成绩")) {
            commitChanges(db, next, user, removeScore(next, id, code), "删除成绩", id + " " + code);
        }
    }
}

static void adminReport(const DataStore& db, const Admin& user) {
    cout << "1. 个人成绩单  2. 班级成绩单  0. 返回：";
    int n = readChoice();
    string key;
    if (n == 1 && readField("学号", key)) exportPersonal(db, user, key);
    if (n == 2 && readField("班级", key)) exportClass(db, user, key);
}

static void showAnalysis(const DataStore& db, bool chart) {
    string cls, code;
    if (!readField("班级", cls)) return;
    if (searchStudents(db, cls, "").empty()) {
        cout << "该班暂无学生。" << endl;
        return;
    }
    if (chart) {
        showCourses(db);
        if (readField("课程号", code)) showClassChart(db, cls, code);
    } else {
        vector<string> names = getFailingStudents(db, cls);
        cout << "不及格预警（任意一科低于 60 分）：";
        if (names.empty()) cout << "无";
        for (const auto& name : names) cout << ' ' << name;
        cout << endl;
    }
}

static void logsMenu(const Admin& user) {
    cout << "1. 全部  2. 关键词检索  3. 导出  4. 清空  0. 返回：";
    int n=readChoice();
    if (n<1 || n>4) return;
    string key,line;
    if (n==2 && !readField("关键词",key)) return;
    if (n==4) {
        if (!confirmDelete("全部操作日志")) return;
        if (saveText("data/logs.txt","")) record(user,"清空日志","完成");
        else cout << "清空失败。\n";
        return;
    }
    ifstream in("data/logs.txt");
    if (!in) { cout << "日志打开失败。\n"; return; }
    ostringstream out;
    while (getline(in,line)) if (line.find(key)!=string::npos) out << line << '\n';
    if (n==3) {
        _mkdir("exports");
        if (saveText("exports/logs.txt",out.str())) {
            cout << "已导出 exports/logs.txt\n";
            record(user,"导出日志","完成");
        } else cout << "导出失败。\n";
    } else {
        cout << (out.str().empty()?"没有匹配记录。\n":out.str());
        record(user,"查询日志",n==1?"全部":"检索");
    }
}

// 备份不包含日志，恢复后仍能追溯这次操作。
static string classText(const string& dir) {
    ifstream in(dir+"/classes.txt");
    ostringstream out;
    out << in.rdbuf();
    return out.str();
}

static bool backupMenu(DataStore& db,const Admin& user) {
    cout << "1. 新建备份  2. 恢复备份  0. 返回：";
    int n=readChoice();
    if (n!=1 && n!=2) return false;
    string key;
    if (!readField("备份名（字母或数字）",key) ||
        key.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")!=string::npos)
        return false;
    string dir="backups/"+key;
    if (n==1) {
        _mkdir("backups");
        if (_mkdir(dir.c_str())!=0 || !db.save(dir) ||
            !saveText(dir+"/classes.txt",classText("data")) ||
            !saveText(dir+"/complete.txt","OK\n")) {
            cout << "备份失败，请检查重名或目录权限。\n";
        } else {
            record(user,"备份",key);
            cout << "已备份到 " << dir << endl;
        }
        return false;
    }
    DataStore next;
    ifstream marker(dir+"/complete.txt");
    string ok;
    if (!(marker>>ok) || ok!="OK" || !ifstream(dir+"/classes.txt") ||
        !next.load(dir) || next.admins().empty()) {
        cout << "备份不完整，已取消。\n";
        return false;
    }
    cout << "恢复将覆盖当前数据并退出登录，输入 1 确认：";
    if (readChoice()!=1) return false;
    if (!next.save("data") || !saveText("data/classes.txt",classText(dir))) {
        cout << (db.save("data")?"恢复失败，已撤销。":"恢复失败，请核对文件。") << endl;
        return false;
    }
    db=std::move(next);
    record(user,"恢复备份",key);
    cout << "恢复成功，请重新登录。\n";
    return true;
}

void adminMenu(DataStore& db, Admin& adm) {
    if (!checkPermission(adm.getRole(), "manage")) return;
    // 保存副本时会替换账号列表，用独立的登录信息记日志。
    const Admin user = adm;
    while (cin) {
        cout << "\n---- 管理员端 ----\n"
             << "1. 账号管理与密码重置\n2. 学生、课程与成绩管理\n"
             << "3. 批量导入成绩\n4. 导出成绩单\n5. 班级分数分布图\n"
             << "6. 不及格预警\n7. 操作日志\n8. 数据备份与恢复\n0. 退出登录\n请选择：";
        int n = readChoice();
        if (n == 0) return;
        if (n == 1) manageAccounts(db, user);
        else if (n == 2) manageData(db, user);
        else if (n == 3) {
            string path;
            cout << "成绩文件路径（每行 学号|课程号|分数，同一科目覆盖原分数）：";
            if (!getline(cin >> ws, path)) return;
            if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
                path = path.substr(1, path.size() - 2);
            DataStore next = db;
            if (importScores(next, path))
                commitChanges(db, next, user, true, "导入成绩", "批量导入");
            else cout << "未导入成绩，请检查文件和有效记录。" << endl;
        } else if (n == 4) adminReport(db, user);
        else if (n == 5 || n == 6) {
            record(user,n==5?"查询并导出分布图":"查询预警","班级");
            showAnalysis(db,n==5);
        }
        else if (n == 7) logsMenu(user);
        else if (n == 8) {
            if (backupMenu(db,user)) return;
        } else cout << "无效选项。" << endl;
    }
}

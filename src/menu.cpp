// menu.cpp —— 三种角色的菜单
#include "modules.h"

#include <iostream>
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

static void showMyScores(const DataStore& db, const Student& stu) {
    vector<Score> list = getScoresByStudent(db, stu.getId());
    if (list.empty()) {
        cout << "暂无成绩记录。" << endl;
        return;
    }
    for (const auto& sc : list) {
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

static void changeMyPassword(DataStore& db, User& u) {
    string oldP, newP, again;
    cout << "旧密码：";
    cin >> oldP;
    if (!u.checkPassword(oldP)) {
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

void studentMenu(DataStore& db, Student& stu) {
    while (true) {
        cout << "\n---- 学生端 ----" << endl;
        cout << "1. 个人信息" << endl;
        cout << "2. 我的成绩" << endl;
        cout << "3. 班级排名" << endl;
        cout << "4. 修改密码" << endl;
        cout << "5. 导出个人成绩单（全部 / 单科）" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice = readChoice();

        switch (choice) {
        case 1: cout << formatStudentProfile(db, stu.getId()); break;
        case 2: showMyScores(db, stu); break;
        case 3: showMyRank(db, stu); break;
        case 4: changeMyPassword(db, stu); break;
        case 5: exportPersonal(db, stu, stu.getId()); break;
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

static void teacherRank(DataStore& db, const Teacher& tea) {
    vector<RankItem> list = rankByTotal(db, tea.getClassName());
    if (list.empty()) {
        cout << "本班暂无成绩。" << endl;
        return;
    }

    cout << "\n名次\t学号\t\t姓名\t总分" << endl;
    for (const auto& r : list)
        cout << r.rank << '\t' << r.studentId << '\t' << r.name << '\t' << r.total << endl;

    cout << "\n1. 按升序再看一遍   0. 返回：";
    int c = readChoice();
    if (c == 1) {
        cout << "\n名次\t学号\t\t姓名\t总分" << endl;
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            cout << it->rank << '\t' << it->studentId << '\t' << it->name << '\t' << it->total << endl;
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

static void exportClass(const DataStore& db, const User& user, const string& cls) {
    if (!validCode(cls) || searchStudents(db, cls, "").empty()) {
        cout << "未找到该班级的学生。" << endl;
        return;
    }
    _mkdir("exports");
    string path = "exports/class-" + cls + ".txt";
    if (exportClassReport(db, cls, path)) {
        cout << "已导出：" << path << endl;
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
        cout << "6. 修改密码" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice = readChoice();

        switch (choice) {
        case 1: teacherStudentManage(db, tea); break;
        case 2: teacherScoreEntry(db, tea); break;
        case 3: teacherRank(db, tea); break;
        case 4: teacherStats(db, tea); break;
        case 5: exportClass(db, tea, tea.getClassName()); break;
        case 6: changeMyPassword(db, tea); break;
        case 0: return;
        default: cout << "无效选项。" << endl;
        }
    }
}

// ---------- 管理员端（下一步实现） ----------

void adminMenu(DataStore& db, Admin& adm) {
    while (true) {
        cout << "\n---- 管理员端 ----" << endl;
        cout << "（下一步实现：账号管理、权限、全量数据、导入导出、日志）" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice = readChoice();
        if (choice == 0) return;
        cout << "该功能还没接上，先退出吧。" << endl;
    }
}

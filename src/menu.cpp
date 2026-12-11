// menu.cpp —— 三种角色的菜单
#include "app.h"

#include <iostream>
#include <iomanip>
#include <sstream>

using namespace std;

// 保留一位小数，不影响 cout 的全局格式
static string fmt1(double v) {
    ostringstream oss;
    oss << fixed << setprecision(1) << v;
    return oss.str();
}

// ---------- 学生端 ----------

static void showStudentInfo(const Student& s) {
    cout << "学号：" << s.getId() << endl;
    cout << "姓名：" << s.getName() << endl;
    cout << "性别：" << s.getGender() << endl;
    cout << "年级：" << s.getGrade() << endl;
    cout << "班级：" << s.getClassName() << endl;
    cout << "电话：" << s.getPhone() << endl;
}

static void showMyScores(const DataStore& db, const Student& stu) {
    vector<Score> list = getScoresByStudent(db, stu.getId());
    if (list.empty()) {
        cout << "暂无成绩记录。" << endl;
        return;
    }
    for (const auto& sc : list) {
        cout << "  " << courseNameOf(db, sc.getCourseCode())
             << "：" << sc.getValue() << " 分" << endl;
    }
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
}

static void changePassword(DataStore& db, Student& stu) {
    string p1, p2;
    cout << "新密码：";
    cin >> p1;
    cout << "再输一次：";
    cin >> p2;
    if (p1.empty() || p1 != p2) {
        cout << "两次输入不一致或为空，未修改。" << endl;
        return;
    }
    stu.setPassword(p1);
    if (db.save("data"))
        cout << "密码已修改并保存。" << endl;
    else
        cout << "保存失败，请检查 data 目录。" << endl;
}

void studentMenu(DataStore& db, Student& stu) {
    while (true) {
        cout << "\n---- 学生端 ----" << endl;
        cout << "1. 个人信息" << endl;
        cout << "2. 我的成绩" << endl;
        cout << "3. 班级排名" << endl;
        cout << "4. 修改密码" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(1024, '\n'); continue; }

        switch (choice) {
        case 1: showStudentInfo(stu); break;
        case 2: showMyScores(db, stu); break;
        case 3: showMyRank(db, stu); break;
        case 4: changePassword(db, stu); break;
        case 0: return;
        default: cout << "无效选项。" << endl;
        }
    }
}

// ---------- 教师端（下一步实现） ----------

void teacherMenu(DataStore& db, Teacher& tea) {
    while (true) {
        cout << "\n---- 教师端 ----" << endl;
        cout << "（下一步实现：学生信息、成绩录入、排名、班级统计、导出）" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(1024, '\n'); continue; }
        if (choice == 0) return;
        cout << "该功能还没接上，先退出吧。" << endl;
    }
}

// ---------- 管理员端（下一步实现） ----------

void adminMenu(DataStore& db, Admin& adm) {
    while (true) {
        cout << "\n---- 管理员端 ----" << endl;
        cout << "（下一步实现：账号管理、权限、全量数据、导入导出、日志）" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择：";

        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(1024, '\n'); continue; }
        if (choice == 0) return;
        cout << "该功能还没接上，先退出吧。" << endl;
    }
}

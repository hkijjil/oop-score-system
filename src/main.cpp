// main.cpp —— 程序入口：登录循环
#include "modules.h"

#include <iostream>

using namespace std;

int main() {
    DataStore db;

    cout << "================================" << endl;
    cout << "        学生成绩管理系统" << endl;
    cout << "================================" << endl;

    if (!db.load("data")) {
        cout << "数据加载失败，请检查 data 目录。" << endl;
        return 1;
    }

    while (true) {
        string id, pwd;
        cout << "\n账号（输入 0 退出）：";
        if (!(cin >> id)) break;
        if (id == "0") break;

        cout << "密码：";
        if (!(cin >> pwd)) break;

        User* u = login(db, id, pwd);
        if (!u) {
            cout << "账号或密码错误！" << endl;
            continue;
        }

        cout << "登录成功：" << u->getName() << "（" << u->roleName() << "）" << endl;

        // 管理员保存数据后，原账号指针可能失效。
        const string roleName = u->roleName();
        logAction(id, roleName, "登录", "成功");
        if (u->getRole() == Role::STUDENT && checkPermission(u->getRole(), "query"))
            studentMenu(db, *dynamic_cast<Student*>(u));
        else if (u->getRole() == Role::TEACHER && checkPermission(u->getRole(), "score"))
            teacherMenu(db, *dynamic_cast<Teacher*>(u));
        else if (checkPermission(u->getRole(), "manage"))
            adminMenu(db, *dynamic_cast<Admin*>(u));
        logAction(id, roleName, "退出登录", "完成");
    }

    cout << "再见！" << endl;
    return 0;
}

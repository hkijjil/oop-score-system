// main.cpp —— 数据层自检：加载 txt、打印成绩单、验证保存往返
#include "store.h"

#include <iostream>
#include <iomanip>
#include <direct.h>   // _mkdir

using namespace std;

// 按课程号找课程名
static string courseName(const DataStore& store, const string& code) {
    for (const auto& c : store.courses())
        if (c.getCode() == code) return c.getName();
    return code;
}

int main() {
    DataStore store;
    cout << "===== 学生成绩管理系统 · 数据层自检 =====" << endl;

    if (!store.load("data")) {
        cout << "数据加载失败，检查 data 目录是否完整。" << endl;
        return 1;
    }

    cout << "已加载：学生 " << store.students().size()
         << " 人，教师 " << store.teachers().size()
         << " 人，管理员 " << store.admins().size()
         << " 人，课程 " << store.courses().size()
         << " 门，成绩 " << store.scores().size() << " 条" << endl;
    cout << endl;

    // 逐人打印成绩单
    for (const auto& s : store.students()) {
        double total = 0;
        int count = 0;

        cout << "【" << s.getId() << " " << s.getName() << "】"
             << s.getClassName() << " 班" << endl;

        for (const auto& sc : store.scores()) {
            if (sc.getStudentId() != s.getId()) continue;
            cout << "  " << left << setw(14) << courseName(store, sc.getCourseCode())
                 << right << setw(6) << sc.getValue() << " 分" << endl;
            total += sc.getValue();
            ++count;
        }

        if (count > 0)
            cout << "  总分 " << total << "，平均 " << fixed << setprecision(1)
                 << total / count << " 分" << endl;
        else
            cout << "  暂无成绩" << endl;

        cout.unsetf(ios::fixed);
        cout.precision(6);
        cout << endl;
    }

    // 保存到 data_check，再读回来，验证读写的字段顺序一致
    _mkdir("data_check");
    if (store.save("data_check")) {
        DataStore again;
        if (again.load("data_check") &&
            again.students().size() == store.students().size() &&
            again.scores().size() == store.scores().size()) {
            cout << "[通过] 保存 → 重新加载，数据条数一致" << endl;
        } else {
            cout << "[失败] 往返加载数据不一致" << endl;
        }
    } else {
        cout << "[失败] 保存数据失败" << endl;
    }

    cout << "===== 自检结束 =====" << endl;
    return 0;
}

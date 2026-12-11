// student.cpp —— 学生端查询函数（接口约定 v1 的实现）
#include "app.h"

#include <algorithm>

string courseNameOf(const DataStore& db, const string& courseCode) {
    for (const auto& c : db.courses())
        if (c.getCode() == courseCode) return c.getName();
    return courseCode;
}

vector<Score> getScoresByStudent(const DataStore& db, const string& studentId) {
    vector<Score> result;
    for (const auto& sc : db.scores())
        if (sc.getStudentId() == studentId) result.push_back(sc);
    return result;
}

double getStudentTotal(const DataStore& db, const string& studentId) {
    double total = 0;
    for (const auto& sc : db.scores())
        if (sc.getStudentId() == studentId) total += sc.getValue();
    return total;
}

double getStudentAverage(const DataStore& db, const string& studentId) {
    int count = 0;
    for (const auto& sc : db.scores())
        if (sc.getStudentId() == studentId) ++count;
    if (count == 0) return 0;
    return getStudentTotal(db, studentId) / count;
}

int getClassRankByTotal(const DataStore& db, const string& studentId) {
    // 先找到这个学生属于哪个班
    string cls;
    for (const auto& s : db.students()) {
        if (s.getId() == studentId) {
            cls = s.getClassName();
            break;
        }
    }
    if (cls.empty()) return 0;

    // 收集同班同学的总分
    vector<pair<string, double>> arr;
    for (const auto& s : db.students()) {
        if (s.getClassName() == cls)
            arr.push_back(make_pair(s.getId(), getStudentTotal(db, s.getId())));
    }

    // 总分降序
    sort(arr.begin(), arr.end(),
         [](const pair<string, double>& a, const pair<string, double>& b) {
             return a.second > b.second;
         });

    for (size_t i = 0; i < arr.size(); ++i)
        if (arr[i].first == studentId) return static_cast<int>(i) + 1;

    return 0;
}

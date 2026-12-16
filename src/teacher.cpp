// teacher.cpp —— 教师端业务函数
#include "modules.h"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

// 取当前时间，格式 YYYY-MM-DD HH:MM:SS
static string nowText() {
    time_t t = time(nullptr);
    tm* local = localtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", local);
    return string(buf);
}

// 按班级 + 关键词筛学生
vector<Student> searchStudents(const DataStore& db, const string& className,
                               const string& keyword) {
    vector<Student> result;
    for (const auto& s : db.students()) {
        if (s.getClassName() != className) continue;
        if (!keyword.empty() &&
            s.getId().find(keyword) == string::npos &&
            s.getName().find(keyword) == string::npos)
            continue;
        result.push_back(s);
    }
    return result;
}

// 修改学生信息
bool editStudentInfo(DataStore& db, const string& id, const string& field,
                     const string& value) {
    if (value.empty() || value.find_first_of("|\r\n") != string::npos) return false;
    if (field == "className" && value.find_first_of("\\/:*?\"<>") != string::npos)
        return false;
    for (auto& s : db.students()) {
        if (s.getId() != id) continue;
        Student original = s;

        if (field == "phone")
            s.setPhone(value);
        else if (field == "className")
            s.setClassName(value);
        else if (field == "grade")
            s.setGrade(value);
        else if (field == "gender")
            s.setGender(value);
        else
            return false;

        if (db.save("data")) return true;
        s = original;
        return false;
    }
    return false;
}

// 批量导入和手动录入共用校验，按学号和课程号覆盖已有成绩。
bool addScore(DataStore& db, const string& studentId, const string& courseCode,
              double value) {
    if (!(value >= 0 && value <= 100)) return false;

    // 学号、课程号必须存在
    bool hasStudent = false, hasCourse = false;
    for (const auto& s : db.students())
        if (s.getId() == studentId) { hasStudent = true; break; }
    for (const auto& c : db.courses())
        if (c.getCode() == courseCode) { hasCourse = true; break; }
    if (!hasStudent || !hasCourse) return false;

    for (auto& sc : db.scores()) {
        if (sc.getStudentId() == studentId && sc.getCourseCode() == courseCode) {
            sc.setValue(value);
            return true;
        }
    }
    db.scores().emplace_back(studentId, courseCode, value);
    return true;
}

bool setScore(DataStore& db, const string& studentId, const string& courseCode,
              double value) {
    vector<Score> original = db.scores();
    if (!addScore(db, studentId, courseCode, value)) return false;
    if (db.save("data")) return true;
    db.scores().swap(original);
    return false;
}

// 班级总分排名（降序）
vector<RankItem> rankByTotal(const DataStore& db, const string& className) {
    vector<RankItem> list;
    for (const auto& s : db.students()) {
        if (s.getClassName() != className) continue;
        if (getScoresByStudent(db, s.getId()).empty()) continue;
        RankItem item;
        item.studentId = s.getId();
        item.name = s.getName();
        item.total = getStudentTotal(db, s.getId());
        list.push_back(item);
    }

    sort(list.begin(), list.end(), [](const RankItem& a, const RankItem& b) {
        return a.total > b.total;
    });

    // 与学生端一样，忽略小数求和产生的微小误差。
    size_t first = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        while (list[first].total > list[i].total + 1e-9) ++first;
        list[i].rank = static_cast<int>(first) + 1;
    }
    return list;
}

// 班级单科统计
ClassStats calcClassStats(const DataStore& db, const string& className,
                          const string& courseCode) {
    ClassStats st;
    double sum = 0;
    int n = 0;
    bool first = true;

    for (const auto& sc : db.scores()) {
        if (sc.getCourseCode() != courseCode) continue;

        bool inClass = false;
        for (const auto& s : db.students()) {
            if (s.getId() == sc.getStudentId() && s.getClassName() == className) {
                inClass = true;
                break;
            }
        }
        if (!inClass) continue;

        double v = sc.getValue();
        sum += v;
        ++n;
        if (first) {
            st.max = st.min = v;
            first = false;
        } else {
            if (v > st.max) st.max = v;
            if (v < st.min) st.min = v;
        }
        if (v >= 60) ++st.passCount; else ++st.failCount;
    }

    if (n > 0) {
        st.avg = sum / n;
        st.passRate = 100.0 * st.passCount / n;
    }
    return st;
}

// 导出班级成绩单
bool exportClassReport(const DataStore& db, const string& className,
                       const string& path) {
    ofstream out(path.c_str());
    if (!out.is_open()) return false;

    out << "班级成绩单" << endl;
    out << "班级：" << className << "    导出时间：" << nowText() << endl << endl;

    // 排名表
    out << "【总分排名】" << endl;
    out << "名次\t学号\t\t姓名\t总分\t平均分" << endl;
    vector<RankItem> list = rankByTotal(db, className);
    for (const auto& r : list) {
        out << r.rank << '\t' << r.studentId << '\t' << r.name << '\t' << r.total << '\t'
            << getStudentAverage(db, r.studentId) << endl;
    }

    // 各科统计
    out << endl << "【各科统计】" << endl;
    out << "课程\t平均分\t最高分\t最低分\t及格人数\t不及格人数\t及格率" << endl;
    for (const auto& c : db.courses()) {
        ClassStats st = calcClassStats(db, className, c.getCode());
        out << c.getName() << '\t'
            << fixed << setprecision(1) << st.avg << '\t'
            << st.max << '\t' << st.min << '\t'
            << st.passCount << '\t' << st.failCount << '\t'
            << st.passRate << '%' << endl;
    }

    out.close();
    return !out.fail();
}

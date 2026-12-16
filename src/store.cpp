// store.cpp —— DataStore 的实现：txt 读写
#include "store.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <windows.h>

using namespace std;

// 把 "a|b|c" 拆成 ["a","b","c"]
static vector<string> splitLine(const string& line, char sep = '|') {
    vector<string> parts;
    string item;
    istringstream iss(line);
    while (getline(iss, item, sep)) {
        // 去掉 Windows 换行留下的 \r
        if (!item.empty() && item.back() == '\r') item.pop_back();
        parts.push_back(item);
    }
    return parts;
}

// 打开 dir/fileName，失败时打印提示
static bool openIn(const string& dir, const string& fileName, ifstream& in) {
    string path = dir + "/" + fileName;
    in.open(path.c_str());
    if (!in.is_open()) {
        cout << "[警告] 打不开数据文件: " << path << endl;
        return false;
    }
    return true;
}

bool DataStore::load(const string& dir) {
    students_.clear();
    teachers_.clear();
    admins_.clear();
    courses_.clear();
    scores_.clear();

    bool ok = true;
    string line;

    // students.txt: 学号|姓名|密码|性别|年级|班级|电话
    {
        ifstream in;
        if (!openIn(dir, "students.txt", in)) return false;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            if (p.size() < 7) { cout << "[跳过] 学生行格式不对: " << line << endl; continue; }
            students_.push_back(Student(p[0], p[1], p[2], p[3], p[4], p[5], p[6]));
        }
    }

    // teachers.txt: 工号|姓名|密码|班级
    {
        ifstream in;
        if (!openIn(dir, "teachers.txt", in)) return false;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            if (p.size() < 4) { cout << "[跳过] 教师行格式不对: " << line << endl; continue; }
            teachers_.push_back(Teacher(p[0], p[1], p[2], p[3]));
        }
    }

    // admins.txt: 账号|姓名|密码
    {
        ifstream in;
        if (!openIn(dir, "admins.txt", in)) return false;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            if (p.size() < 3) { cout << "[跳过] 管理员行格式不对: " << line << endl; continue; }
            admins_.push_back(Admin(p[0], p[1], p[2]));
        }
    }

    // courses.txt: 课程号|课程名
    {
        ifstream in;
        if (!openIn(dir, "courses.txt", in)) return false;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            if (p.size() < 2) { cout << "[跳过] 课程行格式不对: " << line << endl; continue; }
            courses_.push_back(Course(p[0], p[1]));
        }
    }

    // scores.txt: 学号|课程号|成绩
    {
        ifstream in;
        if (!openIn(dir, "scores.txt", in)) return false;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            if (p.size() < 3) { cout << "[跳过] 成绩行格式不对: " << line << endl; continue; }
            scores_.push_back(Score(p[0], p[1], atof(p[2].c_str())));
        }
    }

    return ok;
}

// 只替换有变化的文件。先写临时文件，避免写到一半失败时丢失原数据。
static bool saveText(const string& path, const string& content) {
    ifstream in(path);
    if (in) {
        ostringstream current;
        current << in.rdbuf();
        if (current.str() == content) return true;
        in.close();
    }

    string temp = path + ".tmp";
    ofstream out(temp);
    if (!out) return false;
    out << content;
    out.close();
    if (!out.fail() && MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        return true;
    DeleteFileA(temp.c_str());
    return false;
}

bool DataStore::save(const string& dir) const {
    // students
    {
        ostringstream out;
        for (const auto& s : students_)
            out << s.getId() << '|' << s.getName() << '|' << s.getPassword() << '|'
                << s.getGender() << '|' << s.getGrade() << '|'
                << s.getClassName() << '|' << s.getPhone() << '\n';
        if (!saveText(dir + "/students.txt", out.str())) return false;
    }
    // teachers
    {
        ostringstream out;
        for (const auto& t : teachers_)
            out << t.getId() << '|' << t.getName() << '|' << t.getPassword() << '|'
                << t.getClassName() << '\n';
        if (!saveText(dir + "/teachers.txt", out.str())) return false;
    }
    // admins
    {
        ostringstream out;
        for (const auto& a : admins_)
            out << a.getId() << '|' << a.getName() << '|' << a.getPassword() << '\n';
        if (!saveText(dir + "/admins.txt", out.str())) return false;
    }
    // courses
    {
        ostringstream out;
        for (const auto& c : courses_)
            out << c.getCode() << '|' << c.getName() << '\n';
        if (!saveText(dir + "/courses.txt", out.str())) return false;
    }
    // scores
    {
        ostringstream out;
        for (const auto& sc : scores_)
            out << sc.getStudentId() << '|' << sc.getCourseCode() << '|'
                << sc.getValue() << '\n';
        if (!saveText(dir + "/scores.txt", out.str())) return false;
    }
    return true;
}

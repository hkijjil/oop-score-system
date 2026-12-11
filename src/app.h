// app.h —— 业务层对外接口（登录、学生端查询、菜单）
#ifndef APP_H
#define APP_H

#include "store.h"
#include <string>
#include <vector>

using namespace std;

// 登录：成功返回对应用户指针，失败返回 nullptr
User* login(DataStore& db, const string& id, const string& pwd);

// 按课程号查课程名，查不到返回课程号本身
string courseNameOf(const DataStore& db, const string& courseCode);

// —— 学生端查询（接口约定 v1） ——
vector<Score> getScoresByStudent(const DataStore& db, const string& studentId);
double getStudentTotal(const DataStore& db, const string& studentId);
double getStudentAverage(const DataStore& db, const string& studentId);
int getClassRankByTotal(const DataStore& db, const string& studentId);

// —— 教师端 ——
struct ClassStats {
    double avg = 0, max = 0, min = 0;
    int passCount = 0, failCount = 0;
    double passRate = 0;
};

struct RankItem {
    string studentId, name;
    double total = 0;
    int rank = 0;
};

// 按班级 + 关键词（学号或姓名）筛学生，keyword 为空返回全班
vector<Student> searchStudents(const DataStore& db, const string& className,
                               const string& keyword);

// 修改学生信息，field 支持 phone / className / grade / gender
bool editStudentInfo(DataStore& db, const string& id, const string& field,
                     const string& value);

// 录入或修改成绩（0-100 校验）
bool setScore(DataStore& db, const string& studentId, const string& courseCode,
              double value);

// 班级总分排名（降序）
vector<RankItem> rankByTotal(const DataStore& db, const string& className);

// 班级单科统计
ClassStats calcClassStats(const DataStore& db, const string& className,
                          const string& courseCode);

// 导出班级成绩单（TXT）
bool exportClassReport(const DataStore& db, const string& className,
                       const string& path);

// —— 三个角色的菜单 ——
void studentMenu(DataStore& db, Student& stu);
void teacherMenu(DataStore& db, Teacher& tea);
void adminMenu(DataStore& db, Admin& adm);

#endif

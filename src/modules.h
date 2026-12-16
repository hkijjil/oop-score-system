// 两份组员代码与菜单之间的接口，沿用 app.h 中已有的声明。
#ifndef SCORE_MODULES_H
#define SCORE_MODULES_H

#include "app.h"

string formatStudentProfile(const DataStore& db, const string& id);
double getStudentGPA(const DataStore& db, const string& id);
int getClassRankByAverage(const DataStore& db, const string& id);
int getClassRankByCourse(const DataStore& db, const string& id, const string& code);
bool exportStudentReport(const DataStore& db, const string& id, const string& path);
bool exportStudentCourseReport(const DataStore& db, const string& id,
                               const string& code, const string& path);

bool addStudent(DataStore& db, const Student& student);
bool removeStudent(DataStore& db, const string& id);
bool addTeacher(DataStore& db, const Teacher& teacher);
bool removeTeacher(DataStore& db, const string& id);
bool resetPassword(DataStore& db, const string& id, const string& password);
bool checkPermission(Role role, const string& action);
bool changePassword(DataStore& db, User& user, const string& oldPwd, const string& newPwd);

// 以下增删和导入只修改内存，由调用方统一保存。
bool addCourse(DataStore& db, const Course& course);
bool removeCourse(DataStore& db, const string& code);
bool addScore(DataStore& db, const string& id, const string& code, double value);
bool removeScore(DataStore& db, const string& id, const string& code);
bool importScores(DataStore& db, const string& path);
void logAction(const string& userId, const string& roleName,
               const string& action, const string& detail);
void showClassChart(const DataStore& db, const string& cls, const string& code);
vector<string> getFailingStudents(const DataStore& db, const string& cls);

#endif

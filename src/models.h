// models.h —— 成绩管理系统的核心数据类
// 三种角色（学生 / 教师 / 管理员）都从 User 派生，用虚函数区分身份
#ifndef MODELS_H
#define MODELS_H

#include <string>
#include <vector>

using namespace std;

// 用户角色
enum class Role { STUDENT, TEACHER, ADMIN };

// 用户基类：三种角色共有的账号信息
class User {
protected:
    string id;        // 学号 / 工号 / 管理员账号
    string name;      // 姓名
    string password;  // 登录密码
    Role role;        // 角色

public:
    User() : role(Role::STUDENT) {}
    User(const string& id, const string& name, const string& pwd, Role r)
        : id(id), name(name), password(pwd), role(r) {}
    virtual ~User() {}

    string getId() const { return id; }
    string getName() const { return name; }
    Role getRole() const { return role; }

    // 校验密码
    bool checkPassword(const string& pwd) const { return password == pwd; }
    void setPassword(const string& pwd) { password = pwd; }
    // 供存储层读出密码（保存文件时要原样写回）
    string getPassword() const { return password; }

    // 多态：每个角色返回自己的中文名
    virtual string roleName() const = 0;
};

// 学生
class Student : public User {
    string gender;     // 性别
    string grade;      // 年级
    string className;  // 班级
    string phone;      // 联系方式

public:
    Student() {}
    Student(const string& id, const string& name, const string& pwd,
            const string& gender, const string& grade,
            const string& cls, const string& phone)
        : User(id, name, pwd, Role::STUDENT),
          gender(gender), grade(grade), className(cls), phone(phone) {}

    string roleName() const override { return "学生"; }

    string getGender() const { return gender; }
    string getGrade() const { return grade; }
    string getClassName() const { return className; }
    string getPhone() const { return phone; }
    void setPhone(const string& p) { phone = p; }
    void setGender(const string& g) { gender = g; }
    void setGrade(const string& g) { grade = g; }
    void setClassName(const string& c) { className = c; }
};

// 教师（班主任），负责一个班
class Teacher : public User {
    string className;  // 所辖班级

public:
    Teacher() {}
    Teacher(const string& id, const string& name, const string& pwd, const string& cls)
        : User(id, name, pwd, Role::TEACHER), className(cls) {}

    string roleName() const override { return "教师"; }
    string getClassName() const { return className; }
};

// 超级管理员
class Admin : public User {
public:
    Admin() {}
    Admin(const string& id, const string& name, const string& pwd)
        : User(id, name, pwd, Role::ADMIN) {}

    string roleName() const override { return "超级管理员"; }
};

// 课程
class Course {
    string code;  // 课程号
    string name;  // 课程名

public:
    Course() {}
    Course(const string& code, const string& name) : code(code), name(name) {}

    string getCode() const { return code; }
    string getName() const { return name; }
};

// 一条成绩记录：某个学生的某门课分数
class Score {
    string studentId;
    string courseCode;
    double value;

public:
    Score() : value(0) {}
    Score(const string& sid, const string& cid, double v)
        : studentId(sid), courseCode(cid), value(v) {}

    string getStudentId() const { return studentId; }
    string getCourseCode() const { return courseCode; }
    double getValue() const { return value; }
    void setValue(double v) { value = v; }
};

#endif

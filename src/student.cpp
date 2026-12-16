// 文件：student.cpp
// 模块：学生端查询 + 学业统计 + 数据导出 + 账号管理 + 权限管控 + 修改密码
// 组员：刘一琪（第 9 组）
// 说明：只使用 models.h / store.h 已提供的接口，不修改数据层，也不定义 main。
//       本文件按 C++11 标准编写，只依赖 STL。

#include "modules.h"
string protectPassword(const string&);
bool matches(const User&, const string&);
#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// 浮点总分比较容差，避免小数求和误差把同分学生拆成不同名次。
const double kTieEpsilon = 1e-9;

// 按学号查找学生，找不到返回空指针。
const Student* findStudentById(const DataStore& db, const std::string& studentId) {
    const std::vector<Student>& all = db.students();
    for (std::vector<Student>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getId() == studentId) {
            return &(*it);
        }
    }
    return 0;
}

// 统计某个学生已录入的成绩条数。
std::size_t countScoresByStudent(const DataStore& db, const std::string& studentId) {
    std::size_t count = 0;
    const std::vector<Score>& scores = db.scores();
    for (std::vector<Score>::const_iterator it = scores.begin(); it != scores.end(); ++it) {
        if (it->getStudentId() == studentId) {
            ++count;
        }
    }
    return count;
}

// 按课程号查找课程，找不到返回空指针。
const Course* findCourseByCode(const DataStore& db, const std::string& courseCode) {
    const std::vector<Course>& all = db.courses();
    for (std::vector<Course>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getCode() == courseCode) {
            return &(*it);
        }
    }
    return 0;
}

// 取课程显示名；课程表里没有该课程时退化为课程号，保证导出不崩溃。
std::string courseDisplayName(const DataStore& db, const std::string& courseCode) {
    const Course* course = findCourseByCode(db, courseCode);
    return course == 0 ? courseCode : course->getName();
}

// 查找某个学生在某门课上的第一条成绩记录；数据正常时每个学生每门课只有一条。
const Score* findScoreByStudentAndCourse(const DataStore& db,
                                         const std::string& studentId,
                                         const std::string& courseCode) {
    const std::vector<Score>& all = db.scores();
    for (std::vector<Score>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getStudentId() == studentId && it->getCourseCode() == courseCode) {
            return &(*it);
        }
    }
    return 0;
}

// 单科成绩转绩点：60 分及以上为 (成绩 - 50) / 10，低于 60 分为 0。
// 例：60 分 -> 1.0，80 分 -> 3.0，100 分 -> 5.0。
double scoreToGradePoint(double value) {
    if (value < 60.0) {
        return 0.0;
    }
    if (value > 100.0) {
        value = 100.0;
    }
    return (value - 50.0) / 10.0;
}

// 把学生个人信息按“字段：值”的格式写入流，个人信息查看和成绩报告共用。
void writeStudentProfile(std::ostream& out, const Student& student) {
    out << "学号：" << student.getId() << "\n"
        << "姓名：" << student.getName() << "\n"
        << "性别：" << student.getGender() << "\n"
        << "年级：" << student.getGrade() << "\n"
        << "班级：" << student.getClassName() << "\n"
        << "联系电话：" << student.getPhone() << "\n";
}

// 在 DataStore 中找到与传入登录对象对应的正式账号，角色和账号都要匹配。
User* findStoredUser(DataStore& db, const User& user) {
    const std::string& id = user.getId();
    const Role role = user.getRole();

    if (role == Role::STUDENT) {
        std::vector<Student>& all = db.students();
        for (std::vector<Student>::iterator it = all.begin(); it != all.end(); ++it) {
            if (it->getId() == id) {
                return &(*it);
            }
        }
    } else if (role == Role::TEACHER) {
        std::vector<Teacher>& all = db.teachers();
        for (std::vector<Teacher>::iterator it = all.begin(); it != all.end(); ++it) {
            if (it->getId() == id) {
                return &(*it);
            }
        }
    } else if (role == Role::ADMIN) {
        std::vector<Admin>& all = db.admins();
        for (std::vector<Admin>::iterator it = all.begin(); it != all.end(); ++it) {
            if (it->getId() == id) {
                return &(*it);
            }
        }
    }
    return 0;
}

// 判断某个账号是否已经存在（只在本角色列表中查重）。
template <typename T>
bool hasAccountId(const std::vector<T>& accounts, const std::string& id) {
    for (typename std::vector<T>::const_iterator it = accounts.begin();
         it != accounts.end(); ++it) {
        if (it->getId() == id) {
            return true;
        }
    }
    return false;
}

// 登录和重置密码只输入账号，三种角色之间也不能重号。
bool accountTaken(const DataStore& db, const std::string& id) {
    return id == "0" || hasAccountId(db.students(), id)
        || hasAccountId(db.teachers(), id) || hasAccountId(db.admins(), id);
}

}  // namespace

string courseNameOf(const DataStore& db, const string& code) {
    return courseDisplayName(db, code);
}

// —— 学生端查询 ——

// 返回该学生全部成绩的副本，保持 scores.txt 中的原始顺序。
std::vector<Score> getScoresByStudent(const DataStore& db,
                                      const std::string& studentId) {
    std::vector<Score> result;
    const std::vector<Score>& all = db.scores();
    for (std::vector<Score>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getStudentId() == studentId) {
            result.push_back(*it);
        }
    }
    return result;
}

// 筛选某个学生的单科成绩，支持导出单科成绩单。
std::vector<Score> getScoresByStudentAndCourse(const DataStore& db,
                                               const std::string& studentId,
                                               const std::string& courseCode) {
    std::vector<Score> result;
    const std::vector<Score>& all = db.scores();
    for (std::vector<Score>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getStudentId() == studentId && it->getCourseCode() == courseCode) {
            result.push_back(*it);
        }
    }
    return result;
}

// 总分；没有成绩时为 0。
double getStudentTotal(const DataStore& db, const std::string& studentId) {
    double total = 0.0;
    const std::vector<Score>& all = db.scores();
    for (std::vector<Score>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getStudentId() == studentId) {
            total += it->getValue();
        }
    }
    return total;
}

// 平均分；没有成绩时返回 0，避免除以 0。
double getStudentAverage(const DataStore& db, const std::string& studentId) {
    const std::size_t count = countScoresByStudent(db, studentId);
    if (count == 0) {
        return 0.0;
    }
    return getStudentTotal(db, studentId) / static_cast<double>(count);
}

// 个人绩点：各科绩点等权平均；没有成绩时返回 0。
double getStudentGPA(const DataStore& db, const std::string& studentId) {
    double sum = 0.0;
    std::size_t count = 0;
    const std::vector<Score>& all = db.scores();
    for (std::vector<Score>::const_iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getStudentId() == studentId) {
            sum += scoreToGradePoint(it->getValue());
            ++count;
        }
    }
    if (count == 0) {
        return 0.0;
    }
    return sum / static_cast<double>(count);
}

// 同班（className 相同）按总分降序排名。
// 采用竞赛排名：同分同名次，后续名次跳过（例如 1、1、3）。
// 学生不存在或没有任何成绩时返回 0；没有成绩的同班同学不参与排名。
int getClassRankByTotal(const DataStore& db, const std::string& studentId) {
    const Student* target = findStudentById(db, studentId);
    if (target == 0) {
        return 0;
    }
    if (countScoresByStudent(db, studentId) == 0) {
        return 0;
    }

    const std::string className = target->getClassName();
    const double targetTotal = getStudentTotal(db, studentId);
    const std::vector<Student>& allStudents = db.students();

    int higherCount = 0;
    for (std::vector<Student>::const_iterator it = allStudents.begin();
         it != allStudents.end(); ++it) {
        if (it->getId() == studentId) {
            continue;
        }
        if (it->getClassName() != className) {
            continue;
        }
        if (countScoresByStudent(db, it->getId()) == 0) {
            continue;
        }

        const double otherTotal = getStudentTotal(db, it->getId());
        if (otherTotal > targetTotal + kTieEpsilon) {
            ++higherCount;
        }
    }
    return higherCount + 1;
}

// 同班按平均分降序排名，口径与总分排名一致：并列同名次、后续名次跳过。
int getClassRankByAverage(const DataStore& db, const std::string& studentId) {
    const Student* target = findStudentById(db, studentId);
    if (target == 0) {
        return 0;
    }
    if (countScoresByStudent(db, studentId) == 0) {
        return 0;
    }

    const std::string className = target->getClassName();
    const double targetAverage = getStudentAverage(db, studentId);
    const std::vector<Student>& allStudents = db.students();

    int higherCount = 0;
    for (std::vector<Student>::const_iterator it = allStudents.begin();
         it != allStudents.end(); ++it) {
        if (it->getId() == studentId) {
            continue;
        }
        if (it->getClassName() != className) {
            continue;
        }
        if (countScoresByStudent(db, it->getId()) == 0) {
            continue;
        }

        const double otherAverage = getStudentAverage(db, it->getId());
        if (otherAverage > targetAverage + kTieEpsilon) {
            ++higherCount;
        }
    }
    return higherCount + 1;
}

// 同班单科排名：只比较同班、且该门课有成绩的学生；本人没有该科成绩时返回 0。
int getClassRankByCourse(const DataStore& db, const std::string& studentId,
                         const std::string& courseCode) {
    const Student* target = findStudentById(db, studentId);
    if (target == 0) {
        return 0;
    }
    const Score* targetScore = findScoreByStudentAndCourse(db, studentId, courseCode);
    if (targetScore == 0) {
        return 0;
    }

    const std::string className = target->getClassName();
    const std::vector<Student>& allStudents = db.students();

    int higherCount = 0;
    for (std::vector<Student>::const_iterator it = allStudents.begin();
         it != allStudents.end(); ++it) {
        if (it->getId() == studentId) {
            continue;
        }
        if (it->getClassName() != className) {
            continue;
        }

        const Score* otherScore = findScoreByStudentAndCourse(db, it->getId(), courseCode);
        if (otherScore == 0) {
            continue;
        }
        if (otherScore->getValue() > targetScore->getValue() + kTieEpsilon) {
            ++higherCount;
        }
    }
    return higherCount + 1;
}

// —— 个人信息查看与数据导出 ——

// 返回可直接输出的个人信息文本；学生不存在时返回空字符串。
std::string formatStudentProfile(const DataStore& db, const std::string& studentId) {
    const Student* student = findStudentById(db, studentId);
    if (student == 0) {
        return "";
    }
    std::ostringstream out;
    writeStudentProfile(out, *student);
    return out.str();
}

// 导出学生个人全部成绩报告。
// 学生存在且文件可以写入时返回 true；没有成绩时仍会生成报告，并在报告里写“暂无成绩”。
bool exportStudentReport(const DataStore& db, const std::string& studentId,
                         const std::string& path) {
    const Student* student = findStudentById(db, studentId);
    if (student == 0) {
        return false;
    }

    std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
    if (!out) {
        return false;
    }

    const std::vector<Score> scores = getScoresByStudent(db, studentId);

    out << "================ 学生成绩报告 ================\n";
    writeStudentProfile(out, *student);

    out << "\n================ 成绩明细 ================\n";
    if (scores.empty()) {
        out << "暂无已录入成绩。\n";
    } else {
        out << "课程号\t课程名\t成绩\n";
        out << std::fixed << std::setprecision(2);
        for (std::vector<Score>::const_iterator it = scores.begin(); it != scores.end(); ++it) {
            out << it->getCourseCode() << "\t"
                << courseDisplayName(db, it->getCourseCode()) << "\t"
                << it->getValue() << "\n";
        }
    }

    out << "\n================ 学业统计 ================\n";
    out << std::fixed << std::setprecision(2);
    out << "总分：" << getStudentTotal(db, studentId) << "\n";
    out << "平均分：" << getStudentAverage(db, studentId) << "\n";
    out << "绩点：" << getStudentGPA(db, studentId) << "\n";
    out << "班级总分排名：" << getClassRankByTotal(db, studentId) << "\n";
    out << "班级平均分排名：" << getClassRankByAverage(db, studentId) << "\n";

    out << "\n================ 单科排名 ================\n";
    if (scores.empty()) {
        out << "暂无。\n";
    } else {
        for (std::vector<Score>::const_iterator it = scores.begin(); it != scores.end(); ++it) {
            out << it->getCourseCode() << "\t"
                << courseDisplayName(db, it->getCourseCode()) << "\t"
                << getClassRankByCourse(db, studentId, it->getCourseCode()) << "\n";
        }
    }

    out << "\n说明：绩点为各科绩点的等权平均；单科成绩 60 分及以上时绩点为 (成绩-50)/10，"
        << "低于 60 分为 0。\n";

    out.close();
    return !out.fail();
}

// 导出学生个人单科成绩报告；学生、成绩记录不存在或文件无法写入时返回 false。
bool exportStudentCourseReport(const DataStore& db, const std::string& studentId,
                               const std::string& courseCode, const std::string& path) {
    const Student* student = findStudentById(db, studentId);
    if (student == 0) {
        return false;
    }

    const std::vector<Score> scores = getScoresByStudentAndCourse(db, studentId, courseCode);
    if (scores.empty()) {
        return false;
    }

    std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
    if (!out) {
        return false;
    }

    out << "================ 学生单科成绩报告 ================\n";
    writeStudentProfile(out, *student);
    out << "\n================ 单科成绩 ================\n";
    out << "课程号：" << courseCode << "\n";
    out << "课程名：" << courseDisplayName(db, courseCode) << "\n";
    out << std::fixed << std::setprecision(2);
    out << "成绩：" << scores.front().getValue() << "\n";
    out << "班级单科排名：" << getClassRankByCourse(db, studentId, courseCode) << "\n";

    out.close();
    return !out.fail();
}

// —— 账号管理（以下函数只修改内存中的 DataStore，持久化由调用方统一 save）——

// 学号为空或已存在时返回 false，否则加入学生列表。
bool addStudent(DataStore& db, const Student& s) {
    const std::string id = s.getId();
    if (id.empty()) {
        return false;
    }
    if (accountTaken(db, id)) {
        return false;
    }
    string encoded=protectPassword(s.getPassword());
    if (encoded.empty()) return false;
    db.students().push_back(s);
    db.students().back().setPassword(encoded);
    return true;
}

// 删除学生，并同时清理该学号对应的全部成绩。
bool removeStudent(DataStore& db, const std::string& id) {
    std::vector<Student>& all = db.students();
    bool found = false;
    for (std::vector<Student>::iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getId() == id) {
            all.erase(it);
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }

    std::vector<Score>& scores = db.scores();
    scores.erase(std::remove_if(scores.begin(), scores.end(),
                                [&id](const Score& score) {
                                    return score.getStudentId() == id;
                                }),
                 scores.end());
    return true;
}

// 工号为空或已存在时返回 false，否则加入教师列表。
bool addTeacher(DataStore& db, const Teacher& t) {
    const std::string id = t.getId();
    if (id.empty()) {
        return false;
    }
    if (accountTaken(db, id)) {
        return false;
    }
    string encoded=protectPassword(t.getPassword());
    if (encoded.empty()) return false;
    db.teachers().push_back(t);
    db.teachers().back().setPassword(encoded);
    return true;
}

// 删除教师账号；班级和成绩数据不属于教师账号本身，因此不在这里删除。
bool removeTeacher(DataStore& db, const std::string& id) {
    std::vector<Teacher>& all = db.teachers();
    for (std::vector<Teacher>::iterator it = all.begin(); it != all.end(); ++it) {
        if (it->getId() == id) {
            all.erase(it);
            return true;
        }
    }
    return false;
}

// 在三种角色中按学生、教师、管理员顺序查找账号并重置密码。
// 按接口约定假定不同角色的账号 ID 不会重复。
bool resetPassword(DataStore& db, const std::string& id, const std::string& newPwd) {
    if (id.empty() || newPwd.empty() || newPwd.find("!off!") == 0 || newPwd.find_first_of("|\r\n") != string::npos) {
        return false;
    }

    string encoded=protectPassword(newPwd);
    if (encoded.empty()) return false;
    std::vector<Student>& students = db.students();
    for (std::vector<Student>::iterator it = students.begin(); it != students.end(); ++it) {
        if (it->getId() == id) {
            it->setPassword((it->getPassword().find("!off!") == 0 ? "!off!" : "") + encoded);
            return true;
        }
    }

    std::vector<Teacher>& teachers = db.teachers();
    for (std::vector<Teacher>::iterator it = teachers.begin(); it != teachers.end(); ++it) {
        if (it->getId() == id) {
            it->setPassword((it->getPassword().find("!off!") == 0 ? "!off!" : "") + encoded);
            return true;
        }
    }

    std::vector<Admin>& admins = db.admins();
    for (std::vector<Admin>::iterator it = admins.begin(); it != admins.end(); ++it) {
        if (it->getId() == id) {
            it->setPassword((it->getPassword().find("!off!") == 0 ? "!off!" : "") + encoded);
            return true;
        }
    }

    return false;
}

// —— 权限管控 ——

// 学生：query；教师：query、score；管理员：query、score、manage。
bool checkPermission(Role role, const std::string& action) {
    if (role == Role::STUDENT) {
        return action == "query";
    }
    if (role == Role::TEACHER) {
        return action == "query" || action == "score";
    }
    if (role == Role::ADMIN) {
        return action == "query" || action == "score" || action == "manage";
    }
    return false;
}

// —— 修改自己密码 ——

// 旧密码不匹配或新密码为空时返回 false。
// 成功时同时更新传入的登录对象和 DataStore 中的正式账号，并保存到 data 目录；
// 若保存失败，则回滚内存密码，避免出现“内存已改、磁盘未改”的不一致。
bool changePassword(DataStore& db, User& user, const std::string& oldPwd,
                    const std::string& newPwd) {
    if (!matches(user,oldPwd)) {
        return false;
    }
    if (newPwd.empty() || newPwd.find("!off!") == 0 || newPwd.find_first_of("|\r\n") != string::npos) {
        return false;
    }

    User* storedUser = findStoredUser(db, user);

    // 登录对象可能只是登录时拷贝的一份 User 子类；真正要持久化的账号在 db 中。
    if (!storedUser || !matches(*storedUser,oldPwd)) return false;
    string encoded=protectPassword(newPwd);
    if (encoded.empty()) return false;
    string original=storedUser->getPassword();
    if (storedUser != &user) {
        storedUser->setPassword(encoded);
    }
    user.setPassword(encoded);

    if (!db.save("data")) {
        if (storedUser != 0) {
            storedUser->setPassword(original);
        }
        user.setPassword(original);
        return false;
    }
    return true;
}

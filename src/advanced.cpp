
#include "app.h"
#include <fstream>
#include <algorithm>
#include <iomanip>

User *login(DataStore &db, const string &id, const string &pwd) {
	for (auto &s : db.students()) {
		if (s.getId() == id && s.checkPassword(pwd)) {
			return &s;
		}
	}
	for (auto &t : db.teachers()) {
		if (t.getId() == id && t.checkPassword(pwd)) {
			return &t;
		}
	}
	for (auto &a : db.admins()) {
		if (a.getId() == id && a.checkPassword(pwd)) {
			return &a;
		}
	}
	return nullptr;
}

string courseNameOf(const DataStore &db, const string &courseCode) {
	for (const auto &c : db.courses()) {
		if (c.getCode() == courseCode) {
			return c.getName();
		}
	}
	return courseCode;
}

vector<Score> getScoresByStudent(const DataStore &db, const string &studentId) {
	vector<Score> res;
	for (const auto &sc : db.scores()) {
		if (sc.getStudentId() == studentId) {
			res.push_back(sc);
		}
	}
	return res;
}

double getStudentTotal(const DataStore &db, const string &studentId) {
	double sum = 0.0;
	auto vec = getScoresByStudent(db, studentId);
	for (const auto &s : vec) {
		sum += s.getValue();
	}
	return sum;
}

double getStudentAverage(const DataStore &db, const string &studentId) {
	auto vec = getScoresByStudent(db, studentId);
	if (vec.empty())
		return 0.0;
	double sum = 0.0;
	for (const auto &s : vec) {
		sum += s.getValue();
	}
	return sum / vec.size();
}

int getClassRankByTotal(const DataStore &db, const string &studentId) {
	// 先找该学生，拿到班级
	string targetClass;
	bool foundStu = false;
	for (const auto &stu : db.students()) {
		if (stu.getId() == studentId) {
			targetClass = stu.getClassName();
			foundStu = true;
			break;
		}
	}
	if (!foundStu)
		return -1;

	vector<pair<double, string>> classTotal;
	for (const auto &stu : db.students()) {
		if (stu.getClassName() == targetClass) {
			double t = getStudentTotal(db, stu.getId());
			classTotal.emplace_back(t, stu.getId());
		}
	}
	// 降序排序
	sort(classTotal.begin(), classTotal.end(),
	[](const pair<double, string> &a, const pair<double, string> &b) {
		return a.first > b.first;
	});
	int rk = 1;
	for (auto &item : classTotal) {
		if (item.second == studentId) {
			return rk;
		}
		rk++;
	}
	return -1;
}

vector<Student> searchStudents(const DataStore &db, const string &className, const string &keyword) {
	vector<Student> out;
	for (const auto &s : db.students()) {
		if (s.getClassName() != className)
			continue;
		if (keyword.empty()) {
			out.push_back(s);
		} else {
			if (s.getId().find(keyword) != string::npos || s.getName().find(keyword) != string::npos) {
				out.push_back(s);
			}
		}
	}
	return out;
}

bool editStudentInfo(DataStore &db, const string &id, const string &field, const string &value) {
	for (auto &s : db.students()) {
		if (s.getId() == id) {
			if (field == "phone") {
				s.setPhone(value);
				return true;
			} else if (field == "className") {
				s.setClassName(value);
				return true;
			} else if (field == "grade") {
				s.setGrade(value);
				return true;
			} else if (field == "gender") {
				s.setGender(value);
				return true;
			}
		}
	}
	return false;
}

bool setScore(DataStore &db, const string &studentId, const string &courseCode, double value) {
	if (value < 0 || value > 100)
		return false;
	auto &scVec = db.scores();
	for (auto &sc : scVec) {
		if (sc.getStudentId() == studentId && sc.getCourseCode() == courseCode) {
			sc.setValue(value);
			return true;
		}
	}
	// 不存在，新增成绩记录
	scVec.emplace_back(studentId, courseCode, value);
	return true;
}

vector<RankItem> rankByTotal(const DataStore &db, const string &className) {
	vector<RankItem> list;
	for (const auto &stu : db.students()) {
		if (stu.getClassName() == className) {
			RankItem ri;
			ri.studentId = stu.getId();
			ri.name = stu.getName();
			ri.total = getStudentTotal(db, stu.getId());
			list.push_back(ri);
		}
	}
	sort(list.begin(), list.end(), [](const RankItem & a, const RankItem & b) {
		return a.total > b.total;
	});
	// 填充rank
	for (int i = 0; i < (int)list.size(); i++) {
		list[i].rank = i + 1;
	}
	return list;
}

ClassStats calcClassStats(const DataStore &db, const string &className, const string &courseCode) {
	ClassStats st;
	vector<double> scores;
	// 遍历班级所有学生
	for (const auto &stu : db.students()) {
		if (stu.getClassName() != className)
			continue;
		// 找该学生这门课成绩
		for (const auto &sc : db.scores()) {
			if (sc.getStudentId() == stu.getId() && sc.getCourseCode() == courseCode) {
				scores.push_back(sc.getValue());
				break;
			}
		}
	}
	if (scores.empty())
		return st;

	double sum = 0;
	st.max = -1;
	st.min = 101;
	st.passCount = 0;
	st.failCount = 0;
	for (auto v : scores) {
		sum += v;
		if (v > st.max)
			st.max = v;
		if (v < st.min)
			st.min = v;
		if (v >= 60)
			st.passCount++;
		else
			st.failCount++;
	}
	st.avg = sum / scores.size();
	st.passRate = static_cast<double>(st.passCount) / scores.size();
	return st;
}

bool exportClassReport(const DataStore &db, const string &className, const string &path) {
	ofstream f(path);
	if (!f.is_open())
		return false;
	auto stus = searchStudents(db, className, "");
	f << "班级:" << className << "\n";
	f << "学号|姓名|总分|排名\n";
	auto rankList = rankByTotal(db, className);
	for (auto &ri : rankList) {
		f << ri.studentId << "|" << ri.name << "|"
		  << fixed << setprecision(1) << ri.total << "|" << ri.rank << "\n";
	}
	f.close();
	return true;
}

void studentMenu(DataStore &db, Student &stu) {
	// 菜单逻辑，这里只占位，具体交互main调用方实现
}

void teacherMenu(DataStore &db, Teacher &tea) {

}

void adminMenu(DataStore &db, Admin &adm) {

}

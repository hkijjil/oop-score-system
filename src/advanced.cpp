#include "app.h"

#include <fstream>
#include <algorithm>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <iostream>

bool addCourse(DataStore &db, const Course &c) {
	auto &cs = db.courses();
	for (const auto &item : cs) {
		if (item.getCode() == c.getCode()) {
			return false;
		}
	}
	cs.push_back(c);
	return true;
}

bool removeCourse(DataStore &db, const string &code) {
	bool foundCourse = false;
	auto &cs = db.courses();
	for (auto it = cs.begin(); it != cs.end(); ) {
		if (it->getCode() == code) {
			it = cs.erase(it);
			foundCourse = true;
		} else {
			++it;
		}
	}

	auto &scs = db.scores();
	for (auto it = scs.begin(); it != scs.end(); ) {
		if (it->getCourseCode() == code) {
			it = scs.erase(it);
		} else {
			++it;
		}
	}
	return foundCourse;
}

bool removeScore(DataStore &db, const string &studentId, const string &courseCode) {
	auto &scs = db.scores();
	for (auto it = scs.begin(); it != scs.end(); ) {
		if (it->getStudentId() == studentId && it->getCourseCode() == courseCode) {
			scs.erase(it);
			return true;
		} else {
			++it;
		}
	}
	return false;
}

bool importScores(DataStore &db, const string &path) {
	ifstream fin(path);
	if (!fin.is_open()) {
		cerr << "无法打开导入文件：" << path << endl;
		return false;
	}
	string line;
	int okCnt = 0;
	while (getline(fin, line)) {
		size_t p1 = line.find('|');
		size_t p2 = line.find('|', p1 + 1);
		if (p1 == string::npos || p2 == string::npos) {
			cerr << "格式错误跳过行：" << line << endl;
			continue;
		}
		string sid = line.substr(0, p1);
		string cid = line.substr(p1 + 1, p2 - p1 - 1);
		string valStr = line.substr(p2 + 1);

		double scoreVal;
		istringstream iss(valStr);
		if (!(iss >> scoreVal)) {
			cerr << "分数解析失败跳过行：" << line << endl;
			continue;
		}
		if (scoreVal < 0 || scoreVal > 100) {
			cerr << "分数越界(0?100)跳过行：" << line << endl;
			continue;
		}
		setScore(db, sid, cid, scoreVal);
		okCnt++;
	}
	fin.close();
	return okCnt > 0;
}

bool exportStudentReport(const DataStore &db, const string &studentId, const string &path) {
	ofstream fout(path);
	if (!fout.is_open()) {
		cerr << "无法创建导出文件：" << path << endl;
		return false;
	}
	const Student *targetStu = nullptr;
	for (const auto &s : db.students()) {
		if (s.getId() == studentId) {
			targetStu = &s;
			break;
		}
	}
	if (!targetStu) {
		fout.close();
		return false;
	}

	vector<Score> stuScores = getScoresByStudent(db, studentId);
	double total = getStudentTotal(db, studentId);
	double avg = getStudentAverage(db, studentId);

	fout << "学号：" << targetStu->getId() << endl;
	fout << "姓名：" << targetStu->getName() << endl;
	fout << "班级：" << targetStu->getClassName() << endl;
	fout << "----------课程成绩----------" << endl;
	for (const auto &sc : stuScores) {
		string cName = courseNameOf(db, sc.getCourseCode());
		fout << cName << "(" << sc.getCourseCode() << ")：" << fixed << setprecision(1) << sc.getValue() << endl;
	}
	fout << "----------------------------" << endl;
	fout << "总分：" << fixed << setprecision(1) << total << endl;
	fout << "平均分：" << fixed << setprecision(1) << avg << endl;
	fout.close();
	return true;
}

void logAction(const string &userId, const string &roleName, const string &action, const string &detail) {
	ofstream fout("data/logs.txt", ios::app);
	if (!fout.is_open()) {
		cerr << "日志文件打开失败" << endl;
		return;
	}
	time_t now = time(nullptr);
	tm *t = localtime(&now);
	fout << setfill('0')
	     << setw(4) << (t->tm_year + 1900) << "-"
	     << setw(2) << (t->tm_mon + 1) << "-"
	     << setw(2) << t->tm_mday << "|"
	     << setw(2) << t->tm_hour << ":"
	     << setw(2) << t->tm_min << ":"
	     << setw(2) << t->tm_sec << "|"
	     << userId << "|"
	     << roleName << "|"
	     << action << "|"
	     << detail << endl;
	fout.close();
}

void showClassChart(const DataStore &db, const string &className, const string &courseCode) {
	int seg[5] = {0, 0, 0, 0, 0};
	vector<double> validScores;

	auto allStu = searchStudents(db, className, "");
	for (const auto &stu : allStu) {
		for (const auto &sc : db.scores()) {
			if (sc.getStudentId() == stu.getId() && sc.getCourseCode() == courseCode) {
				double v = sc.getValue();
				validScores.push_back(v);
				if (v < 60)
					seg[0]++;
				else if (v < 70)
					seg[1]++;
				else if (v < 80)
					seg[2]++;
				else if (v < 90)
					seg[3]++;
				else
					seg[4]++;
			}
		}
	}

	cout << "=====课程分数分布柱状图=====" << endl;
	cout << "0?59   : " << string(seg[0], '#') << " (" << seg[0] << "人)" << endl;
	cout << "60?69  : " << string(seg[1], '#') << " (" << seg[1] << "人)" << endl;
	cout << "70?79  : " << string(seg[2], '#') << " (" << seg[2] << "人)" << endl;
	cout << "80?89  : " << string(seg[3], '#') << " (" << seg[3] << "人)" << endl;
	cout << "90?100 : " << string(seg[4], '#') << " (" << seg[4] << "人)" << endl;

	if (validScores.empty()) {
		cout << "该班级该课程暂无成绩数据" << endl;
		return;
	}
	double maxv = *max_element(validScores.begin(), validScores.end());
	double minv = *min_element(validScores.begin(), validScores.end());
	double sumv = 0;
	int pass = 0;
	for (auto s : validScores) {
		sumv += s;
		if (s >= 60)
			pass++;
	}
	double avgv = sumv / validScores.size();
	double passRate = 100.0 * pass / validScores.size();
	int failCnt = validScores.size() - pass;

	cout << "最高分:" << fixed << setprecision(1) << maxv
	     << " 最低分:" << minv
	     << " 平均分:" << avgv << endl;
	cout << "及格率:" << passRate << "% 不及格人数:" << failCnt << endl;
}

vector<string> getFailingStudents(const DataStore &db, const string &className) {
	vector<string> res;
	auto allStu = searchStudents(db, className, "");
	for (const auto &stu : allStu) {
		bool hasFail = false;
		for (const auto &sc : db.scores()) {
			if (sc.getStudentId() == stu.getId() && sc.getValue() < 60) {
				hasFail = true;
				break;
			}
		}
		if (hasFail) {
			res.push_back(stu.getName());
		}
	}
	sort(res.begin(), res.end());
	auto last = unique(res.begin(), res.end());
	res.erase(last, res.end());
	return res;
}

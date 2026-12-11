// store.h —— 数据仓库：负责把 data 目录下的 txt 读进内存、写回磁盘
// 文件格式统一用竖线分隔，一行一条记录，方便手改和排查
#ifndef STORE_H
#define STORE_H

#include "models.h"
#include <string>
#include <vector>

using namespace std;

class DataStore {
public:
    // 从 dir 目录读取全部数据文件，成功返回 true
    bool load(const string& dir);
    // 写回 dir 目录（目录必须已存在）
    bool save(const string& dir) const;

    vector<Student>& students() { return students_; }
    vector<Teacher>& teachers() { return teachers_; }
    vector<Admin>& admins() { return admins_; }
    vector<Course>& courses() { return courses_; }
    vector<Score>& scores() { return scores_; }

    // const 版本：只读访问时用
    const vector<Student>& students() const { return students_; }
    const vector<Teacher>& teachers() const { return teachers_; }
    const vector<Admin>& admins() const { return admins_; }
    const vector<Course>& courses() const { return courses_; }
    const vector<Score>& scores() const { return scores_; }

private:
    vector<Student> students_;
    vector<Teacher> teachers_;
    vector<Admin> admins_;
    vector<Course> courses_;
    vector<Score> scores_;
};

#endif

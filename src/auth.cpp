// auth.cpp —— 登录验证
#include "app.h"

User* login(DataStore& db, const string& id, const string& pwd) {
    for (auto& s : db.students())
        if (s.getId() == id && s.getPassword().find("!off!") != 0 && s.checkPassword(pwd)) return &s;

    for (auto& t : db.teachers())
        if (t.getId() == id && t.getPassword().find("!off!") != 0 && t.checkPassword(pwd)) return &t;

    for (auto& a : db.admins())
        if (a.getId() == id && a.checkPassword(pwd)) return &a;

    return nullptr;
}

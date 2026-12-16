// auth.cpp —— 登录验证
#include "app.h"

#include <windows.h>
#include <bcrypt.h>

static string hexText(const unsigned char* bytes, size_t count) {
    const string digits="0123456789abcdef";
    string text;
    for (size_t i=0;i<count;++i) {
        text+=digits[bytes[i]>>4];
        text+=digits[bytes[i]&15];
    }
    return text;
}

// 保存随机盐和派生值，使用系统自带的密码算法。
static string derive(const string& pwd, const string& salt) {
    BCRYPT_ALG_HANDLE h=nullptr;
    if (BCryptOpenAlgorithmProvider(&h,BCRYPT_SHA256_ALGORITHM,nullptr,
                                    BCRYPT_ALG_HANDLE_HMAC_FLAG)<0) return "";
    unsigned char key[32];
    NTSTATUS status=BCryptDeriveKeyPBKDF2(h,(PUCHAR)pwd.data(),pwd.size(),
        (PUCHAR)salt.data(),salt.size(),600000,key,sizeof(key),0);
    BCryptCloseAlgorithmProvider(h,0);
    if (status<0) return "";
    return "pbkdf2$"+salt+"$"+hexText(key,sizeof(key));
}

string protectPassword(const string& pwd) {
    unsigned char salt[16];
    if (pwd.empty() || BCryptGenRandom(nullptr,salt,sizeof(salt),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)
        return "";
    return derive(pwd,hexText(salt,sizeof(salt)));
}

bool matches(const User& user,const string& pwd) {
    string saved=user.getPassword();
    if (saved.empty() || saved.find("!off!")==0) return false;
    if (saved.find("pbkdf2$")!=0) return user.checkPassword(pwd);
    return saved==derive(pwd,saved.substr(7,32));
}

User* login(DataStore& db, const string& id, const string& pwd) {
    for (auto& s : db.students())
        if (s.getId() == id && matches(s,pwd)) return &s;

    for (auto& t : db.teachers())
        if (t.getId() == id && matches(t,pwd)) return &t;

    for (auto& a : db.admins())
        if (a.getId() == id && matches(a,pwd)) return &a;

    return nullptr;
}

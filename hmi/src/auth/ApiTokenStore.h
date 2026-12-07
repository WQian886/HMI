// ============================================================================
// 阶段 G · G3 · API Token(公共层)
//
// 文件职责:给"远程写"(REST / OPC UA)配一把【可吊销、可过期、可审计】的钥匙。
//
// ===== 为什么不能直接用"用户名 + 密码"当 Bearer Token =====
//
//   规划文档写的是 "Bearer Token 用 UserManager(B 阶段)",但 B 阶段只有
//   authenticate(name, plainPassword) —— 那是"给人登录用的密码"。
//   把密码塞进 Authorization 头有三个问题:
//     ① 密码会【反复】在网络上出现(每次请求一次),日志/代理/抓包里全是它
//     ② 没法单独吊销:密码一改,所有客户端同时失效(没法只掐掉一个第三方)
//     ③ 没法过期:集成商的脚本拿着密码能用一年
//   ⇒ 单独一套 token:明文只给客户端一次,服务端只存【哈希】,
//     可以一个一个吊销、可以设有效期、可以一个用户挂好几把(不同的集成商一把)。
//
// ===== 安全设计(与 UserStore 的密码同源) =====
//
//   · 明文 token 用 32 字节随机(256 bit)→ hex 64 字符
//   · 存的是 SHA256(salt + token) 的哈希,salt 每把 token 一份
//     ⇒ 跟密码用同一套构造(auth/PasswordHasher.h),不另发明一套
//   · 服务端【永远不存明文】:丢了明文只能重发一把,不能找回
//   · 比对是常数时间的吗?—— 跟密码一样,现在不是(B6 阶段一起升级)
//
// ===== 查找为什么要遍历 =====
//
//   哈希依赖 salt,salt 每把 token 不同 ⇒ 没法"用 token 算出哈希再查表"。
//   只能逐把试。token 数量是【用户数 × 每人的几把】,量级几十,
//   每次 SHA256 一遍,微秒级 —— 不值得为了这个引入索引表。
//
// 关联:src/rest/RestAuth.h(校验),src/auth/UserStore.h(同形态的存储先例),
//      src/util/Paths.h(数据目录)
// ============================================================================

#pragma once

#include <QList>
#include <QString>

namespace qwhmi::auth {

// 一把 token(服务端侧的记录)
struct ApiToken {
    QString id;            // 公开 id(审计/吊销时定位用),不敏感
    QString userName;      // 属于谁
    QString tokenHash;     // SHA256(salt + token) 的 hex
    QString salt;          // 16 字节随机 hex
    qint64  createdAtMs = 0;
    qint64  expiresAtMs = 0;   // 0 = 永不过期
    bool    revoked = false;   // 吊销

    bool expired(qint64 nowMs) const {
        return expiresAtMs > 0 && nowMs >= expiresAtMs;
    }
};

// 签发结果:明文只在这里出现一次
struct IssuedApiToken {
    QString token;   // ★ 明文 —— 交给客户端,服务端不存
    QString hash;    // 要存进表里的哈希
    QString salt;
};

// 签发一把新 token(明文 32 字节随机 → hex)
IssuedApiToken issueApiToken();

// 用明文 token 在表里找对应的那把。
//
// 返回 nullptr 时,whyNot 会说明为什么(缺 token / 不存在 / 已吊销 / 已过期 /
// 用户没了 / 用户被禁用)—— ★ 区分这些很重要:
//   "token 过期"该让客户端【换一把】,"token 不存在"该让客户端【检查配置】,
//   两者都回一句 401 的话,客户端没法自己恢复。
//
// ★★ 返回的指针【指向 tokens 里的那个元素】,不是拷贝 ——
//   所以调用方必须保证那个列表【在用指针期间还活着】。
//   传临时量(findApiToken({rec}, ...))是最容易踩的版本:
//   语句一结束列表就析构了,拿到的指针是野的,而症状会跑到
//   完全不相干的地方(读它上面的 QString 会炸在 Qt 内部的断言里),
//   离病根十万八千里。
//   ⇒ 要用返回值,就把它存进一个【有名】的变量再传进去。
const ApiToken* findApiToken(const QList<ApiToken>& tokens,
                             const QString& plainToken,
                             qint64 nowMs,
                             QString* whyNot = nullptr);

class ApiTokenStore {
public:
    // 默认路径:<appDataDir()>/api_tokens.json
    static QString defaultFilePath();

    // 存 / 读(与 UserStore 同形态:手写 JSON,不复用 Project 那套 schema)
    static bool save(const QList<ApiToken>& tokens, const QString& filePath = {});
    static QList<ApiToken> load(const QString& filePath = {});

    // 仅辅助测试:序列化 / 反序列化(不碰文件)
    static QString toJsonString(const QList<ApiToken>& tokens);
    static QList<ApiToken> fromJsonString(const QString& json, bool* ok = nullptr);
};

} // namespace qwhmi::auth

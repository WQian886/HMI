// ============================================================================
// 阶段 G · G2/G3 · REST 业务处理(公共层)
//
// 文件职责:把"一次 API 调用"变成"一个 HTTP 状态码 + 一份 JSON"。
//   —— 【不含 socket】。监听端口、解析 HTTP 报文是 RestServer 的事。
//
// ★ 为什么把这两件事分开 =====
//
//   RestApi 里的每一个函数都能【不开端口、不发报文】直接调 ——
//   所以判据(测试)可以用最直接的方式打:
//       ApiResponse r = api.listTags(QUrlQuery());
//       QCOMPARE(r.status, 200);
//   而 RestServer 只是把这些函数挂到 URL 上。
//
//   反过来(把 socket 也塞进 RestApi)的话,每条判据都得先起一个端口、
//   发一个真 HTTP 请求 —— 慢、脆,而且"请求没到"和"处理错了"分不开。
//   这跟本仓库一贯的做法一致:判据在公共层,hmi.cpp 只做接线。
//
// ★ 为什么写端点要走 src/plc/VariableWriteRequest.h 那道闸 =====
//
//   不走的话,REST 写就是【第二条写通道】,而闸有两份 ——
//   画面上写不进的值,接口能写进去;画面上被拒的值,接口不拒。
//   现场表现:"操作员说这个点位不让写,脚本一写就进去了。"
//   ⇒ 所有写通道共用同一道闸(闸本身在 VariableWriteRequest 里)。
//
// 关联:src/rest/RestServer.cpp, src/rest/RestAuth.h, src/rest/RestQuery.h,
//      src/plc/VariableWriteRequest.h, src/auth/ApiTokenStore.h
// ============================================================================

#pragma once

#include "auth/ApiTokenStore.h"
#include "auth/Role.h"
#include "plc/VariableWriteRequest.h"
#include "rest/RestAuth.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QUrlQuery>

class Variable;
class VariableManager;
class AlarmManager;

namespace qwhmi::history {
class AlarmRecorder;
}

namespace qwhmi::auth {
class UserManager;
}

namespace qwhmi::rest {

// ===== 一个 API 调用的结果 =====
struct ApiResponse {
    int       status = 200;    // HTTP 状态码
    QJsonValue body;           // object 或 array(错误时是 {"error":{...}})

    bool isError() const { return status >= 400; }

    static ApiResponse okObject(const QJsonObject& o);
    static ApiResponse okArray(const QJsonArray& a);
    static ApiResponse error(int status, const QString& code, const QString& message);
};

// ===== 业务处理本体 =====
class RestApi {
public:
    RestApi(VariableManager* vars,
            AlarmManager* alarms,
            qwhmi::history::AlarmRecorder* recorder,
            qwhmi::auth::UserManager* users);
    ~RestApi();

    // ===== token 表 =====
    //
    // 为什么不每次请求都读盘:token 表几十条,每请求读一次 JSON 是纯浪费;
    // 但也不能只在启动时读一次 —— 那就意味着"管理员吊销了一把 token,
    // 正在跑的客户端还能再用半小时"(而且 HMI 里还没这个界面)。
    // ⇒ 每次请求前【按需重读】:load() 是读一个小 JSON,量级微秒。
    void   setTokenFilePath(const QString& path);
    QString tokenFilePath() const { return tokenFilePath_; }

    // 从磁盘重读 token 表。返回 false = 文件坏了(当空表处理,但要记日志)
    bool reloadTokens();
    // 当前内存里的 token 表(只读)
    const QList<qwhmi::auth::ApiToken>& tokens() const { return tokens_; }
    // 测试用:直接塞一张表进内存(不落盘),并关掉"每次请求自动重读"
    void setTokensForTesting(const QList<qwhmi::auth::ApiToken>& t) {
        tokens_ = t;
        autoReloadTokens_ = false;
    }
    // 自动重读开关(默认开)。关掉之后 token 表只在显式 reloadTokens() 时才更新。
    void setAutoReloadTokens(bool on) { autoReloadTokens_ = on; }

    // ===== 只读端点(不需要 token) =====

    // GET /api/v1/health
    ApiResponse health();

    // GET /api/v1/tags
    ApiResponse listTags(const QUrlQuery& query);

    // GET /api/v1/tags/<name>
    ApiResponse getTag(const QString& name);

    // GET /api/v1/alarms
    //   ?from=...&to=...&limit=...&level=...&area=...
    ApiResponse listAlarms(const QUrlQuery& query);

    // GET /api/v1/alarms/active
    ApiResponse listActiveAlarms();

    // ===== 写端点(需要 Bearer token) =====

    // POST /api/v1/tags/<name>/value
    //   body: {"value": 123}
    ApiResponse writeTagValue(const QString& name,
                              const QByteArray& body,
                              const QString& authorizationHeader);

    // ===== token 端点 =====

    // POST /api/v1/auth/token
    //   body: {"username":"...","password":"...","expires_in_seconds":86400}
    //   → 201 {"token":"明文","token_id":"...","user":"...","role":"...","expires_at":...}
    ApiResponse issueToken(const QByteArray& body);

    // GET /api/v1/auth/tokens   (需要 token)
    //   只列【调用者自己】的 token(不列别人的)
    ApiResponse listMyTokens(const QString& authorizationHeader);

    // POST /api/v1/auth/token/revoke   (需要 token)
    //   body: {"token_id":"..."}
    //   只能吊销自己的;Admin 可以吊销任何人的
    ApiResponse revokeToken(const QByteArray& body,
                            const QString& authorizationHeader);

private:
    // 内部:做一次鉴权(顺带把 token 表重读一遍)
    struct Authed {
        bool ok = false;
        qwhmi::rest::AuthOutcome outcome;
    };
    Authed authenticate(const QString& authorizationHeader);

    // 内部:把 writeVariable 的闸翻成 HTTP 状态码 + 错误码
    ApiResponse writeGateError(const QString& name,
                               const qwhmi::plc::WriteOutcome& out) const;

    VariableManager* vars_ = nullptr;
    AlarmManager* alarms_ = nullptr;
    qwhmi::history::AlarmRecorder* recorder_ = nullptr;
    qwhmi::auth::UserManager* users_ = nullptr;

    QString tokenFilePath_;
    QList<qwhmi::auth::ApiToken> tokens_;

    // 自动重读:每次鉴权前看一次文件有没有变(mtime + size),
    // 变了才真读。没变就不读 —— 一个请求读一次 JSON 是白花的开销。
    bool    autoReloadTokens_ = true;
    bool    tokenFileKnown_ = false;      // 见过这个文件吗(用来区分"没变"和"第一次")
    qint64  lastTokenMtime_ = 0;
    qint64  lastTokenSize_  = 0;
};

} // namespace qwhmi::rest

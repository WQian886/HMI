// ============================================================================
// 阶段 G · G3 · REST 鉴权(公共层)
//
// 文件职责:把一次 HTTP 请求的 Authorization 头,变成
//   "谁在写 / 他是什么角色 / 这次请求凭什么被放行"。
//
// ===== 为什么 401 和 403 要分开 =====
//
//   401 Unauthorized —— 你没证明你是谁(token 没带 / 错了 / 过期了 / 被吊销)
//   403 Forbidden    —— 你是谁已经说清楚了,但你不能干这事
//   (或者:token 有效,但那个账号被禁用了)
//
//   客户端拿到这两个码要做的事完全不同:
//     401 → "去换一把 token"(或者提醒人重新登录)
//     403 → "别试了,这个人现在没权限"(再试一百次也一样)
//   混成一个 401,客户端就会陷入"无限重试",而 403 场景下
//   每次重试都在服务端留下一次审计噪音。
//
// ===== 为什么每种失败都要有独立的 reasonCode =====
//
//   规划文档只要求"写接口需要 token"。但【拒绝】的原因至少有 6 种:
//     missing_token / not_bearer / empty_token / unknown_token
//     revoked / expired
//   如果一律回 401 + 一句"未授权",客户端就只能干瞪眼:
//     "token 过期了"该换一把;"token 打错了"该改配置;
//     "token 被吊销了"该找管理员 —— 三种情况的处置完全不同。
//   ⇒ reasonCode 给机器看(message 给看),两边都不猜。
//
// ★ 跟"用户密码"的关系 =====
//
//   这里【不】拿用户名 + 密码当 Bearer —— 理由见 src/auth/ApiTokenStore.h
//   顶部那段(密码会反复出现在网络上、没法单独吊销、没法过期)。
//
// 关联:src/auth/ApiTokenStore.h,src/auth/UserManager.h,src/rest/RestApi.cpp
// ============================================================================

#pragma once

#include "auth/Role.h"

#include <QList>
#include <QString>

namespace qwhmi::auth {
class UserManager;
struct ApiToken;
}

namespace qwhmi::rest {

// 鉴权结果(每一种都要能区分)
enum class AuthStatus {
    Ok = 0,
    MissingHeader,   // 请求里根本没有 Authorization 头
    NotBearer,       // 头在,但不是 Bearer 方案
    EmptyToken,      // "Bearer " 后面是空的
    UnknownToken,    // token 表里没有这把
    Revoked,         // 被吊销了
    Expired,         // 过期了
    UserGone,        // token 本身有效,但它属于的那个用户已经没了
    UserDisabled,    // 用户在,但被禁用了
};

struct AuthOutcome {
    AuthStatus status = AuthStatus::MissingHeader;
    QString    userName;   // 通过时 = 谁
    QString    tokenId;    // 通过时 = 这把 token 的公开 id(审计用)
    qwhmi::auth::Role role = qwhmi::auth::Role::Viewer;

    bool ok() const { return status == AuthStatus::Ok; }

    // 机器可读的错误码(missing_token / revoked / expired / ...)
    QString reasonCode() const;

    // 人话(给日志和响应体里的 message 用)
    QString message() const;

    // 该回多少:401 / 403
    int httpStatus() const;
};

// 解析 "Authorization: Bearer <token>"。
//
// ★ 只认 Bearer,别的方案一律拒绝 ——
//   哪怕请求带了 Basic 认证,也不接受。理由:本服务只发 token,
//   接受多种方案等于给"降级"留了门(客户端一失败就换一种再试)。
//
// ★ scheme 大小写不敏感(RFC 7235:scheme 本身是 case-insensitive),
//   所以 "bearer xxx" 也认。
//
// 返回 AuthStatus::Ok 且 outToken 非空 = 解析成功。
AuthStatus parseBearer(const QString& authorizationHeader, QString* outToken);

// 完整鉴权:头 → token → token 表 → 用户 → 角色
//
// users 传 nullptr 时,只要 token 本身有效就只判到"用户没了"
// (那种情况下查不了角色)—— 不会崩,但也不会放行。
AuthOutcome authenticateBearer(const QString& authorizationHeader,
                               const QList<qwhmi::auth::ApiToken>& tokens,
                               const qwhmi::auth::UserManager* users,
                               qint64 nowMs);

} // namespace qwhmi::rest

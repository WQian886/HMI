// ============================================================================
// 阶段 G · G3 · REST 鉴权(公共层)—— 实现
// ============================================================================

#include "rest/RestAuth.h"

#include "auth/ApiTokenStore.h"
#include "auth/User.h"
#include "auth/UserManager.h"

namespace qwhmi::rest {

QString AuthOutcome::reasonCode() const {
    switch (status) {
    case AuthStatus::Ok:           return QStringLiteral("ok");
    case AuthStatus::MissingHeader:return QStringLiteral("missing_token");
    case AuthStatus::NotBearer:    return QStringLiteral("not_bearer");
    case AuthStatus::EmptyToken:   return QStringLiteral("empty_token");
    case AuthStatus::UnknownToken: return QStringLiteral("unknown_token");
    case AuthStatus::Revoked:      return QStringLiteral("revoked");
    case AuthStatus::Expired:      return QStringLiteral("expired");
    case AuthStatus::UserGone:     return QStringLiteral("user_gone");
    case AuthStatus::UserDisabled: return QStringLiteral("user_disabled");
    }
    return QStringLiteral("unknown");
}

QString AuthOutcome::message() const {
    switch (status) {
    case AuthStatus::Ok:           return QStringLiteral("认证通过");
    case AuthStatus::MissingHeader:return QStringLiteral("请求缺少 Authorization 头");
    case AuthStatus::NotBearer:    return QStringLiteral("Authorization 头不是 Bearer 方案");
    case AuthStatus::EmptyToken:   return QStringLiteral("Authorization 头里没有 token");
    case AuthStatus::UnknownToken: return QStringLiteral("token 不认识");
    case AuthStatus::Revoked:      return QStringLiteral("token 已被吊销");
    case AuthStatus::Expired:      return QStringLiteral("token 已过期");
    case AuthStatus::UserGone:     return QStringLiteral("token 对应的用户不存在");
    case AuthStatus::UserDisabled: return QStringLiteral("token 对应的用户已被禁用");
    }
    return QStringLiteral("认证失败");
}

int AuthOutcome::httpStatus() const {
    // ★ 只有"用户被禁用"是 403 —— 凭据本身没问题,是账号状态不允许。
    //   其余全是"你没证明你是谁" → 401。
    if (status == AuthStatus::UserDisabled) return 403;
    if (status == AuthStatus::Ok) return 200;
    return 401;
}

AuthStatus parseBearer(const QString& authorizationHeader, QString* outToken) {
    if (outToken) outToken->clear();

    // ★ 不要先把整串 trim 掉再找分隔符 ——
    //   trim 之后 "Bearer " 会变成 "Bearer",于是"带了方案但没带 token"
    //   这一种就再也认不出来了(EmptyToken 变成一个永远产生不了的分支),
    //   客户端只能拿到一句笼统的 "not_bearer"。
    const QString h = authorizationHeader;

    // 整串都是空白 = 这个头没带(或带了空的)
    if (h.trimmed().isEmpty()) return AuthStatus::MissingHeader;

    // 跳过前导空白
    int start = 0;
    while (start < h.size() &&
           (h.at(start) == QLatin1Char(' ') || h.at(start) == QLatin1Char('\t'))) {
        ++start;
    }

    // 找 scheme 与 token 之间的空白(空格或制表符)—— 手工扫,不用正则:
    // 这段每请求跑一次,正则的编译开销不值当。
    int sp = -1;
    for (int i = start; i < h.size(); ++i) {
        const QChar c = h.at(i);
        if (c == QLatin1Char(' ') || c == QLatin1Char('\t')) { sp = i; break; }
    }
    if (sp < 0) {
        // 只有一个词 —— 不是 "Bearer xxx" 的形状
        return AuthStatus::NotBearer;
    }

    const QString scheme = h.mid(start, sp - start);
    if (scheme.compare(QStringLiteral("Bearer"), Qt::CaseInsensitive) != 0) {
        return AuthStatus::NotBearer;
    }

    // ★ 到这里 scheme 已经是 Bearer 了 —— 后面的空白后面【没有】token,
    //   是"忘了贴 token",不是"方案用错了"。两者的处置不一样,必须分开。
    const QString tok = h.mid(sp + 1).trimmed();
    if (tok.isEmpty()) return AuthStatus::EmptyToken;

    if (outToken) *outToken = tok;
    return AuthStatus::Ok;
}

AuthOutcome authenticateBearer(const QString& authorizationHeader,
                               const QList<qwhmi::auth::ApiToken>& tokens,
                               const qwhmi::auth::UserManager* users,
                               qint64 nowMs) {
    AuthOutcome out;

    QString plainToken;
    out.status = parseBearer(authorizationHeader, &plainToken);
    if (out.status != AuthStatus::Ok) return out;

    // token 表里找这把(findApiToken 会区分 revoked / expired / unknown)
    QString whyNot;
    const qwhmi::auth::ApiToken* rec =
        qwhmi::auth::findApiToken(tokens, plainToken, nowMs, &whyNot);
    if (!rec) {
        if (whyNot == QStringLiteral("revoked")) {
            out.status = AuthStatus::Revoked;
        } else if (whyNot == QStringLiteral("expired")) {
            out.status = AuthStatus::Expired;
        } else {
            out.status = AuthStatus::UnknownToken;
        }
        return out;
    }

    out.tokenId  = rec->id;
    out.userName = rec->userName;

    // ★ token 有效 ≠ 这个人现在还能用 —— 用户可能已经被删/被禁。
    //   这一步漏了,一个被禁用的人照样能用旧 token 远程写 PLC。
    if (!users) {
        out.status = AuthStatus::UserGone;
        return out;
    }
    const qwhmi::auth::User* u = users->findUser(rec->userName);
    if (!u) {
        out.status = AuthStatus::UserGone;
        return out;
    }
    if (u->disabled) {
        out.status = AuthStatus::UserDisabled;
        return out;
    }

    out.role   = u->role;
    out.status = AuthStatus::Ok;
    return out;
}

} // namespace qwhmi::rest

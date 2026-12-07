// ============================================================================
// 阶段 G · G-37(2026-11-13)· tst_RestAuth —— REST 鉴权(公共层)
//
// 【这一层为什么必须有判据】
//   鉴权失败的原因至少有 8 种,而客户端看到的如果都是同一个 401,
//   它就没法自己恢复:
//     missing_token / not_bearer / empty_token / unknown_token /
//     revoked / expired / user_gone / user_disabled
//   处置方式两两不同:
//     "过期了" → 换一把;"打错了" → 改配置;
//     "被吊销了" → 找管理员;"账号被禁了" → 别试了(403,不是 401)。
//
// 【判据清单】
//   ① 只认 Bearer;Basic 一律拒(接受多方案 = 给"降级"留门)
//   ② scheme 大小写不敏感(RFC 7235)
//   ③ "Bearer " 后面是空的 → empty_token(不是"没带")
//   ④ 只有 Authorization 头、没别的形状 → missing_token
//   ⑤ token 表找不到 → unknown_token
//   ⑥ 被吊销 → revoked;过期 → expired
//   ⑦ ★ token 有效 ≠ 这个人还能用:用户被删/被禁 → user_gone / user_disabled
//   ⑧ ★ 401 与 403 的分界:只有"账号被禁用"是 403
//
// 【负向对照】
//   把 ⑦ 去掉(只查 token 表不查用户)⇒ userGone_isRejected /
//   userDisabled_isRejected 立刻红 —— 那意味着"被禁用的人还能远程写 PLC"。
// ============================================================================

#include <QtTest>

#include "auth/ApiTokenStore.h"
#include "auth/Role.h"
#include "auth/User.h"
#include "auth/UserManager.h"
#include "rest/RestAuth.h"

using namespace qwhmi::auth;
using namespace qwhmi::rest;

namespace {

// 造一把"能用"的 token 记录,并返回它的明文
struct TokenPair {
    QString plain;
    ApiToken rec;
};

TokenPair makeToken(const QString& user, Role role, qint64 expiresAtMs = 0) {
    TokenPair p;
    const IssuedApiToken issued = issueApiToken();
    p.plain = issued.token;
    p.rec.id = QStringLiteral("id-") + user;
    p.rec.userName = user;
    p.rec.tokenHash = issued.hash;
    p.rec.salt = issued.salt;
    p.rec.createdAtMs = 1000;
    p.rec.expiresAtMs = expiresAtMs;
    p.rec.revoked = false;
    Q_UNUSED(role);
    return p;
}

} // namespace

class TestRestAuth : public QObject {
    Q_OBJECT
private slots:
    // ===== 头解析 =====
    void parse_emptyHeader_isMissing();
    void parse_noSpace_isNotBearer();
    void parse_basicScheme_isNotBearer();
    void parse_bearerWithToken_isOk();
    void parse_schemeIsCaseInsensitive();
    void parse_emptyToken_isEmptyToken();
    void parse_tabSeparator_isAccepted();

    // ===== 完整鉴权 =====
    void auth_validToken_passes();
    void auth_carriesUserAndRole();
    void auth_unknownToken_isRejected();
    void auth_revokedToken_isRejected();
    void auth_expiredToken_isRejected();
    void auth_missingHeader_isRejected();
    void auth_notBearer_isRejected();

    // ===== 用户还在不在 =====
    void auth_userGone_isRejected();
    void auth_userDisabled_isRejected();
    void auth_disabledUser_isForbiddenNotUnauthorized();

    // ===== 错误码 / 状态码 =====
    void reasonCodes_areDistinct();
    void httpStatus_is401ExceptDisabled();
};

// =============================================================================
// ① ② ③ ④ 头解析
// =============================================================================

void TestRestAuth::parse_emptyHeader_isMissing() {
    QString tok = QStringLiteral("dirty");
    QCOMPARE(parseBearer(QString(), &tok), AuthStatus::MissingHeader);
    QVERIFY(tok.isEmpty());
    QCOMPARE(parseBearer(QStringLiteral("   "), &tok), AuthStatus::MissingHeader);
}

void TestRestAuth::parse_noSpace_isNotBearer() {
    // "Bearer" 单独一个词 —— 不是 "Bearer xxx" 的形状
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("Bearer"), &tok), AuthStatus::NotBearer);
}

void TestRestAuth::parse_basicScheme_isNotBearer() {
    // ★ 只认 Bearer。接受多种方案 = 给"降级"留了门
    //   (客户端一失败就换一种再试)。
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("Basic dXNlcjpwYXNz"), &tok),
             AuthStatus::NotBearer);
}

void TestRestAuth::parse_bearerWithToken_isOk() {
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("Bearer abc123"), &tok), AuthStatus::Ok);
    QCOMPARE(tok, QStringLiteral("abc123"));
}

void TestRestAuth::parse_schemeIsCaseInsensitive() {
    // RFC 7235:scheme 本身是 case-insensitive
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("bearer abc123"), &tok), AuthStatus::Ok);
    QCOMPARE(tok, QStringLiteral("abc123"));
    QCOMPARE(parseBearer(QStringLiteral("BEARER abc123"), &tok), AuthStatus::Ok);
}

void TestRestAuth::parse_emptyToken_isEmptyToken() {
    // ★ "Bearer " 后面是空的 —— 这是"带了头但内容不对",不是"没带头"
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("Bearer "), &tok), AuthStatus::EmptyToken);
    QCOMPARE(parseBearer(QStringLiteral("Bearer    "), &tok), AuthStatus::EmptyToken);
}

void TestRestAuth::parse_tabSeparator_isAccepted() {
    QString tok;
    QCOMPARE(parseBearer(QStringLiteral("Bearer\tabc123"), &tok), AuthStatus::Ok);
    QCOMPARE(tok, QStringLiteral("abc123"));
}

// =============================================================================
// ⑤ ⑥ 完整鉴权
// =============================================================================

void TestRestAuth::auth_validToken_passes() {
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);

    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);
    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);

    QVERIFY2(out.ok(), qPrintable(QStringLiteral("有效 token 必须放行,实际:%1").arg(out.reasonCode())));
}

void TestRestAuth::auth_carriesUserAndRole() {
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);

    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);
    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);

    QCOMPARE(out.userName, QStringLiteral("op1"));
    QCOMPARE(out.role, Role::Operator);
    QCOMPARE(out.tokenId, p.rec.id);
}

void TestRestAuth::auth_unknownToken_isRejected() {
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);

    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);
    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer 000000"), {p.rec}, &users, 2000);

    QVERIFY(!out.ok());
    QCOMPARE(out.status, AuthStatus::UnknownToken);
    QCOMPARE(out.reasonCode(), QStringLiteral("unknown_token"));
}

void TestRestAuth::auth_revokedToken_isRejected() {
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);

    TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);
    p.rec.revoked = true;

    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);
    QVERIFY(!out.ok());
    QCOMPARE(out.status, AuthStatus::Revoked);
}

void TestRestAuth::auth_expiredToken_isRejected() {
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);

    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator, 1000);  // 1 秒后过期
    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);

    QVERIFY(!out.ok());
    QCOMPARE(out.status, AuthStatus::Expired);
    QCOMPARE(out.reasonCode(), QStringLiteral("expired"));
}

void TestRestAuth::auth_missingHeader_isRejected() {
    UserManager users;
    const AuthOutcome out = authenticateBearer(QString(), {}, &users, 2000);
    QCOMPARE(out.status, AuthStatus::MissingHeader);
    QCOMPARE(out.reasonCode(), QStringLiteral("missing_token"));
}

void TestRestAuth::auth_notBearer_isRejected() {
    UserManager users;
    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Basic abc"), {}, &users, 2000);
    QCOMPARE(out.status, AuthStatus::NotBearer);
    QCOMPARE(out.reasonCode(), QStringLiteral("not_bearer"));
}

// =============================================================================
// ⑦ token 有效 ≠ 这个人还能用
// =============================================================================

void TestRestAuth::auth_userGone_isRejected() {
    // ★ token 还在、也没过期,但它属于的那个用户已经没了
    //   (被删了 / 换了一台机器 / 用户表被重建)。
    //   这时必须拒 —— 哪怕 token 本身是好的。
    UserManager users;   // 空的用户表
    const TokenPair p = makeToken(QStringLiteral("ghost"), Role::Admin);

    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);
    QVERIFY2(!out.ok(), "★ 用户没了就不能放行");
    QCOMPARE(out.status, AuthStatus::UserGone);
}

void TestRestAuth::auth_userDisabled_isRejected() {
    // ★★ 被禁用的人,拿着还没过期的 token 也必须被拒 ——
    //   否则"禁用用户"这个功能对远程写通道形同虚设。
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);
    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);

    // 先确认是好的
    QVERIFY(authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000).ok());

    // 禁用这个用户
    QVERIFY(users.removeUser(QStringLiteral("op1")));

    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);
    QVERIFY2(!out.ok(), "★ 被禁用的用户必须被拒 —— 否则禁用对远程写通道没用");
    QCOMPARE(out.status, AuthStatus::UserDisabled);
}

void TestRestAuth::auth_disabledUser_isForbiddenNotUnauthorized() {
    // ★ 401 vs 403 的分界:
    //   401 = "你没证明你是谁" → 客户端该去换一把 token / 重新登录
    //   403 = "你知道你是谁,但你不能干这事" → 再试一百次也一样
    UserManager users;
    users.addUser(QStringLiteral("op1"), QStringLiteral("pw"), Role::Operator);
    const TokenPair p = makeToken(QStringLiteral("op1"), Role::Operator);
    users.removeUser(QStringLiteral("op1"));

    const AuthOutcome out =
        authenticateBearer(QStringLiteral("Bearer ") + p.plain, {p.rec}, &users, 2000);

    QCOMPARE(out.httpStatus(), 403);
    QCOMPARE(out.reasonCode(), QStringLiteral("user_disabled"));
}

// =============================================================================
// ⑧ 错误码 / 状态码
// =============================================================================

void TestRestAuth::reasonCodes_areDistinct() {
    // ★ 每种拒绝都要有独立的机器可读码 ——
    //   客户端要靠它决定"换 token"还是"改配置"还是"找管理员"。
    QSet<QString> codes;
    codes.insert(AuthOutcome{AuthStatus::MissingHeader}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::NotBearer}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::EmptyToken}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::UnknownToken}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::Revoked}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::Expired}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::UserGone}.reasonCode());
    codes.insert(AuthOutcome{AuthStatus::UserDisabled}.reasonCode());
    QCOMPARE(codes.size(), 8);
}

void TestRestAuth::httpStatus_is401ExceptDisabled() {
    QCOMPARE(AuthOutcome{AuthStatus::MissingHeader}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::NotBearer}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::EmptyToken}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::UnknownToken}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::Revoked}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::Expired}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::UserGone}.httpStatus(), 401);
    QCOMPARE(AuthOutcome{AuthStatus::UserDisabled}.httpStatus(), 403);
    QCOMPARE(AuthOutcome{AuthStatus::Ok}.httpStatus(), 200);
}

QTEST_MAIN(TestRestAuth)
#include "tst_RestAuth.moc"

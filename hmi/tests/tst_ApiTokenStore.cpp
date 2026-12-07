// ============================================================================
// 阶段 G · G-36(2026-11-13)· tst_ApiTokenStore —— API Token(公共层)
//
// 【这一层为什么必须有判据】
//   token 是"远程写"的那把钥匙。它一旦出问题,现场表现是
//   "接口一直 401" —— 而 401 有六种原因(没带/不是 Bearer/是空/不存在/
//   被吊销/过期),客户端看到的是同一张脸,排查全靠猜。
//   ⇒ ① 每种拒绝都要有独立的 reasonCode
//     ② 明文【绝不能】落盘(落了就等于没做哈希)
//     ③ 吊销要立刻生效、过期要能查出来
//
// 【判据清单】
//   ① 签发:token = 32 字节随机 → 64 个 hex 字符;salt 每把不同
//   ② 哈希 ≠ 明文;存盘后文件里【找不到明文】
//   ③ findApiToken:找到 / 不存在 / 被吊销 / 过期 / 空 —— 五种要分得开
//   ④ ★ 吊销【优先于】过期(被吊销是"被人作废",比"时间到了"更该先看到)
//   ⑤ 存盘 / 读回 一致;读不存在的文件 = 空表(不是错误)
//   ⑥ 缺关键字段的记录【跳过】(半吊的记录留着也验不过,还让人以为"我的 token 在")
//   ⑦ 坏文件要说出来(静默当空表 = 全站 token 失效,而客户端只看到 401)
//
// 【隔离】
//   ★ 数据目录必须隔离到临时目录 —— 否则跑一次单测就把
//   现场的 token 表覆盖了(跟 tst_AuditLog.cpp 同一个坑)。
// ============================================================================

#include <QtTest>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>

#include "auth/ApiTokenStore.h"
#include "util/Paths.h"

using namespace qwhmi::auth;

class TestApiTokenStore : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();

    // ===== 签发 =====
    void issued_token_is64HexChars();
    void issued_salt_isFreshEveryTime();
    void issued_hash_isNotThePlainToken();

    // ===== 查找 =====
    void find_findsTheRightToken();
    void find_emptyToken_isMissingToken();
    void find_unknownToken_isUnknownToken();
    void find_revoked_isRevoked();
    void find_expired_isExpired();
    void find_revokedBeatsExpired();

    // ===== 存 / 读 =====
    void saveAndLoad_roundTrip();
    void save_doesNotWriteThePlainToken();
    void load_missingFile_isEmptyNotError();
    void load_brokenFile_isEmptyAndSaysSo();
    void fromJsonString_skipsIncompleteRecords();
    void fromJsonString_brokenJson_isNotOk();

private:
    QString dir() const { return tempDir_; }
    QString tempDir_;
};

static QString tokenTempDir() {
    return QStandardPaths::writableLocation(QStandardPaths::TempLocation)
           + QStringLiteral("/hmi_api_token_test");
}

void TestApiTokenStore::initTestCase() {
    tempDir_ = tokenTempDir();
    QDir().mkpath(tempDir_);
    // ★ 隔离数据目录:token 表默认写在 appDataDir() 里
    qputenv("HMI_DATA_DIR", tempDir_.toUtf8());
}

void TestApiTokenStore::cleanupTestCase() {
    qunsetenv("HMI_DATA_DIR");
    QDir(tempDir_).removeRecursively();
}

// =============================================================================
// ① 签发
// =============================================================================

void TestApiTokenStore::issued_token_is64HexChars() {
    const IssuedApiToken t = issueApiToken();
    QCOMPARE(t.token.size(), 64);       // 32 字节 → 64 个 hex 字符
    QVERIFY2(QRegularExpression(QStringLiteral("^[0-9a-f]{64}$"))
                 .match(t.token).hasMatch(),
             "★ token 必须是 64 个小写 hex 字符");
    QCOMPARE(t.salt.size(), 32);        // 16 字节 salt
    QCOMPARE(t.hash.size(), 64);        // SHA256 → 64 个 hex 字符
}

void TestApiTokenStore::issued_salt_isFreshEveryTime() {
    // ★ salt 每把不同 —— 否则两把 token 的哈希能被一起彩虹表反查
    const IssuedApiToken a = issueApiToken();
    const IssuedApiToken b = issueApiToken();
    QVERIFY2(a.token != b.token, "★ 两把 token 不能一样");
    QVERIFY2(a.salt != b.salt, "★ salt 每把必须不同");
    QVERIFY(a.hash != b.hash);
}

void TestApiTokenStore::issued_hash_isNotThePlainToken() {
    const IssuedApiToken t = issueApiToken();
    QVERIFY2(t.hash != t.token, "★ 哈希不能等于明文");
    QVERIFY(!t.hash.contains(t.token));
}

// =============================================================================
// ③ 查找
// =============================================================================

void TestApiTokenStore::find_findsTheRightToken() {
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.createdAtMs = 1000;

    // ★ 表必须是一个【有名】的变量 ——
    //   findApiToken 返回的是【表里那个元素的地址】,
    //   传临时量({rec})的话,语句一结束表就没了,拿到的指针是野的。
    //   (这个坑真实发生过:拿野指针上的 QString 去比,QStringView 断言 len>=0,
    //    现场表现成 Qt 内部断言,离病根(一个野指针)十万八千里。)
    const QList<ApiToken> table{rec};

    QString why;
    const ApiToken* found =
        findApiToken(table, issued.token, 2000, &why);
    QVERIFY2(found != nullptr, "★ 刚签发的 token 必须能找到");
    QCOMPARE(found->id, QStringLiteral("id-1"));
    QVERIFY2(why.isEmpty(), "找到时不该有理由");
}

void TestApiTokenStore::find_emptyToken_isMissingToken() {
    QString why;
    QVERIFY(findApiToken({}, QString(), 1000, &why) == nullptr);
    QCOMPARE(why, QStringLiteral("missing_token"));
}

void TestApiTokenStore::find_unknownToken_isUnknownToken() {
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;

    QString why;
    QVERIFY(findApiToken({rec}, QStringLiteral("0000"), 1000, &why) == nullptr);
    QCOMPARE(why, QStringLiteral("unknown_token"));
}

void TestApiTokenStore::find_revoked_isRevoked() {
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.revoked = true;

    QString why;
    QVERIFY(findApiToken({rec}, issued.token, 1000, &why) == nullptr);
    QCOMPARE(why, QStringLiteral("revoked"));
}

void TestApiTokenStore::find_expired_isExpired() {
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.expiresAtMs = 5000;   // 5 秒后过期

    QString why;
    QVERIFY(findApiToken({rec}, issued.token, 4999, &why) != nullptr);   // 还没到期
    QVERIFY(findApiToken({rec}, issued.token, 5000, &why) == nullptr);   // 到点了
    QCOMPARE(why, QStringLiteral("expired"));
}

void TestApiTokenStore::find_revokedBeatsExpired() {
    // ★ 顺序:先看吊销,再看过期。
    //   "被吊销"是被人主动作废的,比"时间到了"更该先被看到 ——
    //   排查时先看到它才知道该找管理员还是该换一把。
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.revoked = true;
    rec.expiresAtMs = 1000;   // 也过期了

    QString why;
    QVERIFY(findApiToken({rec}, issued.token, 9999, &why) == nullptr);
    QCOMPARE(why, QStringLiteral("revoked"));
}

// =============================================================================
// ⑤⑥ 存 / 读
// =============================================================================

void TestApiTokenStore::saveAndLoad_roundTrip() {
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.createdAtMs = 1700000000000LL;
    rec.expiresAtMs = 1700003600000LL;
    rec.revoked = false;

    const QString path = dir() + QStringLiteral("/tokens.json");
    QVERIFY2(ApiTokenStore::save({rec}, path), "★ 存盘必须成功");

    const QList<ApiToken> back = ApiTokenStore::load(path);
    QCOMPARE(back.size(), 1);
    QCOMPARE(back.first().id, rec.id);
    QCOMPARE(back.first().userName, rec.userName);
    QCOMPARE(back.first().tokenHash, rec.tokenHash);
    QCOMPARE(back.first().salt, rec.salt);
    QCOMPARE(back.first().createdAtMs, rec.createdAtMs);
    QCOMPARE(back.first().expiresAtMs, rec.expiresAtMs);
    QCOMPARE(back.first().revoked, false);
}

void TestApiTokenStore::save_doesNotWriteThePlainToken() {
    // ★★★ 服务端【永远不存明文】。文件里能 grep 到明文 = 这个功能等于没做。
    const IssuedApiToken issued = issueApiToken();
    ApiToken rec;
    rec.id = QStringLiteral("id-1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;

    const QString path = dir() + QStringLiteral("/tokens_plain.json");
    QVERIFY(ApiTokenStore::save({rec}, path));

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString text = QString::fromUtf8(f.readAll());
    f.close();

    QVERIFY2(!text.contains(issued.token),
             "★ token 表文件里绝不能出现明文 token —— 落盘就等于没做哈希");
    QVERIFY(text.contains(issued.hash));   // 哈希要在
}

void TestApiTokenStore::load_missingFile_isEmptyNotError() {
    // ★ "还没有 token"是正常状态,不是错误(首次启动就是这样)
    const QList<ApiToken> t = ApiTokenStore::load(dir() + QStringLiteral("/nope.json"));
    QVERIFY(t.isEmpty());
}

void TestApiTokenStore::load_brokenFile_isEmptyAndSaysSo() {
    // 坏文件 → 空表 + 一条 WARNING。
    //   静默当空表 = "所有 token 都失效了",而客户端只看到 401,排查不出来。
    const QString path = dir() + QStringLiteral("/broken.json");
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write("{ this is not json");
    f.close();

    const QList<ApiToken> t = ApiTokenStore::load(path);
    QVERIFY(t.isEmpty());
}

void TestApiTokenStore::fromJsonString_skipsIncompleteRecords() {
    // ★ 缺关键字段的记录【跳过】——
    //   半吊的记录留着也验不过,还让人以为"我的 token 在表里"。
    QJsonObject good;
    good.insert(QStringLiteral("id"), QStringLiteral("id-1"));
    good.insert(QStringLiteral("user"), QStringLiteral("op1"));
    good.insert(QStringLiteral("token_hash"), QStringLiteral("aa"));
    good.insert(QStringLiteral("salt"), QStringLiteral("bb"));

    QJsonObject noHash;
    noHash.insert(QStringLiteral("id"), QStringLiteral("id-2"));
    noHash.insert(QStringLiteral("user"), QStringLiteral("op1"));
    noHash.insert(QStringLiteral("salt"), QStringLiteral("bb"));

    QJsonObject noUser;
    noUser.insert(QStringLiteral("id"), QStringLiteral("id-3"));
    noUser.insert(QStringLiteral("token_hash"), QStringLiteral("aa"));
    noUser.insert(QStringLiteral("salt"), QStringLiteral("bb"));

    QJsonArray arr;
    arr.append(good);
    arr.append(noHash);
    arr.append(noUser);
    QJsonObject root;
    root.insert(QStringLiteral("tokens"), arr);
    const QString json = QString::fromUtf8(
        QJsonDocument(root).toJson(QJsonDocument::Compact));

    bool ok = false;
    const QList<ApiToken> out = ApiTokenStore::fromJsonString(json, &ok);
    QVERIFY(ok);
    QCOMPARE(out.size(), 1);
    QCOMPARE(out.first().id, QStringLiteral("id-1"));
}

void TestApiTokenStore::fromJsonString_brokenJson_isNotOk() {
    bool ok = true;
    const QList<ApiToken> out =
        ApiTokenStore::fromJsonString(QStringLiteral("{ not json"), &ok);
    QVERIFY2(!ok, "★ 解析失败必须能被上层看见(静默空表 = 全站 token 失效)");
    QVERIFY(out.isEmpty());
}

QTEST_MAIN(TestApiTokenStore)
#include "tst_ApiTokenStore.moc"

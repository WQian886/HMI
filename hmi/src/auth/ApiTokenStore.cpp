// ============================================================================
// 阶段 G · G3 · API Token(公共层)—— 实现
// ============================================================================

#include "auth/ApiTokenStore.h"

#include "auth/PasswordHasher.h"
#include "auth/Permission.h"     // hmiPerm 日志分类
#include "util/Paths.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>

namespace qwhmi::auth {

namespace {

constexpr int kTokenBytes = 32;   // 256 bit
constexpr int kSaltBytes  = 16;   // 与 PasswordHasher 一致(它要求 salt 恰好 32 个 hex 字符)

QString randomHex(int bytes) {
    QByteArray b;
    b.reserve(bytes);
    auto* rng = QRandomGenerator::global();
    for (int i = 0; i < bytes; ++i) {
        b.append(static_cast<char>(rng->bounded(256)));
    }
    return QString::fromLatin1(b.toHex());
}

} // namespace

IssuedApiToken issueApiToken() {
    IssuedApiToken out;
    out.token = randomHex(kTokenBytes);
    out.salt  = generateSalt();      // 16 字节 hex,PasswordHasher 认这个长度
    // ★ 复用密码那套构造(SHA256(salt_bytes + utf8(plain))),不另发明一套
    out.hash  = hashPassword(out.token, out.salt);
    return out;
}

const ApiToken* findApiToken(const QList<ApiToken>& tokens,
                             const QString& plainToken,
                             qint64 nowMs,
                             QString* whyNot) {
    if (whyNot) whyNot->clear();

    if (plainToken.isEmpty()) {
        if (whyNot) *whyNot = QStringLiteral("missing_token");
        return nullptr;
    }

    // 逐把试:哈希依赖各自的 salt,没法直接查表
    for (const ApiToken& t : tokens) {
        if (!verifyPassword(plainToken, t.salt, t.tokenHash)) continue;

        // ★ 找到了,但还要看它【还能不能用】
        //   顺序有讲究:先看吊销,再看过期。
        //   为什么:被吊销的 token 是"被人主动作废的",这个原因比"时间到了"更重要,
        //   排查时先看到它。
        if (t.revoked) {
            if (whyNot) *whyNot = QStringLiteral("revoked");
            return nullptr;
        }
        if (t.expired(nowMs)) {
            if (whyNot) *whyNot = QStringLiteral("expired");
            return nullptr;
        }
        return &t;
    }

    if (whyNot) *whyNot = QStringLiteral("unknown_token");
    return nullptr;
}

QString ApiTokenStore::defaultFilePath() {
    return qwhmi::util::appDataDir() + QStringLiteral("/api_tokens.json");
}

QString ApiTokenStore::toJsonString(const QList<ApiToken>& tokens) {
    QJsonArray arr;
    for (const ApiToken& t : tokens) {
        QJsonObject o;
        o.insert(QStringLiteral("id"), t.id);
        o.insert(QStringLiteral("user"), t.userName);
        o.insert(QStringLiteral("token_hash"), t.tokenHash);
        o.insert(QStringLiteral("salt"), t.salt);
        o.insert(QStringLiteral("created_at_ms"), static_cast<double>(t.createdAtMs));
        o.insert(QStringLiteral("expires_at_ms"), static_cast<double>(t.expiresAtMs));
        o.insert(QStringLiteral("revoked"), t.revoked);
        arr.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("tokens"), arr);
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

QList<ApiToken> ApiTokenStore::fromJsonString(const QString& json, bool* ok) {
    QList<ApiToken> out;
    if (ok) *ok = false;

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return out;

    const QJsonObject root = doc.object();
    const QJsonArray arr = root.value(QStringLiteral("tokens")).toArray();

    for (const QJsonValue& v : arr) {
        const QJsonObject o = v.toObject();
        ApiToken t;
        t.id          = o.value(QStringLiteral("id")).toString();
        t.userName    = o.value(QStringLiteral("user")).toString();
        t.tokenHash   = o.value(QStringLiteral("token_hash")).toString();
        t.salt        = o.value(QStringLiteral("salt")).toString();
        t.createdAtMs = static_cast<qint64>(o.value(QStringLiteral("created_at_ms")).toDouble());
        t.expiresAtMs = static_cast<qint64>(o.value(QStringLiteral("expires_at_ms")).toDouble());
        t.revoked     = o.value(QStringLiteral("revoked")).toBool(false);

        // ★ 缺关键字段的记录【跳过】,不半吊着收下:
        //   一把没有哈希的 token,留着也验不过,还会让人以为"表里有我的 token"。
        if (t.tokenHash.isEmpty() || t.salt.isEmpty() || t.userName.isEmpty()) continue;

        out.append(t);
    }

    if (ok) *ok = true;
    return out;
}

bool ApiTokenStore::save(const QList<ApiToken>& tokens, const QString& filePath) {
    const QString path = filePath.isEmpty() ? defaultFilePath() : filePath;

    const QString dir = QFileInfo(path).absolutePath();
    if (!dir.isEmpty() && !QDir().mkpath(dir)) {
        qCWarning(hmiPerm) << "[Token] 建目录失败:" << dir;
        return false;
    }

    // ★ 用 QSaveFile:直接 QFile::writeFile 在中途失败会留下半个文件,
    //   而半个 token 表 = 全站 token 失效(客户端还在、密钥没了)。
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCWarning(hmiPerm) << "[Token] 写文件失败:" << path << f.errorString();
        return false;
    }
    const QByteArray data = toJsonString(tokens).toUtf8();
    if (f.write(data) != data.size()) {
        qCWarning(hmiPerm) << "[Token] 写入不完整:" << path;
        f.cancelWriting();
        return false;
    }
    if (!f.commit()) {
        qCWarning(hmiPerm) << "[Token] 落盘失败:" << path << f.errorString();
        return false;
    }
    return true;
}

QList<ApiToken> ApiTokenStore::load(const QString& filePath) {
    const QString path = filePath.isEmpty() ? defaultFilePath() : filePath;

    QFile f(path);
    if (!f.exists()) return {};      // 还没有 token 是正常状态,不是错误
    if (!f.open(QIODevice::ReadOnly)) {
        qCWarning(hmiPerm) << "[Token] 读文件失败:" << path << f.errorString();
        return {};
    }
    const QString text = QString::fromUtf8(f.readAll());
    f.close();

    bool ok = false;
    const QList<ApiToken> tokens = fromJsonString(text, &ok);
    if (!ok) {
        // ★ 解析失败要说出来 —— 静默返回空表 = "所有 token 都无效了",
        //   而客户端只会看到 401,排查时完全看不出是文件坏了。
        qCWarning(hmiPerm) << "[Token] token 表解析失败(当空表处理):" << path;
    }
    return tokens;
}

} // namespace qwhmi::auth

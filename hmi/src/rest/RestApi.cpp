// ============================================================================
// 阶段 G · G2/G3 · REST 业务处理(公共层)—— 实现
// ============================================================================

#include "rest/RestApi.h"

#include "Alarm.h"
#include "AlarmManager.h"
#include "Variable.h"
#include "VariableManager.h"
#include "auth/AuditLog.h"
#include "auth/Permission.h"
#include "auth/User.h"
#include "auth/UserManager.h"
#include "history/AlarmRecorder.h"
#include "rest/AlarmDto.h"
#include "rest/RestQuery.h"
#include "rest/TagDto.h"

#include <QDateTime>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QUuid>

#include <limits>

Q_LOGGING_CATEGORY(hmiRest, "hmi.rest")

namespace qwhmi::rest {

namespace {

// token 有效期上限:365 天。
// 为什么设上限:一把"永不过期"的 token 是 Integrator 脚本的常态,
// 但"有效期 10 年"跟"永不过期"没区别 —— 不如直接允许 0(永不过期)。
constexpr qint64 kMaxTokenTtlSeconds = 365LL * 24 * 3600;

// 解析请求体:必须是【一个 JSON 对象】
bool parseJsonObject(const QByteArray& body, QJsonObject* out, QString* err) {
    if (out) *out = QJsonObject();
    if (err) err->clear();

    if (body.trimmed().isEmpty()) {
        if (err) *err = QStringLiteral("请求体是空的(要一个 JSON 对象)");
        return false;
    }
    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(body, &pe);
    if (pe.error != QJsonParseError::NoError) {
        if (err) *err = QStringLiteral("请求体不是合法 JSON:%1").arg(pe.errorString());
        return false;
    }
    if (!doc.isObject()) {
        if (err) *err = QStringLiteral("请求体必须是一个 JSON 对象(不是数组/标量)");
        return false;
    }
    if (out) *out = doc.object();
    return true;
}

// 是不是"整型点位"?(Bool 也算 —— 它只有 0/1)
bool isIntegralType(Variable::DataType t) {
    return t == Variable::DataType::Bool
        || t == Variable::DataType::Int16
        || t == Variable::DataType::UInt16
        || t == Variable::DataType::Int32;
}

} // namespace

// ===== ApiResponse =====

ApiResponse ApiResponse::okObject(const QJsonObject& o) {
    ApiResponse r;
    r.status = 200;
    r.body   = o;
    return r;
}

ApiResponse ApiResponse::okArray(const QJsonArray& a) {
    ApiResponse r;
    r.status = 200;
    r.body   = a;
    return r;
}

ApiResponse ApiResponse::error(int status, const QString& code, const QString& message) {
    ApiResponse r;
    r.status = status;
    QJsonObject e;
    e.insert(QStringLiteral("code"), code);
    e.insert(QStringLiteral("message"), message);
    QJsonObject root;
    root.insert(QStringLiteral("error"), e);
    r.body = root;
    return r;
}

// ===== RestApi =====

RestApi::RestApi(VariableManager* vars,
                 AlarmManager* alarms,
                 qwhmi::history::AlarmRecorder* recorder,
                 qwhmi::auth::UserManager* users)
    : vars_(vars), alarms_(alarms), recorder_(recorder), users_(users) {
    tokenFilePath_ = qwhmi::auth::ApiTokenStore::defaultFilePath();
    reloadTokens();
}

RestApi::~RestApi() = default;

void RestApi::setTokenFilePath(const QString& path) {
    tokenFilePath_ = path;
    reloadTokens();
}

bool RestApi::reloadTokens() {
    tokens_ = qwhmi::auth::ApiTokenStore::load(tokenFilePath_);
    // 记住文件的"身份"(mtime + size),下次请求时好判断"文件有没有变"
    const QFileInfo fi(tokenFilePath_);
    tokenFileKnown_ = fi.exists();
    lastTokenMtime_ = tokenFileKnown_ ? fi.lastModified().toMSecsSinceEpoch() : 0;
    lastTokenSize_  = tokenFileKnown_ ? fi.size() : 0;
    return true;
}

// ===== 只读端点 =====

ApiResponse RestApi::health() {
    QJsonObject o;
    o.insert(QStringLiteral("status"), QStringLiteral("ok"));
    o.insert(QStringLiteral("time"),
             QDateTime::currentDateTime().toString(Qt::ISODate));
    o.insert(QStringLiteral("tags"), vars_ ? vars_->count() : 0);
    o.insert(QStringLiteral("active_alarms"), alarms_ ? alarms_->count() : 0);
    o.insert(QStringLiteral("write_enabled"), true);
    return ApiResponse::okObject(o);
}

ApiResponse RestApi::listTags(const QUrlQuery& query) {
    Q_UNUSED(query);
    QJsonArray arr;
    if (vars_) arr = qwhmi::rest::tagsToJson(vars_->allVariables());
    QJsonObject o;
    o.insert(QStringLiteral("items"), arr);
    o.insert(QStringLiteral("count"), arr.size());
    return ApiResponse::okObject(o);
}

ApiResponse RestApi::getTag(const QString& name) {
    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if (!v) {
        return ApiResponse::error(404, QStringLiteral("not_found"),
                                  QStringLiteral("没有名为「%1」的点位").arg(name));
    }
    return ApiResponse::okObject(qwhmi::rest::tagToJson(*v));
}

ApiResponse RestApi::listAlarms(const QUrlQuery& query) {
    qwhmi::rest::AlarmQuery q;
    QString badParam;
    if (!qwhmi::rest::parseAlarmQuery(query, &q, &badParam)) {
        // ★ 说清楚是【哪个参数】不对 —— 见 RestQuery.h 里 badParam 那段
        return ApiResponse::error(400, QStringLiteral("bad_request"),
                                  QStringLiteral("查询参数「%1」不合法").arg(badParam));
    }

    QJsonArray arr;
    if (recorder_) {
        const qint64 fromMs = q.hasFrom ? q.fromMs : 0;
        const qint64 toMs   = q.hasTo ? q.toMs : std::numeric_limits<qint64>::max();

        // ★ area 的两种"空"必须原样传下去(见 AlarmRecorder.h:66-78):
        //     没给 area      → 传 null(不筛)
        //     给了但是空的    → 传【空但非 null】(只看未分配)
        //   写成 QString() / QStringLiteral("") 传错一种,
        //   "筛未分配"就会退化成"不筛" —— 结果多出一堆,而且不报任何错。
        QString area;
        if (q.hasArea) {
            area = q.area.isEmpty() ? qwhmi::history::AlarmRecorder::unassigned() : q.area;
        }

        const QVector<qwhmi::history::AlarmRecorder::Record> rows =
            recorder_->query(fromMs, toMs, q.minLevel, area);

        // ★ 按时间【倒序】返回(最新在前),limit 限制条数。
        //   为什么倒序:这是给上位机/看板用的监控接口 —— "最近 200 条"才是
        //   现场会问的问题。底层 query() 是升序(给界面看历史用的),
        //   这里反转,limit 取【最新的 N 条】。
        const int n = rows.size();
        const int take = q.limit;
        for (int i = n - 1; i >= 0 && arr.size() < take; --i) {
            arr.append(qwhmi::rest::alarmRecordToJson(rows.at(i)));
        }
    }

    QJsonObject o;
    o.insert(QStringLiteral("items"), arr);
    o.insert(QStringLiteral("count"), arr.size());
    return ApiResponse::okObject(o);
}

ApiResponse RestApi::listActiveAlarms() {
    QJsonArray arr;
    if (alarms_) {
        const QList<Alarm> list = alarms_->activeAlarms();
        for (const Alarm& a : list) arr.append(qwhmi::rest::alarmToJson(a));
    }
    QJsonObject o;
    o.insert(QStringLiteral("items"), arr);
    o.insert(QStringLiteral("count"), arr.size());
    return ApiResponse::okObject(o);
}

// ===== 写端点 =====

ApiResponse RestApi::writeGateError(const QString& name,
                                    const qwhmi::plc::WriteOutcome& out) const {
    const QString gate = QString::fromLatin1(qwhmi::plc::WriteOutcome::gateName(out.gate));
    switch (out.gate) {
    case qwhmi::plc::WriteGate::NoVariable:
        return ApiResponse::error(404, gate,
                                  QStringLiteral("没有名为「%1」的点位").arg(name));
    case qwhmi::plc::WriteGate::ReadOnly:
        return ApiResponse::error(409, gate,
                                  QStringLiteral("点位「%1」是只读的(传感器数据),不能写").arg(name));
    case qwhmi::plc::WriteGate::NotWritable:
        return ApiResponse::error(409, gate,
                                  QStringLiteral("点位「%1」是派生量,值由表达式算出,不能直接写").arg(name));
    case qwhmi::plc::WriteGate::NoPermission:
        return ApiResponse::error(403, gate,
                                  QStringLiteral("没有写权限"));
    case qwhmi::plc::WriteGate::TypeMismatch:
        return ApiResponse::error(400, gate,
                                  QStringLiteral("值适配不成点位「%1」的数据类型").arg(name));
    case qwhmi::plc::WriteGate::OutOfRange:
        return ApiResponse::error(400, gate,
                                  QStringLiteral("点位「%1」拒绝值 %2(超出设定范围)")
                                      .arg(name, out.typedValue.toString()));
    case qwhmi::plc::WriteGate::Ok:
        break;
    }
    return ApiResponse::error(500, QStringLiteral("internal_error"),
                              QStringLiteral("写入结果异常"));
}

ApiResponse RestApi::writeTagValue(const QString& name,
                                   const QByteArray& body,
                                   const QString& authorizationHeader) {
    // ===== 1. 先鉴权 =====
    const Authed a = authenticate(authorizationHeader);
    if (!a.ok) {
        qCWarning(hmiRest) << "[REST] 写请求被拒:" << name
                            << a.outcome.reasonCode();
        return ApiResponse::error(a.outcome.httpStatus(),
                                  a.outcome.reasonCode(),
                                  a.outcome.message());
    }

    // ===== 2. 解析请求体 =====
    QJsonObject obj;
    QString err;
    if (!parseJsonObject(body, &obj, &err)) {
        return ApiResponse::error(400, QStringLiteral("bad_request"), err);
    }
    if (!obj.contains(QStringLiteral("value"))) {
        return ApiResponse::error(400, QStringLiteral("missing_value"),
                                  QStringLiteral("请求体里没有 \"value\" 字段"));
    }
    const QJsonValue rawValue = obj.value(QStringLiteral("value"));
    if (rawValue.isNull() || rawValue.isUndefined()) {
        return ApiResponse::error(400, QStringLiteral("bad_value"),
                                  QStringLiteral("\"value\" 不能是 null"));
    }

    // ===== 3. 找变量 =====
    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if (!v) {
        return ApiResponse::error(404, QStringLiteral("not_found"),
                                  QStringLiteral("没有名为「%1」的点位").arg(name));
    }

    // ===== 4. 小数写整型点位:拒绝,别猜 =====
    //   底层 coerceToDataType 对 Double → Int 是【四舍五入】(toLongLong 的行为)。
    //   界面上无所谓(输入框只给整数),但接口上写 1.5 得到 2 属于"静默撒谎"。
    //   ⇒ 在 REST 这一层先挡掉,给一个明确错误。
    //   ★ 这条【只】加在 REST 上,不动公共层的 coerceToDataType ——
    //     公共层是控件和联动的共用通路,改它会波及既有的行为和判据。
    if (rawValue.isDouble() && isIntegralType(v->dataType())) {
        const double d = rawValue.toDouble();
        if (d != static_cast<double>(static_cast<qint64>(d))) {
            return ApiResponse::error(400, QStringLiteral("type_mismatch"),
                                      QStringLiteral("点位「%1」是整型,不能写小数 %2")
                                          .arg(name, QString::number(d)));
        }
    }

    // ===== 5. 走公共层那道闸 =====
    const qwhmi::plc::WriteOutcome out =
        qwhmi::plc::writeVariable(v, rawValue.toVariant(), a.outcome.role);

    if (!out.accepted()) {
        qwhmi::auth::AuditLog::instance().append(
            QStringLiteral("variable.write"), a.outcome.userName,
            qwhmi::auth::roleToString(a.outcome.role), name,
            QStringLiteral("gate=%1").arg(QString::fromLatin1(
                qwhmi::plc::WriteOutcome::gateName(out.gate))),
            QStringLiteral("rejected"));
        return writeGateError(name, out);
    }

    // ===== 6. 审计 + 回包 =====
    qwhmi::auth::AuditLog::instance().append(
        QStringLiteral("variable.write"), a.outcome.userName,
        qwhmi::auth::roleToString(a.outcome.role), name,
        QStringLiteral("value=%1").arg(out.typedValue.toString()),
        QStringLiteral("ok"));

    QJsonObject o;
    o.insert(QStringLiteral("ok"), true);
    o.insert(QStringLiteral("tag"), qwhmi::rest::tagToJson(*v));
    return ApiResponse::okObject(o);
}

// ===== token 端点 =====

ApiResponse RestApi::issueToken(const QByteArray& body) {
    QJsonObject obj;
    QString err;
    if (!parseJsonObject(body, &obj, &err)) {
        return ApiResponse::error(400, QStringLiteral("bad_request"), err);
    }

    const QString user = obj.value(QStringLiteral("username")).toString();
    const QString pass = obj.value(QStringLiteral("password")).toString();
    if (user.isEmpty() || pass.isEmpty()) {
        return ApiResponse::error(400, QStringLiteral("bad_request"),
                                  QStringLiteral("需要 \"username\" 和 \"password\""));
    }
    if (!users_) {
        return ApiResponse::error(503, QStringLiteral("no_user_manager"),
                                  QStringLiteral("本实例没有用户管理器,发不了 token"));
    }

    // ★ 有效期(可选)。不给 = 永不过期。
    qint64 ttl = 0;
    if (obj.contains(QStringLiteral("expires_in_seconds"))) {
        const QJsonValue jv = obj.value(QStringLiteral("expires_in_seconds"));
        if (!jv.isDouble()) {
            return ApiResponse::error(400, QStringLiteral("bad_request"),
                                      QStringLiteral("\"expires_in_seconds\" 必须是数字"));
        }
        const double d = jv.toDouble();
        if (d < 0) {
            return ApiResponse::error(400, QStringLiteral("bad_request"),
                                      QStringLiteral("\"expires_in_seconds\" 不能是负数"));
        }
        ttl = static_cast<qint64>(d);
        if (ttl > kMaxTokenTtlSeconds) ttl = kMaxTokenTtlSeconds;   // 截断,不报错
    }

    // ★ 认证失败【不区分】"用户不存在"和"密码错" —— 防用户名枚举。
    if (!users_->authenticate(user, pass)) {
        qCWarning(hmiRest) << "[REST] token 申请失败(用户名或密码不对)";
        return ApiResponse::error(401, QStringLiteral("invalid_credentials"),
                                  QStringLiteral("用户名或密码不对"));
    }

    const qwhmi::auth::User* u = users_->findUser(user);
    if (!u) {
        return ApiResponse::error(401, QStringLiteral("invalid_credentials"),
                                  QStringLiteral("用户名或密码不对"));
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qwhmi::auth::IssuedApiToken issued = qwhmi::auth::issueApiToken();

    qwhmi::auth::ApiToken rec;
    rec.id          = QUuid::createUuid().toString(QUuid::WithoutBraces);
    rec.userName    = u->name;
    rec.tokenHash   = issued.hash;
    rec.salt        = issued.salt;
    rec.createdAtMs = now;
    rec.expiresAtMs = (ttl > 0) ? (now + ttl * 1000) : 0;
    rec.revoked     = false;

    tokens_.append(rec);

    // ★ 存盘失败 ⇒ 这把 token 不能算数。
    //   发出去但没存下来:客户端今天能用,明天重启就没了 ——
    //   那是"看起来成功、其实没生效"的静默失败。
    if (!qwhmi::auth::ApiTokenStore::save(tokens_, tokenFilePath_)) {
        // ★ 按 id 摘掉,不用 removeOne ——
        //   removeOne 要 ApiToken 有 operator==,而 ApiToken 是纯数据
        //   (字段全公开、语义就是"这几列")。为了一个"摘掉刚加的那条"
        //   给它加一个 == 是把"比较语义"塞进数据结构里,不值当。
        for (int i = tokens_.size() - 1; i >= 0; --i) {
            if (tokens_.at(i).id == rec.id) {
                tokens_.removeAt(i);
                break;
            }
        }
        qCWarning(hmiRest) << "[REST] token 表存盘失败,本次签发作废:" << tokenFilePath_;
        return ApiResponse::error(500, QStringLiteral("token_store_error"),
                                  QStringLiteral("token 表存盘失败,本次签发作废"));
    }

    qwhmi::auth::AuditLog::instance().append(
        QStringLiteral("auth.token.issue"), u->name,
        qwhmi::auth::roleToString(u->role), rec.id,
        QStringLiteral("ttl=%1").arg(ttl), QStringLiteral("ok"));

    QJsonObject o;
    o.insert(QStringLiteral("token"), issued.token);      // ★ 明文,只在这里出现
    o.insert(QStringLiteral("token_id"), rec.id);
    o.insert(QStringLiteral("user"), rec.userName);
    o.insert(QStringLiteral("role"), qwhmi::auth::roleToString(u->role));
    if (rec.expiresAtMs > 0) {
        o.insert(QStringLiteral("expires_at"),
                 QDateTime::fromMSecsSinceEpoch(rec.expiresAtMs).toString(Qt::ISODate));
    } else {
        o.insert(QStringLiteral("expires_at"), QJsonValue(QJsonValue::Null));
    }
    ApiResponse r;
    r.status = 201;
    r.body   = o;
    return r;
}

ApiResponse RestApi::listMyTokens(const QString& authorizationHeader) {
    const Authed a = authenticate(authorizationHeader);
    if (!a.ok) {
        return ApiResponse::error(a.outcome.httpStatus(),
                                  a.outcome.reasonCode(), a.outcome.message());
    }

    QJsonArray arr;
    for (const qwhmi::auth::ApiToken& t : tokens_) {
        if (t.userName != a.outcome.userName) continue;   // 只列自己的
        QJsonObject o;
        o.insert(QStringLiteral("id"), t.id);
        o.insert(QStringLiteral("created_at"),
                 QDateTime::fromMSecsSinceEpoch(t.createdAtMs).toString(Qt::ISODate));
        if (t.expiresAtMs > 0) {
            o.insert(QStringLiteral("expires_at"),
                     QDateTime::fromMSecsSinceEpoch(t.expiresAtMs).toString(Qt::ISODate));
        } else {
            o.insert(QStringLiteral("expires_at"), QJsonValue(QJsonValue::Null));
        }
        o.insert(QStringLiteral("revoked"), t.revoked);
        arr.append(o);
    }

    QJsonObject o;
    o.insert(QStringLiteral("items"), arr);
    o.insert(QStringLiteral("count"), arr.size());
    return ApiResponse::okObject(o);
}

ApiResponse RestApi::revokeToken(const QByteArray& body,
                                 const QString& authorizationHeader) {
    const Authed a = authenticate(authorizationHeader);
    if (!a.ok) {
        return ApiResponse::error(a.outcome.httpStatus(),
                                  a.outcome.reasonCode(), a.outcome.message());
    }

    QJsonObject obj;
    QString err;
    if (!parseJsonObject(body, &obj, &err)) {
        return ApiResponse::error(400, QStringLiteral("bad_request"), err);
    }
    const QString id = obj.value(QStringLiteral("token_id")).toString();
    if (id.isEmpty()) {
        return ApiResponse::error(400, QStringLiteral("bad_request"),
                                  QStringLiteral("需要 \"token_id\""));
    }

    int idx = -1;
    for (int i = 0; i < tokens_.size(); ++i) {
        if (tokens_.at(i).id == id) { idx = i; break; }
    }
    if (idx < 0) {
        return ApiResponse::error(404, QStringLiteral("not_found"),
                                  QStringLiteral("没有 id 为「%1」的 token").arg(id));
    }

    // ★ 只能吊销自己的;Admin 能吊销任何人的。
    const bool isAdmin =
        qwhmi::auth::checkPermission(a.outcome.role, qwhmi::auth::Permission::ManageUsers);
    if (tokens_.at(idx).userName != a.outcome.userName && !isAdmin) {
        return ApiResponse::error(403, QStringLiteral("forbidden"),
                                  QStringLiteral("不能吊销别人的 token"));
    }

    tokens_[idx].revoked = true;
    if (!qwhmi::auth::ApiTokenStore::save(tokens_, tokenFilePath_)) {
        return ApiResponse::error(500, QStringLiteral("token_store_error"),
                                  QStringLiteral("token 表存盘失败,吊销没生效"));
    }

    qwhmi::auth::AuditLog::instance().append(
        QStringLiteral("auth.token.revoke"), a.outcome.userName,
        qwhmi::auth::roleToString(a.outcome.role), id, QString(),
        QStringLiteral("ok"));

    QJsonObject o;
    o.insert(QStringLiteral("ok"), true);
    o.insert(QStringLiteral("token_id"), id);
    return ApiResponse::okObject(o);
}

// ===== 内部 =====

RestApi::Authed RestApi::authenticate(const QString& authorizationHeader) {
    Authed out;

    // ★ 每次鉴权前按需重读 token 表(只在文件变了的时候真读)。
    //   为什么:吊销要在【别的客户端】上立刻生效 —— 内存里的表不重读的话,
    //   管理员吊销了一把 token,那个客户端还能继续用。
    if (autoReloadTokens_) {
        const QFileInfo fi(tokenFilePath_);
        const bool exists = fi.exists();
        const qint64 mtime = exists ? fi.lastModified().toMSecsSinceEpoch() : 0;
        const qint64 size  = exists ? fi.size() : 0;
        if (!tokenFileKnown_ || mtime != lastTokenMtime_ || size != lastTokenSize_) {
            reloadTokens();
        }
    }

    out.outcome = qwhmi::rest::authenticateBearer(authorizationHeader, tokens_,
                                                   users_,
                                                   QDateTime::currentMSecsSinceEpoch());
    out.ok = out.outcome.ok();
    return out;
}

} // namespace qwhmi::rest

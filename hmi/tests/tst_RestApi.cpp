// ============================================================================
// 阶段 G · G-38(2026-11-13)· tst_RestApi —— REST 业务处理(公共层)
//
// 【这一层是整个阶段 G 的主战场】
//   RestApi 不碰 socket,所以每条判据都能"直接打":
//       ApiResponse r = api.listTags(QUrlQuery());
//       QCOMPARE(r.status, 200);
//   RestServer 只是把这些函数挂到 URL 上(端到端那条在 tst_RestServer)。
//
// 【判据清单 —— 每条对应一种现场事故形态】
//
//  只读:
//   ① health 说自己活着
//   ② tags 列表带 count(客户端好知道要不要翻页)
//   ③ 单个点位查不到 = 404(不是 200 + 空对象)
//   ④ 查询参数不合法 = 400,而且要说清【是哪个参数】
//   ⑤ 报警历史【最新在前】(给上位机/看板用的接口)
//   ⑥ limit 取【最新的 N 条】
//   ⑦ area 的两种"空":没给(null)= 不筛;给了但是空的 = 只看未分配
//      ★ 这两个混了就是"拿筛选器制造一次静默失败"
//
//  写:
//   ⑧ 没 token = 401;token 不认识 = 401;只读角色 = 403
//   ⑨ 写成功 → 值更新 + 标脏 + 审计里是【token 的主人】
//   ⑩ 闸的映射:只读/派生量 = 409,类型不对/超范围 = 400,没这个点位 = 404
//   ⑪ 小数写整型点位 = 400(不是悄悄四舍五入)
//   ⑫ 请求体不是 JSON / 不是对象 / 没有 value / value 是 null = 400
//
//  token:
//   ⑬ 签发 = 201,明文只在这里出现一次
//   ⑭ ★ 用户名不存在与密码错【同一个错误码】(防用户名枚举)
//   ⑯ 只能吊销自己的;Admin 能吊销任何人的
//   ⑰ 吊销后那把 token 立刻不能用
//
// 【隔离】
//   ★ 数据目录(审计日志 / token 表)必须隔离到临时目录,
//   否则跑一次单测就把现场的 token 表覆盖了。
// ============================================================================

#include <QtTest>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrlQuery>

#include "Alarm.h"
#include "AlarmManager.h"
#include "Variable.h"
#include "VariableManager.h"
#include "auth/ApiTokenStore.h"
#include "auth/AuditLog.h"
#include "auth/Role.h"
#include "auth/UserManager.h"
#include "history/AlarmRecorder.h"
#include "rest/RestApi.h"

using namespace qwhmi::auth;
using namespace qwhmi::history;
using namespace qwhmi::rest;

namespace {

struct TokenBundle {
    QString plain;
    ApiToken rec;
};

// 造一把 token(明文 + 表里的记录)
TokenBundle makeToken(const QString& user) {
    TokenBundle b;
    const IssuedApiToken issued = issueApiToken();
    b.plain = issued.token;
    b.rec.id = QStringLiteral("id-") + user;
    b.rec.userName = user;
    b.rec.tokenHash = issued.hash;
    b.rec.salt = issued.salt;
    b.rec.createdAtMs = 1000;
    b.rec.revoked = false;
    return b;
}

} // namespace

// 一个能手动"触发"的 checker(照抄 tst_AlarmRecorder.cpp 的做法)
// ★ 放在匿名命名空间外面:moc 生成的代码要能看到这个类。
class TestChecker : public AlarmChecker {
    Q_OBJECT
public:
    explicit TestChecker(const QString& n, AlarmLevel lvl, QObject* parent = nullptr)
        : AlarmChecker(parent) { setName(n); setLevel(lvl); }
    void fireTrigger(const Alarm& a) { emit triggered(a); }
};

class TestRestApi : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    // ===== 只读 =====
    void health_reportsOk();
    void listTags_returnsItemsAndCount();
    void getTag_known_isOk();
    void getTag_unknown_is404();
    void listAlarms_badParam_is400AndNamesIt();
    void listAlarms_newestFirst();
    void listAlarms_limitTakesTheNewest();
    void listAlarms_areaEmpty_meansUnassignedOnly();
    void listAlarms_noArea_returnsEverything();
    void listActiveAlarms_returnsItemsAndCount();

    // ===== 写 =====
    void write_withoutToken_is401();
    void write_withUnknownToken_is401();
    void write_withViewerToken_is403();
    void write_withOperatorToken_succeeds();
    void write_success_auditsTheTokenOwner();
    void write_unknownTag_is404();
    void write_readOnlyTag_is409();
    void write_derivedTag_is409();
    void write_badJsonBody_is400();
    void write_bodyIsNotObject_is400();
    void write_missingValue_is400();
    void write_nullValue_is400();
    void write_fractionalIntoInt_is400();
    void write_outOfRange_is400();

    // ===== token =====
    void issueToken_valid_is201();
    void issueToken_plainTokenIsNotStored();
    void issueToken_unknownUserAndWrongPassword_shareTheSameCode();
    void issueToken_missingUsername_is400();
    void listMyTokens_onlyOwn();
    void listMyTokens_withoutToken_is401();
    void revoke_ownToken_makesItUnusable();
    void revoke_otherUsersToken_is403();
    void revoke_unknownId_is404();

private:
    // 现场装置
    QTemporaryDir tmp_;
    VariableManager* vars_ = nullptr;
    AlarmManager*   alarms_ = nullptr;
    AlarmRecorder*  recorder_ = nullptr;
    UserManager*    users_ = nullptr;
    RestApi*        api_ = nullptr;
    TestChecker*    checker_ = nullptr;

    TokenBundle opToken_;      // Operator
    TokenBundle viewerToken_;  // Viewer
    TokenBundle adminToken_;   // Admin

    QString authHeader(const TokenBundle& b) const {
        return QStringLiteral("Bearer ") + b.plain;
    }
    static QString tokenFilePath() {
        return QStandardPaths::writableLocation(QStandardPaths::TempLocation)
               + QStringLiteral("/hmi_rest_api_test/api_tokens.json");
    }
    // ★ token 表也放在隔离目录里 —— 现场那张表不能被单测覆盖
    QString tokenPath() const { return tmp_.path() + QStringLiteral("/api_tokens.json"); }
};

void TestRestApi::initTestCase() {
    QVERIFY(tmp_.isValid());
    const QString dir = tmp_.path();
    QDir().mkpath(dir);
    // ★ 隔离:审计日志、token 表都往临时目录写
    qputenv("HMI_DATA_DIR", dir.toUtf8());
}

void TestRestApi::cleanupTestCase() {
    qunsetenv("HMI_DATA_DIR");
}

void TestRestApi::init() {
    vars_    = new VariableManager;
    alarms_  = new AlarmManager;
    recorder_ = new AlarmRecorder;
    users_   = new UserManager;

    // ★ 每条用例都要一张【干净的】报警库 ——
    //   tmp_ 是【整个测试类共用】的,alarms.db 也就在同一个路径上,
    //   而 init() 只是重新 open 一遍 —— 库文件里上一条用例写的记录还在。
    //   于是"查出来 1 条"会变成"查出来 9 条"(9 = 前面积累的)。
    //   这种失败最烦人:看着像筛选器坏了,其实是数据没清干净。
    QFile::remove(tmp_.path() + QStringLiteral("/alarms.db"));

    QVERIFY(recorder_->open(tmp_.path() + QStringLiteral("/alarms.db")));
    recorder_->setSource(alarms_);

    checker_ = new TestChecker(QStringLiteral("温度高"), AlarmLevel::Critical, alarms_);
    QVERIFY(alarms_->addChecker(checker_));

    // 三个点位:可写 / 只读 / 整型
    QVERIFY(vars_->addVariable(
        new Variable("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite)));
    QVERIFY(vars_->addVariable(
        new Variable("Temp", 0x4002, Variable::DataType::Float, Variable::Access::ReadOnly)));
    QVERIFY(vars_->addVariable(
        new Variable("Count", 0x4003, Variable::DataType::Int16, Variable::Access::ReadWrite)));
    {
        Variable* d = new Variable("Derived", 0x4004, Variable::DataType::Float,
                                   Variable::Access::ReadWrite);
        d->setExpression(QStringLiteral("Speed + 1"));
        QVERIFY(vars_->addVariable(d));
    }
    // 一个带设定范围的点位
    {
        Variable* r = new Variable("Limited", 0x4005, Variable::DataType::Float,
                                   Variable::Access::ReadWrite);
        r->setRange(0.0, 100.0);
        QVERIFY(vars_->addVariable(r));
    }

    QVERIFY(users_->addUser(QStringLiteral("op1"), QStringLiteral("pw1"), Role::Operator));
    QVERIFY(users_->addUser(QStringLiteral("viewer1"), QStringLiteral("pw2"), Role::Viewer));
    QVERIFY(users_->addUser(QStringLiteral("admin1"), QStringLiteral("pw3"), Role::Admin));

    api_ = new RestApi(vars_, alarms_, recorder_, users_);
    api_->setTokenFilePath(tokenPath());

    opToken_    = makeToken(QStringLiteral("op1"));
    viewerToken_ = makeToken(QStringLiteral("viewer1"));
    adminToken_ = makeToken(QStringLiteral("admin1"));
    api_->setTokensForTesting({opToken_.rec, viewerToken_.rec, adminToken_.rec});

    AuditLog::instance().resetForTesting();
}

void TestRestApi::cleanup() {
    delete api_;
    api_ = nullptr;
    delete recorder_;
    recorder_ = nullptr;
    delete alarms_;
    alarms_ = nullptr;
    delete vars_;
    vars_ = nullptr;
    delete users_;
    users_ = nullptr;
}

// =============================================================================
// ① 只读端点
// =============================================================================

void TestRestApi::health_reportsOk() {
    const ApiResponse r = api_->health();
    QCOMPARE(r.status, 200);
    const QJsonObject o = r.body.toObject();
    QCOMPARE(o.value(QStringLiteral("status")).toString(), QStringLiteral("ok"));
    QVERIFY2(o.contains(QStringLiteral("tags")), "health 要报点位总数");
    QVERIFY(o.contains(QStringLiteral("active_alarms")));
    QVERIFY(o.contains(QStringLiteral("write_enabled")));
}

void TestRestApi::listTags_returnsItemsAndCount() {
    const ApiResponse r = api_->listTags(QUrlQuery());
    QCOMPARE(r.status, 200);
    const QJsonObject o = r.body.toObject();
    QVERIFY2(o.contains(QStringLiteral("items")), "★ 列表要带 items");
    QVERIFY2(o.contains(QStringLiteral("count")), "★ 列表要带 count(客户端好知道要不要翻页)");
    QCOMPARE(o.value(QStringLiteral("count")).toInt(),
             o.value(QStringLiteral("items")).toArray().size());
    QCOMPARE(o.value(QStringLiteral("count")).toInt(), vars_->count());
}

void TestRestApi::getTag_known_isOk() {
    const ApiResponse r = api_->getTag(QStringLiteral("Speed"));
    QCOMPARE(r.status, 200);
    QCOMPARE(r.body.toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("Speed"));
}

void TestRestApi::getTag_unknown_is404() {
    const ApiResponse r = api_->getTag(QStringLiteral("NoSuchTag"));
    QCOMPARE(r.status, 404);
    QVERIFY2(r.body.toObject().contains(QStringLiteral("error")),
             "★ 错误体要是 {error:{code,message}} —— 客户端统一按这个形状解析");
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("not_found"));
}

void TestRestApi::listAlarms_badParam_is400AndNamesIt() {
    const ApiResponse r = api_->listAlarms(QUrlQuery(QStringLiteral("limit=0")));
    QCOMPARE(r.status, 400);
    const QJsonObject err = r.body.toObject().value(QStringLiteral("error")).toObject();
    QCOMPARE(err.value(QStringLiteral("code")).toString(), QStringLiteral("bad_request"));
    QVERIFY2(err.value(QStringLiteral("message")).toString().contains(QStringLiteral("limit")),
             "★ 错误信息必须指出【是哪个参数】不对 —— 只说'参数错误'的话客户端不知道该改哪个");
}

void TestRestApi::listAlarms_newestFirst() {
    // ★ 报警历史按【时间倒序】返回(最新在前)——
    //   这是给上位机/看板用的监控接口,"最近 200 条"才是现场会问的问题。
    //   底层 query() 是升序(给界面看历史用的),这里反转。
    for (int i = 0; i < 3; ++i) {
        Alarm a;
        a.id_ = 1000 + i;
        a.name = QStringLiteral("温度高");
        a.variableName = QStringLiteral("Temp");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime().addSecs(i);
        checker_->fireTrigger(a);
    }

    const ApiResponse r = api_->listAlarms(QUrlQuery());
    QCOMPARE(r.status, 200);
    const QJsonArray items = r.body.toObject().value(QStringLiteral("items")).toArray();
    QVERIFY2(items.size() >= 3, "★ 三条报警应该都在");
    // id 越大 = 越新 ⇒ 第一个应该是 1002
    QCOMPARE(items.at(0).toObject().value(QStringLiteral("alarm_id")).toInteger(), 1002);
    QCOMPARE(items.at(items.size() - 1).toObject().value(QStringLiteral("alarm_id")).toInteger(),
             1000);
}

void TestRestApi::listAlarms_limitTakesTheNewest() {
    for (int i = 0; i < 5; ++i) {
        Alarm a;
        a.id_ = 2000 + i;
        a.name = QStringLiteral("温度高");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime().addSecs(i);
        checker_->fireTrigger(a);
    }

    const ApiResponse r = api_->listAlarms(QUrlQuery(QStringLiteral("limit=2")));
    QCOMPARE(r.status, 200);
    const QJsonArray items = r.body.toObject().value(QStringLiteral("items")).toArray();
    QCOMPARE(items.size(), 2);
    // ★ 取的是【最新的两条】,不是最旧的两条
    QCOMPARE(items.at(0).toObject().value(QStringLiteral("alarm_id")).toInteger(), 2004);
    QCOMPARE(items.at(1).toObject().value(QStringLiteral("alarm_id")).toInteger(), 2003);
}

void TestRestApi::listAlarms_areaEmpty_meansUnassignedOnly() {
    // ★ 两条:一条有区域、一条没有。
    //   area= (空) 只该返回"未分配"的那条 —— 不是全部,也不是零条。
    {
        Alarm a;
        a.id_ = 3001;
        a.name = QStringLiteral("温度高");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime();
        a.area = QStringLiteral("泵房");
        checker_->fireTrigger(a);
    }
    {
        Alarm a;
        a.id_ = 3002;
        a.name = QStringLiteral("压力低");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime();
        a.area = QString();          // 未分配
        checker_->fireTrigger(a);
    }

    const ApiResponse r = api_->listAlarms(QUrlQuery(QStringLiteral("area=")));
    QCOMPARE(r.status, 200);
    const QJsonArray items = r.body.toObject().value(QStringLiteral("items")).toArray();
    QVERIFY2(items.size() == 1,
             qPrintable(QStringLiteral("★ area= 只该返回未分配的那 1 条,实际 %1 条").arg(items.size())));
    QCOMPARE(items.at(0).toObject().value(QStringLiteral("alarm_id")).toInteger(), 3002);
}

void TestRestApi::listAlarms_noArea_returnsEverything() {
    {
        Alarm a;
        a.id_ = 4001;
        a.name = QStringLiteral("温度高");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime();
        a.area = QStringLiteral("泵房");
        checker_->fireTrigger(a);
    }
    {
        Alarm a;
        a.id_ = 4002;
        a.name = QStringLiteral("压力低");
        a.level = AlarmLevel::Critical;
        a.state = AlarmState::Active;
        a.triggeredAt = QDateTime::currentDateTime();
        a.area = QString();
        checker_->fireTrigger(a);
    }

    const ApiResponse r = api_->listAlarms(QUrlQuery());
    const QJsonArray items = r.body.toObject().value(QStringLiteral("items")).toArray();
    QVERIFY2(items.size() == 2, "★ 不给 area = 不筛 = 全部都要");
}

void TestRestApi::listActiveAlarms_returnsItemsAndCount() {
    Alarm a;
    a.id_ = 5001;
    a.name = QStringLiteral("温度高");
    a.level = AlarmLevel::Critical;
    a.state = AlarmState::Active;
    a.triggeredAt = QDateTime::currentDateTime();
    checker_->fireTrigger(a);

    const ApiResponse r = api_->listActiveAlarms();
    QCOMPARE(r.status, 200);
    const QJsonObject o = r.body.toObject();
    QVERIFY(o.contains(QStringLiteral("items")));
    QVERIFY(o.contains(QStringLiteral("count")));
    QVERIFY2(o.value(QStringLiteral("count")).toInt() >= 1, "刚触发的那条应该在活动报警里");
}

// =============================================================================
// ⑧ 写端点:鉴权
// =============================================================================

void TestRestApi::write_withoutToken_is401() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":1}"), QString());
    QCOMPARE(r.status, 401);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("missing_token"));
}

void TestRestApi::write_withUnknownToken_is401() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":1}"),
        QStringLiteral("Bearer deadbeef"));
    QCOMPARE(r.status, 401);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("unknown_token"));
}

void TestRestApi::write_withViewerToken_is403() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":1}"),
        authHeader(viewerToken_));
    QCOMPARE(r.status, 403);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("no_permission"));
    // ★ 值必须没被改
    QVERIFY(!vars_->findVariable(QStringLiteral("Speed"))->isDirty());
}

// =============================================================================
// ⑨ 写成功
// =============================================================================

void TestRestApi::write_withOperatorToken_succeeds() {
    Variable* v = vars_->findVariable(QStringLiteral("Speed"));
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":12.5}"),
        authHeader(opToken_));

    QCOMPARE(r.status, 200);
    QCOMPARE(r.body.toObject().value(QStringLiteral("ok")).toBool(), true);
    QCOMPARE(v->value().toFloat(), 12.5f);
    QVERIFY2(v->isDirty(), "★ 写成功必须标脏 —— 否则 WriteScheduler 不会把它写回 PLC");
    // 回包里带最新的点位
    QCOMPARE(r.body.toObject().value(QStringLiteral("tag")).toObject()
                 .value(QStringLiteral("value")).toDouble(), 12.5);
}

void TestRestApi::write_success_auditsTheTokenOwner() {
    // ★ 审计里必须是【token 的主人】,不是本机登录用户。
    //   REST 通道上没有"本机登录用户"这回事 ——
    //   记错人的话,事故复盘时看到的是另一个人的名字。
    api_->writeTagValue(QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":3}"),
                        authHeader(opToken_));

    QFile f(AuditLog::defaultFilePath());
    QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text),
             "审计文件打不开 —— 本用例验证不到任何东西");
    const QString text = QString::fromUtf8(f.readAll());
    f.close();

    QVERIFY2(text.contains(QStringLiteral("action=variable.write")),
             qPrintable(QStringLiteral("审计里没有这次写入,实际内容:\n%1").arg(text)));
    QVERIFY2(text.contains(QStringLiteral("user=op1")),
             qPrintable(QStringLiteral("审计里必须是 token 的主人 op1,实际内容:\n%1").arg(text)));
}

// =============================================================================
// ⑩ 闸 → 状态码
// =============================================================================

void TestRestApi::write_unknownTag_is404() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("NoSuchTag"), QByteArrayLiteral("{\"value\":1}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 404);
}

void TestRestApi::write_readOnlyTag_is409() {
    // 只读点位 → 409 Conflict(不是 403 —— 403 是"你不能写",409 是"这个点位不让写")
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Temp"), QByteArrayLiteral("{\"value\":1}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 409);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("read_only"));
}

void TestRestApi::write_derivedTag_is409() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Derived"), QByteArrayLiteral("{\"value\":1}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 409);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("not_writable"));
}

void TestRestApi::write_badJsonBody_is400() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{not json"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("bad_request"));
}

void TestRestApi::write_bodyIsNotObject_is400() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("[1,2,3]"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
}

void TestRestApi::write_missingValue_is400() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"val\":1}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("missing_value"));
}

void TestRestApi::write_nullValue_is400() {
    // ★ value 写成 null 不等于"不写" —— 那是"把值设成空",必须拒绝
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":null}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("bad_value"));
}

void TestRestApi::write_fractionalIntoInt_is400() {
    // ★★ 小数写整型点位必须被拒 ——
    //   底层 coerceToDataType 对 Double → Int 是【四舍五入】,
    //   接口上写 1.5 得到 2 属于"静默撒谎"。
    //   (这条只加在 REST 上,不动公共层的适配器 ——
    //    公共层是控件和联动的共用通路,改它会波及既有的行为。)
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Count"), QByteArrayLiteral("{\"value\":1.5}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("type_mismatch"));
    // ★ 也不能真的写进去(1.5 → 2)
    QVERIFY(!vars_->findVariable(QStringLiteral("Count"))->isDirty());
}

void TestRestApi::write_outOfRange_is400() {
    const ApiResponse r = api_->writeTagValue(
        QStringLiteral("Limited"), QByteArrayLiteral("{\"value\":150}"),
        authHeader(opToken_));
    QCOMPARE(r.status, 400);
    QCOMPARE(r.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("out_of_range"));
}

// =============================================================================
// ⑬⑭⑯⑰ token 端点
// =============================================================================

void TestRestApi::issueToken_valid_is201() {
    const ApiResponse r = api_->issueToken(
        QByteArrayLiteral("{\"username\":\"op1\",\"password\":\"pw1\"}"));
    QCOMPARE(r.status, 201);
    const QJsonObject o = r.body.toObject();
    QVERIFY2(!o.value(QStringLiteral("token")).toString().isEmpty(), "★ 必须回明文 token");
    QVERIFY(!o.value(QStringLiteral("token_id")).toString().isEmpty());
    QCOMPARE(o.value(QStringLiteral("user")).toString(), QStringLiteral("op1"));
    QCOMPARE(o.value(QStringLiteral("role")).toString(), QStringLiteral("operator"));
    QVERIFY2(o.value(QStringLiteral("expires_at")).isNull(), "不给有效期 = 永不过期 ⇒ null");
}

void TestRestApi::issueToken_plainTokenIsNotStored() {
    const ApiResponse r = api_->issueToken(
        QByteArrayLiteral("{\"username\":\"op1\",\"password\":\"pw1\"}"));
    const QString plain = r.body.toObject().value(QStringLiteral("token")).toString();
    QVERIFY(!plain.isEmpty());

    // ★ 服务端只存哈希 —— 文件里不能有明文
    QFile f(tokenPath());
    QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text), "token 表文件不存在");
    const QString text = QString::fromUtf8(f.readAll());
    f.close();
    QVERIFY2(!text.contains(plain), "★ token 表里绝不能出现明文 token");
}

void TestRestApi::issueToken_unknownUserAndWrongPassword_shareTheSameCode() {
    // ★ 防用户名枚举:两种失败必须长得一模一样 ——
    //   否则攻击者能拿接口枚举出"哪些用户名存在"。
    const ApiResponse r1 = api_->issueToken(
        QByteArrayLiteral("{\"username\":\"nosuchuser\",\"password\":\"pw1\"}"));
    const ApiResponse r2 = api_->issueToken(
        QByteArrayLiteral("{\"username\":\"op1\",\"password\":\"wrong\"}"));

    QCOMPARE(r1.status, 401);
    QCOMPARE(r2.status, 401);
    QCOMPARE(r1.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             r2.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString());
}

void TestRestApi::issueToken_missingUsername_is400() {
    const ApiResponse r = api_->issueToken(QByteArrayLiteral("{\"password\":\"pw1\"}"));
    QCOMPARE(r.status, 400);
}

void TestRestApi::listMyTokens_onlyOwn() {
    // op1 的 token + admin1 的 token 都签发过,op1 只该看到自己的
    const ApiResponse issue = api_->issueToken(
        QByteArrayLiteral("{\"username\":\"admin1\",\"password\":\"pw3\"}"));
    QVERIFY(issue.status == 201);

    const ApiResponse r = api_->listMyTokens(authHeader(opToken_));
    QCOMPARE(r.status, 200);
    const QJsonArray items = r.body.toObject().value(QStringLiteral("items")).toArray();
    QVERIFY2(items.size() == 1,
             qPrintable(QStringLiteral("★ 只能看到自己的 token,实际 %1 条").arg(items.size())));
    QCOMPARE(items.at(0).toObject().value(QStringLiteral("id")).toString(),
             opToken_.rec.id);
}

void TestRestApi::listMyTokens_withoutToken_is401() {
    const ApiResponse r = api_->listMyTokens(QString());
    QCOMPARE(r.status, 401);
}

void TestRestApi::revoke_ownToken_makesItUnusable() {
    // 吊销自己的 token
    const ApiResponse r = api_->revokeToken(
        QByteArrayLiteral("{\"token_id\":\"id-op1\"}"), authHeader(opToken_));
    QCOMPARE(r.status, 200);
    QCOMPARE(r.body.toObject().value(QStringLiteral("ok")).toBool(), true);

    // ★ 吊销之后这把 token 立刻不能用
    const ApiResponse w = api_->writeTagValue(
        QStringLiteral("Speed"), QByteArrayLiteral("{\"value\":1}"),
        authHeader(opToken_));
    QCOMPARE(w.status, 401);
    QCOMPARE(w.body.toObject().value(QStringLiteral("error")).toObject()
                 .value(QStringLiteral("code")).toString(),
             QStringLiteral("revoked"));
}

void TestRestApi::revoke_otherUsersToken_is403() {
    // op1 想吊销 admin1 的 token ⇒ 403
    const ApiResponse r = api_->revokeToken(
        QByteArrayLiteral("{\"token_id\":\"id-admin1\"}"), authHeader(opToken_));
    QCOMPARE(r.status, 403);
}

void TestRestApi::revoke_unknownId_is404() {
    const ApiResponse r = api_->revokeToken(
        QByteArrayLiteral("{\"token_id\":\"no-such-id\"}"), authHeader(opToken_));
    QCOMPARE(r.status, 404);
}

QTEST_MAIN(TestRestApi)
#include "tst_RestApi.moc"

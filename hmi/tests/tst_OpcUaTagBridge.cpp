// ============================================================================
// 阶段 G · G1(2026-11-13)· tst_OpcUaTagBridge —— 点位桥(读写语义层)
// ============================================================================
//
// 【这一层在验什么】
//   "读一个点位 / 写一个点位"的【语义】 —— 不用起服务器。
//   它验的是:
//     · 点位在 / 不在,类型对不对,能不能写
//     · 读不到的时候,回的是【哪一种】状态码
//       (点位没了 vs 还没数据 —— 这两件事给客户端的处置完全不同)
//     · ★ 写必须走【公共写闸】(src/plc/VariableWriteRequest.h)
//       —— 跟画面写回同一道闸,不是另写一份
//     · 每次写都进审计日志(成功和被拒都记)
//
// 【为什么它必须跟服务器分开】
//   起服务器才能验的是"网络上这一路通不通";
//   而这里的每一条判据,红了都能立刻说出"是语义错了,还是网络没通"——
//   因为它根本不碰网络。混在一起的话,一次红是哪种错说不清。
//
// 【判据清单】
//   ① 点位存在性 / 类型 / 可写性
//   ② 读:有值 → 拿到值;还没数据 → BadWaitingForInitialData(不是错)
//   ③ 读:点位没了 → BadNodeIdUnknown
//   ④ 写:成功 → 变量值变了 + 标了脏(WriteScheduler 才知道要写回 PLC)
//   ⑤ 写:只读点位 → BadNotWritable
//   ⑥ 写:超范围 → BadOutOfRange
//   ⑦ 写:类型不合 → BadTypeMismatch
//   ⑧ 写:点位没了 → BadNodeIdUnknown
//   ⑨ 闸门 → 状态码的映射表(七种,一个不多一个不少)
//   ⑩ 写成功和写被拒,审计日志里都要有
// ============================================================================

#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

#include "Variable.h"
#include "VariableManager.h"
#include "auth/AuditLog.h"
#include "opcua/OpcUaTagBridge.h"
#include "util/Paths.h"

using namespace qwhmi::opcua;

class tst_OpcUaTagBridge : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();

    void statusForGateCoversEveryGate();
    void findsTags();
    void readsValue();
    void readWithoutDataIsWaitingNotError();
    void readUnknownTagIsNodeIdUnknown();
    void readsVariantWithDeclaredType();

    void writesValueAndMarksDirty();
    void writeToReadOnlyIsRejected();
    void writeOutOfRangeIsRejected();
    void writeWithWrongTypeIsRejected();
    void writeToUnknownTagIsRejected();

    void everyWriteIsAudited();

private:
    QScopedPointer<QTemporaryDir>   m_dataDir;
    QScopedPointer<VariableManager>  m_vars;
    QScopedPointer<TagBridge>        m_bridge;
    Variable*  m_speed    = nullptr;
    Variable*  m_temp     = nullptr;
    Variable*  m_setpoint = nullptr;
};

// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::initTestCase()
{
    // ★ 审计日志要落到临时目录 —— 否则单测会往真实的
    //   %LOCALAPPDATA%\QianWei\HMI\audit-*.log 里写"opcua 写过 Speed"，
    //   污染真实审计记录(现场复盘时会看到一条根本没发生过的写)。
    //   覆盖方式只有一个:HMI_DATA_DIR(见 util/Paths.h ——
    //   改 LOCALAPPDATA 是【没用的】,Qt 在 Windows 上不认它)。
    m_dataDir.reset(new QTemporaryDir);
    QVERIFY(m_dataDir->isValid());
    qputenv("HMI_DATA_DIR", m_dataDir->path().toUtf8());

    // 单例可能已经被别的用例打开过 ⇒ 先复位
    qwhmi::auth::AuditLog::instance().resetForTesting();
}

void tst_OpcUaTagBridge::cleanupTestCase()
{
    qwhmi::auth::AuditLog::instance().resetForTesting();
    qunsetenv("HMI_DATA_DIR");
    m_dataDir.reset();
}

void tst_OpcUaTagBridge::init()
{
    m_vars.reset(new VariableManager);
    m_bridge.reset(new TagBridge(m_vars.get()));

    // 一个可读可写的浮点点位
    m_speed = new Variable(QStringLiteral("Speed"), 0, Variable::DataType::Float,
                           Variable::Access::ReadWrite);
    m_vars->addVariable(m_speed);

    // 一个只读点位(传感器)
    m_temp = new Variable(QStringLiteral("Temp"), 1, Variable::DataType::Int16,
                          Variable::Access::ReadOnly);
    m_vars->addVariable(m_temp);

    // 一个有范围的点位(设定 0~3000)
    m_setpoint = new Variable(QStringLiteral("Setpoint"), 2, Variable::DataType::Int32,
                               Variable::Access::ReadWrite);
    m_setpoint->setRange(QVariant(0), QVariant(3000));
    m_vars->addVariable(m_setpoint);
}

// ---------------------------------------------------------------------------
// ⑨ 闸门 → 状态码映射表
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::statusForGateCoversEveryGate()
{
    using qwhmi::plc::WriteGate;

    QCOMPARE(statusForGate(WriteGate::Ok),           UA_STATUSCODE_GOOD);
    QCOMPARE(statusForGate(WriteGate::NoVariable),   UA_STATUSCODE_BADNODEIDUNKNOWN);
    QCOMPARE(statusForGate(WriteGate::ReadOnly),     UA_STATUSCODE_BADNOTWRITABLE);
    QCOMPARE(statusForGate(WriteGate::NotWritable),  UA_STATUSCODE_BADNOTWRITABLE);
    QCOMPARE(statusForGate(WriteGate::NoPermission), UA_STATUSCODE_BADUSERACCESSDENIED);
    QCOMPARE(statusForGate(WriteGate::TypeMismatch), UA_STATUSCODE_BADTYPEMISMATCH);
    QCOMPARE(statusForGate(WriteGate::OutOfRange),   UA_STATUSCODE_BADOUTOFRANGE);
}

// ---------------------------------------------------------------------------
// ① 点位存在性 / 类型 / 可写性
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::findsTags()
{
    QVERIFY(m_bridge->hasTag(QStringLiteral("Speed")));
    QVERIFY(!m_bridge->hasTag(QStringLiteral("NoSuchTag")));

    UaType t = UaType::Boolean;
    QVERIFY(m_bridge->typeFor(QStringLiteral("Speed"), &t));
    QCOMPARE(int(t), int(UaType::Float));

    QVERIFY(!m_bridge->typeFor(QStringLiteral("NoSuchTag"), &t));

    QVERIFY(m_bridge->writableFor(QStringLiteral("Speed")));
    QVERIFY(!m_bridge->writableFor(QStringLiteral("Temp")));
    QVERIFY(!m_bridge->writableFor(QStringLiteral("NoSuchTag")));
}

// ---------------------------------------------------------------------------
// ② 读:有值
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::readsValue()
{
    m_speed->setValue(QVariant(12.5f));

    QVariant out;
    UA_StatusCode st = UA_STATUSCODE_BADUNEXPECTEDERROR;
    QVERIFY(m_bridge->readValue(QStringLiteral("Speed"), &out, &st));
    QCOMPARE(st, UA_STATUSCODE_GOOD);
    QCOMPARE(out.toFloat(), 12.5f);
}

// ---------------------------------------------------------------------------
// ② 读:还没数据 —— 是"等一下",不是"出错了"
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::readWithoutDataIsWaitingNotError()
{
    // 刚建好的变量还没有值(第一次轮询回包才有)
    QVERIFY(!m_speed->value().isValid());

    QVariant out;
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->readValue(QStringLiteral("Speed"), &out, &st));

    // ★ 关键:必须是 BadWaitingForInitialData,不能是 BadInternalError ——
    //   前者告诉客户端"等一下就好",后者会被当成故障弹告警。
    QCOMPARE(st, UA_STATUSCODE_BADWAITINGFORINITIALDATA);
}

// ---------------------------------------------------------------------------
// ③ 读:点位没了
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::readUnknownTagIsNodeIdUnknown()
{
    QVariant out;
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->readValue(QStringLiteral("Gone"), &out, &st));
    QCOMPARE(st, UA_STATUSCODE_BADNODEIDUNKNOWN);
}

// ---------------------------------------------------------------------------
// 读出来的 variant 必须带着变量【声明的类型】
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::readsVariantWithDeclaredType()
{
    m_setpoint->setValue(QVariant(qint32(1234)));

    UA_Variant v;
    UA_Variant_init(&v);
    UA_StatusCode st = UA_STATUSCODE_BADUNEXPECTEDERROR;
    QVERIFY(m_bridge->readVariant(QStringLiteral("Setpoint"), &v, &st));
    QCOMPARE(st, UA_STATUSCODE_GOOD);

    // 类型要跟声明的一致(客户端按节点的 dataType 解析)
    QVERIFY(v.type == &UA_TYPES[UA_TYPES_INT32]);
    QCOMPARE(*static_cast<UA_Int32*>(v.data), 1234);

    UA_Variant_clear(&v);
}

// ---------------------------------------------------------------------------
// ④ 写:成功 → 值变了 + 标了脏
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::writesValueAndMarksDirty()
{
    QVERIFY(!m_speed->isDirty());

    UA_StatusCode st = UA_STATUSCODE_BADUNEXPECTEDERROR;
    QVERIFY(m_bridge->writeValue(QStringLiteral("Speed"), QVariant(42.5f), &st));
    QCOMPARE(st, UA_STATUSCODE_GOOD);

    QCOMPARE(m_speed->value().toFloat(), 42.5f);
    // ★ markDirty 必须在 —— 漏了它,值改了但永远不会写回 PLC,
    //   而那种故障现场是"看起来完全正常"。
    QVERIFY(m_speed->isDirty());
}

// ---------------------------------------------------------------------------
// ⑤ 写:只读点位
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::writeToReadOnlyIsRejected()
{
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->writeValue(QStringLiteral("Temp"), QVariant(qint16(50)), &st));
    QCOMPARE(st, UA_STATUSCODE_BADNOTWRITABLE);
    QVERIFY(!m_temp->value().isValid());   // 值没被动过
}

// ---------------------------------------------------------------------------
// ⑥ 写:超范围
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::writeOutOfRangeIsRejected()
{
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->writeValue(QStringLiteral("Setpoint"), QVariant(qint32(5000)), &st));
    QCOMPARE(st, UA_STATUSCODE_BADOUTOFRANGE);
    QVERIFY(!m_setpoint->value().isValid());

    // 范围内的要能写进去
    QVERIFY(m_bridge->writeValue(QStringLiteral("Setpoint"), QVariant(qint32(1500)), &st));
    QCOMPARE(st, UA_STATUSCODE_GOOD);
    QCOMPARE(m_setpoint->value().toInt(), 1500);
}

// ---------------------------------------------------------------------------
// ⑦ 写:类型不合
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::writeWithWrongTypeIsRejected()
{
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->writeValue(QStringLiteral("Speed"),
                                  QVariant(QStringLiteral("abc")), &st));
    QCOMPARE(st, UA_STATUSCODE_BADTYPEMISMATCH);
    QVERIFY(!m_speed->value().isValid());
}

// ---------------------------------------------------------------------------
// ⑧ 写:点位没了
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::writeToUnknownTagIsRejected()
{
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    QVERIFY(!m_bridge->writeValue(QStringLiteral("Gone"), QVariant(1.0f), &st));
    QCOMPARE(st, UA_STATUSCODE_BADNODEIDUNKNOWN);
}

// ---------------------------------------------------------------------------
// ⑩ 每次写都进审计
// ---------------------------------------------------------------------------
void tst_OpcUaTagBridge::everyWriteIsAudited()
{
    UA_StatusCode st = UA_STATUSCODE_GOOD;

    // 一次成功
    QVERIFY(m_bridge->writeValue(QStringLiteral("Speed"), QVariant(1.0f), &st));
    // 一次被拒
    QVERIFY(!m_bridge->writeValue(QStringLiteral("Temp"), QVariant(qint16(1)), &st));

    const QString path = qwhmi::auth::AuditLog::defaultFilePath();
    QFile f(path);
    QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text),
             qPrintable(QStringLiteral("审计日志没生成:%1").arg(path)));
    const QString content = QString::fromUtf8(f.readAll());
    f.close();

    QVERIFY2(content.contains(QStringLiteral("action=variable.write")),
             qPrintable(QStringLiteral("审计日志里没有 variable.write:\n%1").arg(content)));
    QVERIFY2(content.contains(QStringLiteral("user=opcua")),
             qPrintable(QStringLiteral("审计日志里没有标出是 OPC UA 写的:\n%1").arg(content)));
    QVERIFY2(content.contains(QStringLiteral("target=Speed")),
             qPrintable(QStringLiteral("审计日志里没有点名点位:\n%1").arg(content)));
    // 被拒的那次也要记(result=rejected)——
    //   只记成功的审计日志,等于"没发生过的写"的证据被抹掉了。
    QVERIFY2(content.contains(QStringLiteral("result=rejected")),
             qPrintable(QStringLiteral("审计日志里没有被拒的写:\n%1").arg(content)));
}

// ★ GUILESS 而不是 APPLESS:appDataDir() 会问 QStandardPaths,
//   而它要有一个 QCoreApplication 才给得出稳定答案。
QTEST_GUILESS_MAIN(tst_OpcUaTagBridge)
#include "tst_OpcUaTagBridge.moc"

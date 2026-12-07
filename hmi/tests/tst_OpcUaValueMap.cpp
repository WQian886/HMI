// ============================================================================
// 阶段 G · G1(2026-11-13)· tst_OpcUaValueMap —— 值类型映射(纯函数层)
// ============================================================================
//
// 【这一层在验什么】
//   工程的 Variable 声明类型 ↔ OPC UA 内置类型,以及两边的值怎么互转。
//
// 【为什么它必须单独一个文件】
//   类型映射是最容易出错的一块,而且错法【现场看不出来】:
//     · UInt16 的负数回绕(int -1 → 65535)
//       现场表现是"我明明要停机,设备跑到了最高速" —— 比报错危险得多。
//     · 字符串塞进 Float 变成 0
//       现场表现是"值莫名其妙变成 0"。
//   它是纯函数 ⇒ 判据可以直接调它,不用起服务器、不用连 PLC。
//   (起服务器才能验的那些,是 tst_OpcUaServer 的事。)
//
// 【判据清单】
//   ① 五种 Variable 类型各自对应哪个 UA 类型(别把 UInt16 映成 Int16)
//   ② Float / Int32 / UInt16 / Bool 的值能正确装进对应 UA 类型
//   ③ 装不进去的必须【装不进去】,不许悄悄变成 0
//   ④ ★ UInt16 的负数不许回绕
//   ⑤ UInt16 超 65535 不许截断
//   ⑥ fromUaVariant 保持"UA 那边是什么类型就是什么类型"
//   ⑦ uaToQVariant 按【变量声明的类型】解读(数值之间可互读),
//      而且装出来的 QVariant 类型必须【精确等于】声明类型
//      (Variable::setValue 是严格 typeId 相等 —— 装成 Double 就写不进去)
//   ⑧ 超出声明类型表示范围的值必须被拒(不许截断/回绕)
// ============================================================================

#include <QtTest>

#include "Variable.h"
#include "opcua/OpcUaValueMap.h"

using namespace qwhmi::opcua;

namespace {

// 造一个 UA_Variant(标量),用完自己清
struct VariantGuard {
    UA_Variant v;
    VariantGuard() { UA_Variant_init(&v); }
    ~VariantGuard() { UA_Variant_clear(&v); }
};

} // namespace

class tst_OpcUaValueMap : public QObject {
    Q_OBJECT

private slots:
    void typeMapping_data();
    void typeMapping();

    void valueRoundTrip_data();
    void valueRoundTrip();

    void rejectsWrongType_data();
    void rejectsWrongType();

    void uint16DoesNotWrapAround();
    void uint16RejectsOverflow();

    void fromUaVariantKeepsUaType();
    void uaToQVariantUsesDeclaredType();
    void uaToQVariantRejectsValueOutOfDeclaredRange();
};

// ---------------------------------------------------------------------------
// ① 类型映射
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::typeMapping_data()
{
    QTest::addColumn<int>("varType");
    QTest::addColumn<int>("uaType");

    QTest::newRow("Bool")   << int(Variable::DataType::Bool)   << int(UaType::Boolean);
    QTest::newRow("Int16")  << int(Variable::DataType::Int16)  << int(UaType::Int16);
    QTest::newRow("UInt16") << int(Variable::DataType::UInt16) << int(UaType::UInt16);
    QTest::newRow("Int32")  << int(Variable::DataType::Int32)  << int(UaType::Int32);
    QTest::newRow("Float")  << int(Variable::DataType::Float)  << int(UaType::Float);
}

void tst_OpcUaValueMap::typeMapping()
{
    QFETCH(int, varType);
    QFETCH(int, uaType);

    const UaType mapped = uaTypeFor(static_cast<Variable::DataType>(varType));
    QCOMPARE(int(mapped), uaType);

    // 名字和 UA_TYPES 表要对得上 —— 不然 uaDataType() 查表会查错行
    const UA_DataType* dt = uaDataType(mapped);
    QVERIFY(dt != nullptr);
    QCOMPARE(dt, &UA_TYPES[static_cast<size_t>(mapped)]);
    QVERIFY(QString::fromLatin1(uaTypeName(mapped)).size() > 0);
}

// ---------------------------------------------------------------------------
// ② 值能正确装进去
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::valueRoundTrip_data()
{
    QTest::addColumn<int>("varType");
    QTest::addColumn<QVariant>("value");

    QTest::newRow("Bool-true")   << int(Variable::DataType::Bool)   << QVariant(true);
    QTest::newRow("Bool-false")  << int(Variable::DataType::Bool)   << QVariant(false);
    QTest::newRow("Int16")       << int(Variable::DataType::Int16)  << QVariant(qint16(-1234));
    QTest::newRow("UInt16")      << int(Variable::DataType::UInt16) << QVariant(quint16(65535));
    QTest::newRow("Int32")       << int(Variable::DataType::Int32)  << QVariant(qint32(-70000));
    QTest::newRow("Float")       << int(Variable::DataType::Float)  << QVariant(3.5f);
}

void tst_OpcUaValueMap::valueRoundTrip()
{
    QFETCH(int, varType);
    QFETCH(QVariant, value);

    const Variable::DataType dt = static_cast<Variable::DataType>(varType);
    const UaType ua = uaTypeFor(dt);

    VariantGuard g;
    QVERIFY2(toUaVariant(value, ua, &g.v), "这个值应该能装进对应类型");
    QVERIFY(g.v.data != nullptr);
    QCOMPARE(g.v.arrayLength, size_t(0));

    // 再读回来:数值应该相等(浮点用容差)
    QVariant back;
    QVERIFY(fromUaVariant(&g.v, &back));

    if(dt == Variable::DataType::Float)
        // ★ 带容差的比较不能写 QCOMPARE(a, b, 1e-6) ——
        //   QCOMPARE 只接受两个参数(第三个被当多余参数丢掉,还会报 C4002),
        //   本 Qt 版本也没有 QCOMPARE3 ⇒ 自己算差值。
        QVERIFY(qAbs(back.toFloat() - value.toFloat()) <= 1e-6f);
    else if(dt == Variable::DataType::Bool)
        QCOMPARE(back.toBool(), value.toBool());
    else
        QCOMPARE(back.toLongLong(), value.toLongLong());
}

// ---------------------------------------------------------------------------
// ③ 装不进去的类型必须【装不进去】
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::rejectsWrongType_data()
{
    QTest::addColumn<int>("uaType");
    QTest::addColumn<QVariant>("value");

    QTest::newRow("字符串塞进Float")   << int(UaType::Float)   << QVariant(QStringLiteral("abc"));
    QTest::newRow("字符串塞进Int32")   << int(UaType::Int32)   << QVariant(QStringLiteral("12"));
    QTest::newRow("字符串塞进Boolean") << int(UaType::Boolean) << QVariant(QStringLiteral("true"));
}

void tst_OpcUaValueMap::rejectsWrongType()
{
    QFETCH(int, uaType);
    QFETCH(QVariant, value);

    VariantGuard g;
    // ★ 断言的是"拒绝",而不是"变成 0"。
    //   变成 0 的话,现场表现是"值莫名其妙变成 0" —— 那是最难查的一种。
    QVERIFY2(!toUaVariant(value, static_cast<UaType>(uaType), &g.v),
             "装不进去的值必须被拒绝,不许悄悄变成 0");
    QVERIFY(g.v.data == nullptr);
}

// ---------------------------------------------------------------------------
// ④ ★ UInt16 负数不许回绕
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::uint16DoesNotWrapAround()
{
    VariantGuard g;
    // -1 回绕成 65535 的现场表现:操作员说"停机",设备跑到最高速。
    QVERIFY2(!toUaVariant(QVariant(qint16(-1)), UaType::UInt16, &g.v),
             "负数必须被拒绝,不能回绕成 65535");
    QVERIFY(g.v.data == nullptr);

    // 同一个道理:-1 作为 int 也一样
    VariantGuard g2;
    QVERIFY(!toUaVariant(QVariant(-1), UaType::UInt16, &g2.v));
    QVERIFY(g2.v.data == nullptr);
}

// ---------------------------------------------------------------------------
// ⑤ UInt16 超上限不许截断
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::uint16RejectsOverflow()
{
    VariantGuard g;
    QVERIFY(!toUaVariant(QVariant(65536), UaType::UInt16, &g.v));
    QVERIFY(g.v.data == nullptr);

    VariantGuard g2;
    QVERIFY(!toUaVariant(QVariant(qint64(100000)), UaType::UInt16, &g2.v));
    QVERIFY(g2.v.data == nullptr);
}

// ---------------------------------------------------------------------------
// ⑥ fromUaVariant 保持 UA 那边的类型
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::fromUaVariantKeepsUaType()
{
    UA_Int32 raw = -42;
    UA_Variant v;
    UA_Variant_init(&v);
    UA_Variant_setScalarCopy(&v, &raw, &UA_TYPES[UA_TYPES_INT32]);

    QVariant out;
    QVERIFY(fromUaVariant(&v, &out));
    QCOMPARE(out.userType(), int(QMetaType::Int));
    QCOMPARE(out.toInt(), -42);

    UA_Variant_clear(&v);
}

// ---------------------------------------------------------------------------
// ⑦ uaToQVariant 按变量声明的类型解读
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::uaToQVariantUsesDeclaredType()
{
    // UA 那边发的是 Int32,变量声明的是 Float ⇒ 应当按 Float 解读
    UA_Int32 raw = 7;
    UA_Variant v;
    UA_Variant_init(&v);
    UA_Variant_setScalarCopy(&v, &raw, &UA_TYPES[UA_TYPES_INT32]);

    QVariant out;
    QVERIFY(uaToQVariant(&v, Variable::DataType::Float, &out));
    QCOMPARE(out.toFloat(), 7.0f);
    // ★ 装箱的 QVariant 类型必须【精确等于】变量声明的类型 ——
    //   Variable::setValue 是严格 typeId 相等(Variable.cpp:32-42),
    //   装成 Double 写进 Float 点位 = 直接被拒 = "写进去没反应"。
    QCOMPARE(out.userType(), int(QMetaType::Float));

    // 同一个 variant,变量声明 Bool ⇒ 非零即 true
    QVariant outBool;
    QVERIFY(uaToQVariant(&v, Variable::DataType::Bool, &outBool));
    QCOMPARE(outBool.toBool(), true);
    QCOMPARE(outBool.userType(), int(QMetaType::Bool));

    UA_Variant_clear(&v);
}

// ---------------------------------------------------------------------------
// 超出声明类型表示范围的值必须被拒(不许截断)
// ---------------------------------------------------------------------------
void tst_OpcUaValueMap::uaToQVariantRejectsValueOutOfDeclaredRange()
{
    // 70000 塞进 Int16:截断就是 4464 —— 现场表现是"值莫名其妙变了"
    UA_Int32 tooBig = 70000;
    UA_Variant v;
    UA_Variant_init(&v);
    UA_Variant_setScalarCopy(&v, &tooBig, &UA_TYPES[UA_TYPES_INT32]);

    QVariant out;
    QVERIFY2(!uaToQVariant(&v, Variable::DataType::Int16, &out),
             "超出 Int16 范围的值必须被拒,不许截断");
    QVERIFY(!out.isValid());

    // -1 塞进 UInt16:截断就是 65535 —— "我明明要停机,设备跑到最高速"
    UA_Int32 negative = -1;
    UA_Variant v2;
    UA_Variant_init(&v2);
    UA_Variant_setScalarCopy(&v2, &negative, &UA_TYPES[UA_TYPES_INT32]);

    QVariant out2;
    QVERIFY2(!uaToQVariant(&v2, Variable::DataType::UInt16, &out2),
             "负数塞进 UInt16 必须被拒,不许回绕成 65535");
    QVERIFY(!out2.isValid());

    UA_Variant_clear(&v);
    UA_Variant_clear(&v2);
}

QTEST_APPLESS_MAIN(tst_OpcUaValueMap)
#include "tst_OpcUaValueMap.moc"

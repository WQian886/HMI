// ============================================================================
// 阶段 G · G-32(2026-11-13)· tst_VariableWriteRequest —— 变量写入闸(公共层)
//
// 【这一层为什么必须有判据】
//   写闸原来住在 src/widgets/base/ControlBase.cpp:writeToPlc 里,
//   阶段 G 开了第二条写通道(REST 远程写)。闸有两份 = 两个真相:
//     画面上写不进的值,接口能写进去;
//     画面上被拒的值,接口不拒。
//   现场表现:"操作员说这个点位不让写,脚本一写就进去了。"
//   ⇒ 闸抽到 src/plc/VariableWriteRequest.cpp,两边共用一份,
//     本文件钉的是【那份公共实现】的行为 —— 它一旦漂了,两条通道一起坏。
//
// 【判据清单(每条对应一种现场事故形态)】
//   1 空指针      → no_variable    变量压根不存在
//   2 只读点位    → read_only      传感器数据,写进去就是把测量值改了
//   3 Viewer 角色 → no_permission  只读账号
//   4 类型不适配  → type_mismatch  "abc" 写进 Bool 点位
//   5 派生量      → not_writable   值是表达式算出来的
//   6 超范围      → out_of_range   点位配了上下限
//   7 成功        → 值更新 + isDirty() 为 true(不然 WriteScheduler 不会写回 PLC)
//   8 typedValue  → 适配【后】的值(拒绝理由里要用它,不是原始值)
//   9 gateName    → 稳定的英文短名(REST 的错误码直接用它)
//
// ★ 闸的【顺序】也是判据:
//   只读点位 + Viewer 角色 → 先撞只读(不是先撞权限)。
//   理由变了 = 现场排查时对不上以前的现象(同一现象,两种说法)。
//
// 【负向对照】
//   每条判据都能"把 bug 装回去"让它变红 ——
//   例如把闸 2 去掉(只读点位也放行),readOnly_isRejected 立刻红。
// ============================================================================

#include <QtTest>

#include "Variable.h"
#include "auth/Role.h"
#include "plc/VariableWriteRequest.h"

using namespace qwhmi::auth;
using namespace qwhmi::plc;

class TestVariableWriteRequest : public QObject {
    Q_OBJECT
private slots:
    // ===== 闸 1 =====
    void nullVariable_isRejected();

    // ===== 闸 2 =====
    void readOnly_isRejected();
    void readOnly_beatsNoPermission();   // 顺序也是判据

    // ===== 闸 3 =====
    void viewer_hasNoPermission();
    void operator_mayWrite();
    void engineer_mayWrite();
    void admin_mayWrite();

    // ===== 闸 4 =====
    void stringIntoBool_isTypeMismatch();
    void unparsableStringIntoFloat_isTypeMismatch();
    void outOfTypeRangeNumber_isTypeMismatch();

    // ===== 闸 5 =====
    void derived_isNotWritable();

    // ===== 闸 6 =====
    void valueAboveRange_isOutOfRange();
    void valueBelowRange_isOutOfRange();
    void valueInsideRange_isAccepted();

    // ===== 成功之后 =====
    void success_updatesValueAndMarksDirty();
    void success_onUnchangedValue_stillMarksDirty();
    void success_typedValueIsTheCoercedOne();

    // ===== 闸名 =====
    void gateNames_areStable();
};

// =============================================================================
// 闸 1:变量不存在
// =============================================================================

void TestVariableWriteRequest::nullVariable_isRejected() {
    const WriteOutcome out = writeVariable(nullptr, 1, Role::Admin);
    QCOMPARE(out.gate, WriteGate::NoVariable);
    QVERIFY2(!out.accepted(), "★ 空指针绝不能被当成'写成功了'");
    QVERIFY(!out.typedValue.isValid());
}

// =============================================================================
// 闸 2:只读
// =============================================================================

void TestVariableWriteRequest::readOnly_isRejected() {
    Variable v("Sensor", 0x4001, Variable::DataType::Float, Variable::Access::ReadOnly);
    v.setValue(3.5f);

    const WriteOutcome out = writeVariable(&v, 9.0, Role::Admin);

    QCOMPARE(out.gate, WriteGate::ReadOnly);
    // ★ 值必须【没被改】—— 拒绝就是拒绝,不能"改了一半"
    QCOMPARE(v.value().toFloat(), 3.5f);
    QVERIFY2(!v.isDirty(), "★ 被拒的写不能标脏 —— 否则 WriteScheduler 会把没写成功的值写回 PLC");
}

void TestVariableWriteRequest::readOnly_beatsNoPermission() {
    // ★ 顺序:只读在前、权限在后。
    //   两者同时成立时,先命中哪一道决定了给操作员看哪句话。
    //   顺序变了 = 同一现象换了说法 = 现场对不上账。
    Variable v("Sensor", 0x4002, Variable::DataType::Float, Variable::Access::ReadOnly);
    const WriteOutcome out = writeVariable(&v, 9.0, Role::Viewer);
    QCOMPARE(out.gate, WriteGate::ReadOnly);
}

// =============================================================================
// 闸 3:权限
// =============================================================================

void TestVariableWriteRequest::viewer_hasNoPermission() {
    Variable v("Speed", 0x4003, Variable::DataType::Float, Variable::Access::ReadWrite);
    const WriteOutcome out = writeVariable(&v, 9.0, Role::Viewer);
    QCOMPARE(out.gate, WriteGate::NoPermission);
    QVERIFY2(!v.isDirty(), "被拒的写不能标脏");
}

void TestVariableWriteRequest::operator_mayWrite() {
    Variable v("Speed", 0x4004, Variable::DataType::Float, Variable::Access::ReadWrite);
    const WriteOutcome out = writeVariable(&v, 9.0, Role::Operator);
    QVERIFY2(out.accepted(), "★ Operator 必须能写值 —— 他是现场操作的主力角色");
}

void TestVariableWriteRequest::engineer_mayWrite() {
    Variable v("Speed", 0x4005, Variable::DataType::Float, Variable::Access::ReadWrite);
    QVERIFY(writeVariable(&v, 9.0, Role::Engineer).accepted());
}

void TestVariableWriteRequest::admin_mayWrite() {
    Variable v("Speed", 0x4006, Variable::DataType::Float, Variable::Access::ReadWrite);
    QVERIFY(writeVariable(&v, 9.0, Role::Admin).accepted());
}

// =============================================================================
// 闸 4:类型
// =============================================================================

void TestVariableWriteRequest::stringIntoBool_isTypeMismatch() {
    // ★ "abc" 写进 Bool 点位必须被拒 —— 不是当成 false。
    //   (静默当真值的那次事故见 src/util/ValueCoercion.cpp 头注。)
    Variable v("Flag", 0x4007, Variable::DataType::Bool, Variable::Access::ReadWrite);
    const WriteOutcome out = writeVariable(&v, QStringLiteral("abc"), Role::Admin);
    QCOMPARE(out.gate, WriteGate::TypeMismatch);
}

void TestVariableWriteRequest::unparsableStringIntoFloat_isTypeMismatch() {
    Variable v("Temp", 0x4008, Variable::DataType::Float, Variable::Access::ReadWrite);
    const WriteOutcome out = writeVariable(&v, QStringLiteral("abc"), Role::Admin);
    QCOMPARE(out.gate, WriteGate::TypeMismatch);
    QVERIFY2(!v.isDirty(), "类型不适配不能标脏");
}

void TestVariableWriteRequest::outOfTypeRangeNumber_isTypeMismatch() {
    // 数值能解析、但超出【类型】能装的范围(不是点位的设定范围)→ type_mismatch。
    //   70000 装不进 Int16。
    Variable v("Count", 0x4009, Variable::DataType::Int16, Variable::Access::ReadWrite);
    const WriteOutcome out = writeVariable(&v, 70000, Role::Admin);
    QCOMPARE(out.gate, WriteGate::TypeMismatch);
}

// =============================================================================
// 闸 5:派生量
// =============================================================================

void TestVariableWriteRequest::derived_isNotWritable() {
    Variable v("Derived", 0x400A, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setExpression(QStringLiteral("A + B"));
    QVERIFY(v.isDerived());

    const WriteOutcome out = writeVariable(&v, 1.0, Role::Admin);
    QCOMPARE(out.gate, WriteGate::NotWritable);
    QVERIFY2(!v.isDirty(), "★ 派生量不能标脏 —— 它压根不存写进去的值");
}

// =============================================================================
// 闸 6:设定范围
// =============================================================================

void TestVariableWriteRequest::valueAboveRange_isOutOfRange() {
    Variable v("Temp", 0x400B, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setRange(0.0, 100.0);

    const WriteOutcome out = writeVariable(&v, 150.0, Role::Admin);
    QCOMPARE(out.gate, WriteGate::OutOfRange);
    QVERIFY2(!v.isDirty(), "★ 超范围的写不能标脏");
}

void TestVariableWriteRequest::valueBelowRange_isOutOfRange() {
    Variable v("Temp", 0x400C, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setRange(0.0, 100.0);

    const WriteOutcome out = writeVariable(&v, -1.0, Role::Admin);
    QCOMPARE(out.gate, WriteGate::OutOfRange);
}

void TestVariableWriteRequest::valueInsideRange_isAccepted() {
    Variable v("Temp", 0x400D, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setRange(0.0, 100.0);

    const WriteOutcome out = writeVariable(&v, 50.0, Role::Admin);
    QVERIFY2(out.accepted(), "★ 范围内的值必须能写进去");
    QCOMPARE(v.value().toFloat(), 50.0f);
}

// =============================================================================
// 成功之后
// =============================================================================

void TestVariableWriteRequest::success_updatesValueAndMarksDirty() {
    Variable v("Speed", 0x400E, Variable::DataType::Float, Variable::Access::ReadWrite);
    QVERIFY(!v.isDirty());

    const WriteOutcome out = writeVariable(&v, 12.5, Role::Operator);

    QVERIFY(out.accepted());
    QCOMPARE(v.value().toFloat(), 12.5f);
    // ★ markDirty 才是真正让 WriteScheduler 动起来的开关(它每帧扫 isDirty)。
    //   漏了它 ⇒ 值改了但永远不会写回 PLC,而现场看着一切正常。
    QVERIFY2(v.isDirty(), "★ 写成功必须标脏 —— 否则值永远写不回 PLC(而且看不出来)");
}

void TestVariableWriteRequest::success_onUnchangedValue_stillMarksDirty() {
    // 值没变也要标脏:PLC 端可能被别人改过,写回去对齐。
    Variable v("Speed", 0x400F, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setValue(7.0f);
    v.clearDirty();

    const WriteOutcome out = writeVariable(&v, 7.0, Role::Operator);

    QVERIFY(out.accepted());
    QVERIFY2(v.isDirty(), "★ 值没变也要标脏 —— PLC 端可能被别人改过");
}

void TestVariableWriteRequest::success_typedValueIsTheCoercedOne() {
    // ★ typedValue 必须是【适配后】的值,不是调用方传进来的原始值。
    //   拒绝理由里要写"变量「X」拒绝值 150",150 是适配后的整数 ——
    //   跟控件那边一直以来的说法一致(见 VariableWriteRequest.h 的说明)。
    Variable v("Count", 0x4010, Variable::DataType::Int16, Variable::Access::ReadWrite);

    const WriteOutcome out = writeVariable(&v, QStringLiteral("150"), Role::Admin);

    QVERIFY(out.accepted());
    QCOMPARE(out.typedValue.toInt(), 150);
    QVERIFY2(out.typedValue.typeId() == QMetaType::Short,
             "★ typedValue 必须是精确类型(Short),不是原始的 QString");
}

// =============================================================================
// 闸名
// =============================================================================

void TestVariableWriteRequest::gateNames_areStable() {
    // ★ 这些字符串是 REST 响应体里的 error.code ——
    //   客户端会拿它们做分支,改了等于破坏接口契约。
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::Ok)), QStringLiteral("ok"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::NoVariable)),
             QStringLiteral("no_variable"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::ReadOnly)),
             QStringLiteral("read_only"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::NotWritable)),
             QStringLiteral("not_writable"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::NoPermission)),
             QStringLiteral("no_permission"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::TypeMismatch)),
             QStringLiteral("type_mismatch"));
    QCOMPARE(QString::fromLatin1(WriteOutcome::gateName(WriteGate::OutOfRange)),
             QStringLiteral("out_of_range"));
}

QTEST_MAIN(TestVariableWriteRequest)
#include "tst_VariableWriteRequest.moc"

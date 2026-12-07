// ============================================================================
// 阶段 G · G-34(2026-11-13)· tst_TagDto —— 点位 JSON(公共层)
//
// 【这一层为什么必须有判据】
//   点位 JSON 是 OPC UA / REST / 看板三方共用的"点位的形状"。
//   字段名一改,客户端全断;而 JSON 少一个字段【不会报任何错】——
//   客户端拿到的是 null,界面上显示"空",现场表现是"数据没上来"。
//
// 【判据清单】
//   ① 字段名固定 snake_case(name / display_name / poll_interval_ms ...)
//   ② quality 【永远】在 —— 值可不可信跟值是两回事,不能靠"有没有值"暗示
//   ③ 值无效时 value = null(不是 0、不是 "" —— 那两个都"看起来像个值")
//   ④ 时间戳无效时 timestamp = null(不是 1970-01-01 那种假时间戳)
//   ⑤ 没配范围时 range = null;配了就是 {min,max}
//   ⑥ writable / access / data_type 跟 Variable 自己的说法一致
//   ⑦ display_name = 首个别名;没有别名就是点名
//   ⑧ 派生量 derived = true
//
// ★ ② 尤其重要:Variable 的初值 quality 是 Bad(还没跟 PLC 通信过)。
//   少了这个字段,客户端会把"还没通信"当成"值正常"。
// ============================================================================

#include <QtTest>

#include <QJsonObject>

#include "Variable.h"
#include "rest/TagDto.h"

using namespace qwhmi::rest;

class TestTagDto : public QObject {
    Q_OBJECT
private slots:
    void json_hasTheFixedFieldSet();
    void json_nameAndAliases();
    void json_displayName_isFirstAlias();
    void json_value_isNullWhenInvalid();
    void json_value_isPresentWhenSet();
    void json_quality_isAlwaysThere();
    void json_timestamp_isNullWhenInvalid();
    void json_timestamp_isPresentWhenSet();
    void json_range_isNullWhenUnset();
    void json_range_isObjectWhenSet();
    void json_accessAndWritable();
    void json_dataType();
    void json_derived();
    void json_addressAndPlcId();
    void json_pollInterval();
    void tagsToJson_makesAnArray();
    void tagsToJson_skipsNullEntries();
};

// =============================================================================
// ① 字段名
// =============================================================================

void TestTagDto::json_hasTheFixedFieldSet() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    const QJsonObject o = tagToJson(v);

    const QStringList expected = {
        QStringLiteral("name"), QStringLiteral("display_name"), QStringLiteral("aliases"),
        QStringLiteral("address"), QStringLiteral("plc_id"), QStringLiteral("data_type"),
        QStringLiteral("access"), QStringLiteral("writable"), QStringLiteral("value"),
        QStringLiteral("quality"), QStringLiteral("timestamp"),
        QStringLiteral("poll_interval_ms"), QStringLiteral("derived"),
        QStringLiteral("range"),
    };
    for (const QString& k : expected) {
        QVERIFY2(o.contains(k),
                 qPrintable(QStringLiteral("点位 JSON 少了字段「%1」—— 客户端会拿到 null").arg(k)));
    }
    // ★ 多余字段也要管:多一个字段客户端不会崩,但会以为它有意义。
    QCOMPARE(o.keys().size(), expected.size());
}

// =============================================================================
// 名字 / 别名
// =============================================================================

void TestTagDto::json_nameAndAliases() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.addAlias(QStringLiteral("转速"));
    v.addAlias(QStringLiteral("RPM"));

    const QJsonObject o = tagToJson(v);
    QCOMPARE(o.value(QStringLiteral("name")).toString(), QStringLiteral("Speed"));
    QCOMPARE(o.value(QStringLiteral("aliases")).toArray().size(), 2);
    QCOMPARE(o.value(QStringLiteral("aliases")).toArray().at(0).toString(),
             QStringLiteral("转速"));
}

void TestTagDto::json_displayName_isFirstAlias() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    // 没有别名 ⇒ display_name 就是点名
    QCOMPARE(tagToJson(v).value(QStringLiteral("display_name")).toString(),
             QStringLiteral("Speed"));

    v.addAlias(QStringLiteral("转速"));
    QCOMPARE(tagToJson(v).value(QStringLiteral("display_name")).toString(),
             QStringLiteral("转速"));
}

// =============================================================================
// 值
// =============================================================================

void TestTagDto::json_value_isNullWhenInvalid() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    // 还没跟 PLC 通信过 ⇒ value 是无效 QVariant
    const QJsonObject o = tagToJson(v);
    QVERIFY2(o.value(QStringLiteral("value")).isNull(),
             "★ 无效的值必须是 null —— 0 和 \"\" 都'看起来像个值'");
}

void TestTagDto::json_value_isPresentWhenSet() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setValue(12.5f);
    const QJsonObject o = tagToJson(v);
    QVERIFY(!o.value(QStringLiteral("value")).isNull());
    QCOMPARE(o.value(QStringLiteral("value")).toDouble(), 12.5);
}

// =============================================================================
// ② quality
// =============================================================================

void TestTagDto::json_quality_isAlwaysThere() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    // ★ 初值是 Bad(还没跟 PLC 通信过)
    const QJsonObject o = tagToJson(v);
    QVERIFY2(o.contains(QStringLiteral("quality")), "★ quality 必须永远在");
    QCOMPARE(o.value(QStringLiteral("quality")).toString(), QStringLiteral("Bad"));

    v.setQuality(Variable::Quality::Good);
    QCOMPARE(tagToJson(v).value(QStringLiteral("quality")).toString(), QStringLiteral("Good"));
    v.setQuality(Variable::Quality::Stale);
    QCOMPARE(tagToJson(v).value(QStringLiteral("quality")).toString(), QStringLiteral("Stale"));
}

// =============================================================================
// ④ 时间戳
// =============================================================================

void TestTagDto::json_timestamp_isNullWhenInvalid() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    const QJsonObject o = tagToJson(v);
    QVERIFY2(o.value(QStringLiteral("timestamp")).isNull(),
             "★ 无效的时间戳必须是 null —— '1970-01-01' 那种假时间戳会骗人");
}

void TestTagDto::json_timestamp_isPresentWhenSet() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    const QDateTime t = QDateTime::fromSecsSinceEpoch(1799172000);
    v.setTimestamp(t);
    const QJsonObject o = tagToJson(v);
    QVERIFY(!o.value(QStringLiteral("timestamp")).isNull());
    QCOMPARE(o.value(QStringLiteral("timestamp")).toString(), t.toString(Qt::ISODate));
}

// =============================================================================
// ⑤ range
// =============================================================================

void TestTagDto::json_range_isNullWhenUnset() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    QVERIFY2(tagToJson(v).value(QStringLiteral("range")).isNull(),
             "★ 没配范围就是 null —— 别编一个 0..0 出来");
}

void TestTagDto::json_range_isObjectWhenSet() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setRange(0.0, 100.0);
    const QJsonValue r = tagToJson(v).value(QStringLiteral("range"));
    QVERIFY(r.isObject());
    QCOMPARE(r.toObject().value(QStringLiteral("min")).toDouble(), 0.0);
    QCOMPARE(r.toObject().value(QStringLiteral("max")).toDouble(), 100.0);
}

// =============================================================================
// ⑥ access / writable
// =============================================================================

void TestTagDto::json_accessAndWritable() {
    {
        Variable rw("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
        const QJsonObject o = tagToJson(rw);
        QCOMPARE(o.value(QStringLiteral("access")).toString(), QStringLiteral("ReadWrite"));
        QCOMPARE(o.value(QStringLiteral("writable")).toBool(), true);
    }
    {
        Variable ro("Temp", 0x4002, Variable::DataType::Float, Variable::Access::ReadOnly);
        const QJsonObject o = tagToJson(ro);
        QCOMPARE(o.value(QStringLiteral("access")).toString(), QStringLiteral("ReadOnly"));
        QCOMPARE(o.value(QStringLiteral("writable")).toBool(), false);
    }
}

// =============================================================================
// ⑦ data_type
// =============================================================================

void TestTagDto::json_dataType() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    QCOMPARE(tagToJson(v).value(QStringLiteral("data_type")).toString(), QStringLiteral("Float"));

    Variable b("Flag", 0x4002, Variable::DataType::Bool, Variable::Access::ReadWrite);
    QCOMPARE(tagToJson(b).value(QStringLiteral("data_type")).toString(), QStringLiteral("Bool"));

    Variable i("Count", 0x4003, Variable::DataType::Int16, Variable::Access::ReadWrite);
    QCOMPARE(tagToJson(i).value(QStringLiteral("data_type")).toString(), QStringLiteral("Int16"));
}

// =============================================================================
// ⑧ 派生量
// =============================================================================

void TestTagDto::json_derived() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    QCOMPARE(tagToJson(v).value(QStringLiteral("derived")).toBool(), false);

    v.setExpression(QStringLiteral("A + B"));
    QCOMPARE(tagToJson(v).value(QStringLiteral("derived")).toBool(), true);
}

// =============================================================================
// 地址 / PLC
// =============================================================================

void TestTagDto::json_addressAndPlcId() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setPlcId(QStringLiteral("plc2"));
    const QJsonObject o = tagToJson(v);
    QCOMPARE(o.value(QStringLiteral("address")).toInt(), 0x4001);
    QCOMPARE(o.value(QStringLiteral("plc_id")).toString(), QStringLiteral("plc2"));
}

// =============================================================================
// 轮询周期
// =============================================================================

void TestTagDto::json_pollInterval() {
    Variable v("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    v.setPollIntervalMs(250);
    QCOMPARE(tagToJson(v).value(QStringLiteral("poll_interval_ms")).toInt(), 250);
}

// =============================================================================
// tagsToJson
// =============================================================================

void TestTagDto::tagsToJson_makesAnArray() {
    Variable a("A", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    Variable b("B", 0x4002, Variable::DataType::Float, Variable::Access::ReadWrite);
    const QJsonArray arr = tagsToJson({&a, &b});
    QCOMPARE(arr.size(), 2);
    QCOMPARE(arr.at(0).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("A"));
    QCOMPARE(arr.at(1).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("B"));
}

void TestTagDto::tagsToJson_skipsNullEntries() {
    // ★ JSON 数组里出现 null 条目比少一条更糟 ——
    //   客户端会当成"有个点位没名字"。
    Variable a("A", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite);
    const QJsonArray arr = tagsToJson({&a, nullptr});
    QCOMPARE(arr.size(), 1);
    QCOMPARE(arr.at(0).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("A"));
}

QTEST_MAIN(TestTagDto)
#include "tst_TagDto.moc"

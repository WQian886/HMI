// ============================================================================
// 阶段 G · G-35(2026-11-13)· tst_AlarmDto —— 报警 JSON(公共层)
//
// 【为什么要两个函数而不是一个】
//   活动报警和历史记录的字段【不一样】:
//     活动报警:有 id / state / triggered_at / acknowledged_at / recovered_at
//     历史记录:有 alarm_id / action(4 个动作之一)/ at / user
//   合成一个函数 + 一堆 optional 字段,客户端就得为每个端点
//   猜"哪些字段在这里有意义" —— 于是每个客户端都猜错几个。
//   ⇒ 两套字段,两个函数,各自把该有的字段给全。
//
// 【判据清单】
//   ① 两个函数的字段【不重叠】(活动报警没有 action,历史记录没有 state)
//   ② 时间戳无效时为 null(不是 1970)
//   ③ 等级有名字(Info/Warning/Critical/Emergency),别让客户端自己映射
//   ④ 动作有名字(triggered/acknowledged/recovered/cleared)
//   ⑤ 区域空串 = 未分配(【原样】传,不编一个值)
//
// ★ ⑤ 的理由:老库里所有记录都没有区域这一列(是 NULL),
//   填个猜的值才是撒谎 —— 界面会显示"泵房"而真相是"没分配"。
// ============================================================================

#include <QtTest>

#include <QJsonObject>

#include "Alarm.h"
#include "history/AlarmRecorder.h"
#include "rest/AlarmDto.h"

using namespace qwhmi::rest;

class TestAlarmDto : public QObject {
    Q_OBJECT
private slots:
    void active_hasItsOwnFieldSet();
    void active_doesNotLeakHistoryFields();
    void active_timestampsAreNullWhenInvalid();
    void active_stateName();
    void active_levelName();
    void active_areaStaysEmpty();

    void record_hasItsOwnFieldSet();
    void record_doesNotLeakActiveFields();
    void record_actionName();
    void record_atIsNullWhenInvalid();

    void levelName_mapping();
};

// =============================================================================
// 活动报警
// =============================================================================

void TestAlarmDto::active_hasItsOwnFieldSet() {
    Alarm a;
    a.id_ = 42;
    a.name = QStringLiteral("温度高");
    a.variableName = QStringLiteral("Temp");
    a.level = AlarmLevel::Critical;
    a.state = AlarmState::Active;

    const QJsonObject o = alarmToJson(a);
    const QStringList expected = {
        QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("variable_name"),
        QStringLiteral("level"), QStringLiteral("level_name"), QStringLiteral("state"),
        QStringLiteral("triggered_at"), QStringLiteral("acknowledged_at"),
        QStringLiteral("recovered_at"), QStringLiteral("trigger_value"),
        QStringLiteral("threshold"), QStringLiteral("area"),
    };
    for (const QString& k : expected) {
        QVERIFY2(o.contains(k),
                 qPrintable(QStringLiteral("活动报警 JSON 少了字段「%1」").arg(k)));
    }
    QCOMPARE(o.keys().size(), expected.size());
    QCOMPARE(o.value(QStringLiteral("id")).toInteger(), 42);
    QCOMPARE(o.value(QStringLiteral("name")).toString(), QStringLiteral("温度高"));
    QCOMPARE(o.value(QStringLiteral("variable_name")).toString(), QStringLiteral("Temp"));
}

void TestAlarmDto::active_doesNotLeakHistoryFields() {
    Alarm a;
    const QJsonObject o = alarmToJson(a);
    QVERIFY2(!o.contains(QStringLiteral("action")),
             "★ 活动报警里不该有 action —— 客户端会以为这是条历史动作");
    QVERIFY(!o.contains(QStringLiteral("at")));
    QVERIFY(!o.contains(QStringLiteral("user")));
    QVERIFY(!o.contains(QStringLiteral("alarm_id")));
}

void TestAlarmDto::active_timestampsAreNullWhenInvalid() {
    Alarm a;   // 时间戳全是无效的
    const QJsonObject o = alarmToJson(a);
    QVERIFY2(o.value(QStringLiteral("triggered_at")).isNull(),
             "★ 无效时间戳必须是 null —— 假时间戳会骗人");
    QVERIFY(o.value(QStringLiteral("acknowledged_at")).isNull());
    QVERIFY(o.value(QStringLiteral("recovered_at")).isNull());
}

void TestAlarmDto::active_stateName() {
    {
        Alarm a; a.state = AlarmState::Active;
        QCOMPARE(alarmToJson(a).value(QStringLiteral("state")).toString(),
                 QStringLiteral("active"));
    }
    {
        Alarm a; a.state = AlarmState::Acknowledged;
        QCOMPARE(alarmToJson(a).value(QStringLiteral("state")).toString(),
                 QStringLiteral("acknowledged"));
    }
    {
        Alarm a; a.state = AlarmState::Cleared;
        QCOMPARE(alarmToJson(a).value(QStringLiteral("state")).toString(),
                 QStringLiteral("cleared"));
    }
}

void TestAlarmDto::active_levelName() {
    Alarm a; a.level = AlarmLevel::Emergency;
    QCOMPARE(alarmToJson(a).value(QStringLiteral("level_name")).toString(),
             QStringLiteral("Emergency"));
    QCOMPARE(alarmToJson(a).value(QStringLiteral("level")).toInt(),
             static_cast<int>(AlarmLevel::Emergency));
}

void TestAlarmDto::active_areaStaysEmpty() {
    Alarm a;
    a.area = QStringLiteral("");   // 空串 = 未分配
    const QJsonObject o = alarmToJson(a);
    QVERIFY2(o.contains(QStringLiteral("area")), "★ area 字段必须在");
    QCOMPARE(o.value(QStringLiteral("area")).toString(), QString());
}

// =============================================================================
// 历史记录
// =============================================================================

void TestAlarmDto::record_hasItsOwnFieldSet() {
    qwhmi::history::AlarmRecorder::Record r;
    r.alarmId = 7;
    r.name = QStringLiteral("温度高");
    r.level = static_cast<int>(AlarmLevel::Warning);
    r.action = 1;
    r.variableName = QStringLiteral("Temp");
    r.triggerValue = QStringLiteral("80.5");
    r.threshold = QStringLiteral(">= 80.0");
    r.user = QStringLiteral("op1");

    const QJsonObject o = alarmRecordToJson(r);
    const QStringList expected = {
        QStringLiteral("alarm_id"), QStringLiteral("name"), QStringLiteral("level"),
        QStringLiteral("level_name"), QStringLiteral("action"), QStringLiteral("action_name"),
        QStringLiteral("at"), QStringLiteral("variable_name"),
        QStringLiteral("trigger_value"), QStringLiteral("threshold"),
        QStringLiteral("user"), QStringLiteral("area"),
    };
    for (const QString& k : expected) {
        QVERIFY2(o.contains(k),
                 qPrintable(QStringLiteral("报警历史 JSON 少了字段「%1」").arg(k)));
    }
    QCOMPARE(o.keys().size(), expected.size());
    QCOMPARE(o.value(QStringLiteral("alarm_id")).toInteger(), 7);
    QCOMPARE(o.value(QStringLiteral("user")).toString(), QStringLiteral("op1"));
}

void TestAlarmDto::record_doesNotLeakActiveFields() {
    qwhmi::history::AlarmRecorder::Record r;
    const QJsonObject o = alarmRecordToJson(r);
    QVERIFY2(!o.contains(QStringLiteral("state")), "★ 历史记录里不该有 state");
    QVERIFY(!o.contains(QStringLiteral("triggered_at")));
    QVERIFY(!o.contains(QStringLiteral("acknowledged_at")));
    QVERIFY(!o.contains(QStringLiteral("recovered_at")));
    QVERIFY(!o.contains(QStringLiteral("id")));   // 是 alarm_id,不是 id
}

void TestAlarmDto::record_actionName() {
    struct { int action; const char* name; } cases[] = {
        {0, "triggered"}, {1, "acknowledged"}, {2, "recovered"}, {3, "cleared"},
    };
    for (const auto& c : cases) {
        qwhmi::history::AlarmRecorder::Record r;
        r.action = c.action;
        QCOMPARE(alarmRecordToJson(r).value(QStringLiteral("action_name")).toString(),
                 QString::fromLatin1(c.name));
    }
}

void TestAlarmDto::record_atIsNullWhenInvalid() {
    qwhmi::history::AlarmRecorder::Record r;
    QVERIFY2(alarmRecordToJson(r).value(QStringLiteral("at")).isNull(),
             "★ 无效时间戳必须是 null");
}

// =============================================================================
// 等级名
// =============================================================================

void TestAlarmDto::levelName_mapping() {
    QCOMPARE(alarmLevelName(0), QStringLiteral("Info"));
    QCOMPARE(alarmLevelName(1), QStringLiteral("Warning"));
    QCOMPARE(alarmLevelName(2), QStringLiteral("Critical"));
    QCOMPARE(alarmLevelName(3), QStringLiteral("Emergency"));
    QVERIFY2(!alarmLevelName(9).isEmpty(), "★ 越界的等级也要给个名字,不能是空串");
}

QTEST_MAIN(TestAlarmDto)
#include "tst_AlarmDto.moc"

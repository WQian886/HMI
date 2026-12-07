// ============================================================================
// 阶段 G · G2 · 报警 JSON 序列化(公共层)—— 实现
// ============================================================================

#include "rest/AlarmDto.h"

#include "Alarm.h"
#include "history/AlarmRecorder.h"

#include <QDateTime>
#include <QJsonValue>

namespace qwhmi::rest {

namespace {

QString alarmStateName(AlarmState s) {
    switch (s) {
    case AlarmState::Active:       return QStringLiteral("active");
    case AlarmState::Acknowledged: return QStringLiteral("acknowledged");
    case AlarmState::Cleared:      return QStringLiteral("cleared");
    }
    return QStringLiteral("unknown");
}

// 报警历史的 4 个动作(见 AlarmRecorder.h:52-64 的 action 字段说明)
QString alarmActionName(int action) {
    switch (action) {
    case 0: return QStringLiteral("triggered");
    case 1: return QStringLiteral("acknowledged");
    case 2: return QStringLiteral("recovered");
    case 3: return QStringLiteral("cleared");
    }
    return QStringLiteral("unknown");
}

QJsonValue isoOrNull(const QDateTime& t) {
    return t.isValid() ? QJsonValue(t.toString(Qt::ISODate)) : QJsonValue(QJsonValue::Null);
}

} // namespace

QString alarmLevelName(int level) {
    switch (level) {
    case 0: return QStringLiteral("Info");
    case 1: return QStringLiteral("Warning");
    case 2: return QStringLiteral("Critical");
    case 3: return QStringLiteral("Emergency");
    }
    return QStringLiteral("Unknown");
}

QJsonObject alarmToJson(const Alarm& a) {
    QJsonObject o;
    o.insert(QStringLiteral("id"), static_cast<double>(a.id_));   // qint64 → JSON number
    o.insert(QStringLiteral("name"), a.name);
    o.insert(QStringLiteral("variable_name"), a.variableName);
    o.insert(QStringLiteral("level"), static_cast<int>(a.level));
    o.insert(QStringLiteral("level_name"), alarmLevelName(static_cast<int>(a.level)));
    o.insert(QStringLiteral("state"), alarmStateName(a.state));
    o.insert(QStringLiteral("triggered_at"), isoOrNull(a.triggeredAt));
    o.insert(QStringLiteral("acknowledged_at"), isoOrNull(a.acknowledgedAt));
    o.insert(QStringLiteral("recovered_at"), isoOrNull(a.recoveredAt));
    o.insert(QStringLiteral("trigger_value"), a.triggerValue);
    o.insert(QStringLiteral("threshold"), a.threshold);
    // ★ 区域:空串 = 未分配。老记录没有这一维,空着是诚实,填个猜的值才是撒谎。
    o.insert(QStringLiteral("area"), a.area);
    return o;
}

QJsonObject alarmRecordToJson(const qwhmi::history::AlarmRecorder::Record& r) {
    QJsonObject o;
    o.insert(QStringLiteral("alarm_id"), static_cast<double>(r.alarmId));
    o.insert(QStringLiteral("name"), r.name);
    o.insert(QStringLiteral("level"), r.level);
    o.insert(QStringLiteral("level_name"), alarmLevelName(r.level));
    o.insert(QStringLiteral("action"), r.action);
    o.insert(QStringLiteral("action_name"), alarmActionName(r.action));
    o.insert(QStringLiteral("at"), isoOrNull(r.at));
    o.insert(QStringLiteral("variable_name"), r.variableName);
    o.insert(QStringLiteral("trigger_value"), r.triggerValue);
    o.insert(QStringLiteral("threshold"), r.threshold);
    o.insert(QStringLiteral("user"), r.user);
    o.insert(QStringLiteral("area"), r.area);
    return o;
}

} // namespace qwhmi::rest

// ============================================================================
// 阶段 G · G2 · 点位 JSON 序列化(公共层)—— 实现
// ============================================================================

#include "rest/TagDto.h"

#include "Variable.h"

#include <QDateTime>
#include <QJsonValue>

namespace qwhmi::rest {

QJsonObject tagToJson(const Variable& v) {
    QJsonObject o;

    o.insert(QStringLiteral("name"), v.name());
    o.insert(QStringLiteral("display_name"), v.displayName());

    QJsonArray aliases;
    for (const QString& a : v.aliases()) aliases.append(a);
    o.insert(QStringLiteral("aliases"), aliases);

    o.insert(QStringLiteral("address"), static_cast<int>(v.address()));
    o.insert(QStringLiteral("plc_id"), v.plcId());
    o.insert(QStringLiteral("data_type"), Variable::dataTypeName(v.dataType()));
    o.insert(QStringLiteral("access"), Variable::accessName(v.access()));
    o.insert(QStringLiteral("writable"), v.access() == Variable::Access::ReadWrite);

    // ★ 值:无效 QVariant → null(不是 0、不是 "" —— 那两个都是"看起来像个值")
    const QVariant val = v.value();
    o.insert(QStringLiteral("value"),
             val.isValid() ? QJsonValue::fromVariant(val) : QJsonValue(QJsonValue::Null));

    // ★ 质量:必须给。Variable 的初值是 Bad(还没跟 PLC 通信过)。
    o.insert(QStringLiteral("quality"), Variable::qualityName(v.quality()));

    // 时间戳:无效 → null。"1970-01-01" 那种假时间戳会骗人。
    const QDateTime ts = v.timestamp();
    o.insert(QStringLiteral("timestamp"),
             ts.isValid() ? QJsonValue(ts.toString(Qt::ISODate)) : QJsonValue(QJsonValue::Null));

    o.insert(QStringLiteral("poll_interval_ms"), v.pollIntervalMs());
    o.insert(QStringLiteral("derived"), v.isDerived());

    if (v.hasRange()) {
        QJsonObject r;
        r.insert(QStringLiteral("min"), QJsonValue::fromVariant(v.minValue()));
        r.insert(QStringLiteral("max"), QJsonValue::fromVariant(v.maxValue()));
        o.insert(QStringLiteral("range"), r);
    } else {
        o.insert(QStringLiteral("range"), QJsonValue(QJsonValue::Null));
    }

    return o;
}

QJsonArray tagsToJson(const QList<Variable*>& vars) {
    QJsonArray a;
    for (const Variable* v : vars) {
        if (!v) continue;      // 理论上不会有,但 JSON 里出现 null 条目更糟
        a.append(tagToJson(*v));
    }
    return a;
}

} // namespace qwhmi::rest

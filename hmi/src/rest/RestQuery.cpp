// ============================================================================
// 阶段 G · G2 · REST 查询参数解析(公共层)—— 实现
// ============================================================================

#include "rest/RestQuery.h"

#include <QDateTime>

namespace qwhmi::rest {

bool parseTimestamp(const QString& s, qint64* outMs) {
    if (!outMs) return false;
    const QString t = s.trimmed();
    if (t.isEmpty()) return false;

    // ① 纯数字 → 时间戳。位数区分秒/毫秒:
    //    10 位 = 秒(2001-09-09 之后到现在)
    //    13 位 = 毫秒
    //    ★ 位数【必须】区分,不能一律当秒 ——
    //      把毫秒当秒,时间会落在 55000 年,查出来永远是空,
    //      而接口返回 200 + 空数组,看着像"这段时间没有报警"。
    bool allDigits = true;
    for (const QChar c : t) {
        if (!c.isDigit()) { allDigits = false; break; }
    }
    if (allDigits) {
        bool ok = false;
        const qint64 n = t.toLongLong(&ok);
        if (!ok) return false;
        if (t.size() == 13)      { *outMs = n; return true; }
        else if (t.size() == 10) { *outMs = n * 1000; return true; }
        else                     { return false; }   // 位数不对 → 不猜
    }

    // ② ISO8601
    QDateTime dt = QDateTime::fromString(t, Qt::ISODate);
    if (dt.isValid()) {
        // 带时区的按本地时间存;没带时区的 Qt 会当成 LocalTime,
        // 这跟现场其它地方(日志/报警历史)的时间语义一致。
        *outMs = dt.toMSecsSinceEpoch();
        return true;
    }

    // ③ 只到日期的 "2026-11-13"
    dt = QDateTime::fromString(t, QStringLiteral("yyyy-MM-dd"));
    if (dt.isValid()) {
        *outMs = dt.toMSecsSinceEpoch();
        return true;
    }

    return false;   // ★ 判不出来就说判不出来 —— 不许退回默认值
}

bool parseLimit(const QString& s, int* outLimit) {
    if (!outLimit) return false;
    const QString t = s.trimmed();
    if (t.isEmpty()) return false;

    bool ok = false;
    const int n = t.toInt(&ok);
    if (!ok) return false;
    if (n <= 0) return false;          // 0 / 负数 → 非法(不是"取 0 条")
    if (n > kMaxAlarmLimit) { *outLimit = kMaxAlarmLimit; return true; }   // 截断,不报错
    *outLimit = n;
    return true;
}

bool parseMinLevel(const QString& s, int* outLevel) {
    if (!outLevel) return false;
    const QString t = s.trimmed();
    if (t.isEmpty()) return false;

    bool ok = false;
    const int n = t.toInt(&ok);
    if (!ok) return false;
    if (n < 0 || n > 3) return false;   // AlarmLevel 只有 4 档
    *outLevel = n;
    return true;
}

bool hasQueryItem(const QUrlQuery& q, const QString& key) {
    return q.hasQueryItem(key);
}

bool parseAlarmQuery(const QUrlQuery& q, AlarmQuery* out, QString* badParam) {
    if (badParam) badParam->clear();
    if (!out) return false;

    // 局部 lambda:失败时统一记下是哪个参数,再返回 false
    const auto fail = [&](const char* name) {
        if (badParam) *badParam = QString::fromLatin1(name);
        return false;
    };

    AlarmQuery r;   // 先在本地攒,全过了再交给调用方 —— 避免半成品状态漏出去

    if (q.hasQueryItem(QStringLiteral("from"))) {
        qint64 ms = 0;
        if (!parseTimestamp(q.queryItemValue(QStringLiteral("from")), &ms)) return fail("from");
        r.fromMs  = ms;
        r.hasFrom = true;
    }

    if (q.hasQueryItem(QStringLiteral("to"))) {
        qint64 ms = 0;
        if (!parseTimestamp(q.queryItemValue(QStringLiteral("to")), &ms)) return fail("to");
        r.toMs  = ms;
        r.hasTo = true;
    }

    // ★ from > to 是非法区间,不是"空结果"。
    //   返回空数组会让客户端以为"这段时间没有报警" ——
    //   而真相是"你的查询条件自相矛盾"。两者必须分得开。
    if (r.hasFrom && r.hasTo && r.fromMs > r.toMs) return fail("range");

    if (q.hasQueryItem(QStringLiteral("limit"))) {
        int n = 0;
        if (!parseLimit(q.queryItemValue(QStringLiteral("limit")), &n)) return fail("limit");
        r.limit = n;
    }

    if (q.hasQueryItem(QStringLiteral("level"))) {
        int n = 0;
        if (!parseMinLevel(q.queryItemValue(QStringLiteral("level")), &n)) return fail("level");
        r.minLevel = n;
    }

    // ★ area 的两种"空"(见头文件):没给 = 不筛;给了但是空的 = 只看未分配。
    if (q.hasQueryItem(QStringLiteral("area"))) {
        r.area    = q.queryItemValue(QStringLiteral("area"));
        r.hasArea = true;
    }

    *out = r;
    return true;
}

} // namespace qwhmi::rest

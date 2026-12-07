// ============================================================================
// 阶段 G · G-33(2026-11-13)· tst_RestQuery —— 查询参数解析(公共层)
//
// 【这一层为什么必须有判据】
//   参数解析是最容易写出【静默失败】的地方:
//   参数名拼错 / 时间格式不对 / limit 传了负数 ——
//   如果解析器不报错、而是"退回默认值",调用方拿到的是一个
//   【看起来合法的、其实不是用户要的那个】结果。
//   现场表现:"我筛了 10 月,怎么出来的是全部?"
//
//   ⇒ 规矩:解析【失败】必须让调用方知道(false + 明确的错误码),
//     不许悄悄用默认值顶替。
//     只有"参数根本没给"才算默认值 —— 那两件事必须分得开。
//
// 【判据清单】
//   ① 时间戳三种写法:ISO8601 / 13 位毫秒 / 10 位秒
//      ★ 位数必须区分 —— 把毫秒当秒,时间落在 55000 年,查出来永远是空,
//        而接口返回 200 + 空数组,看着像"这段时间没有报警"。
//   ② 判不出来 → false(不许退回默认值)
//   ③ limit:非数字/<=0 → false;>上限 → 截断(不报错)
//   ④ level:只认 0..3
//   ⑤ from > to → false(非法区间 ≠ 空结果)
//   ⑥ area 的两种"空":没给(null) vs 给了但是空的(只看未分配)
//      ★ 这两个混了就是"拿筛选器制造一次静默失败"
//   ⑦ badParam 必须指出【是哪个参数】出的问题
// ============================================================================

#include <QtTest>

#include <QDateTime>
#include <QTimeZone>

#include "rest/RestQuery.h"

using namespace qwhmi::rest;

class TestRestQuery : public QObject {
    Q_OBJECT
private slots:
    // ===== 时间戳 =====
    void timestamp_iso8601Utc();
    void timestamp_iso8601WithOffset();
    void timestamp_dateOnly();
    void timestamp_milliseconds13Digits();
    void timestamp_seconds10Digits();
    void timestamp_secondsAndMillis_meanTheSameMoment();
    void timestamp_garbage_isRejected();
    void timestamp_wrongDigitCount_isRejected();
    void timestamp_empty_isRejected();

    // ===== limit =====
    void limit_valid();
    void limit_nonNumeric_isRejected();
    void limit_zero_isRejected();
    void limit_negative_isRejected();
    void limit_tooLarge_isClamped();

    // ===== level =====
    void level_allFourValues();
    void level_outOfRange_isRejected();
    void level_nonNumeric_isRejected();

    // ===== 整包 =====
    void emptyQuery_usesDefaults();
    void emptyQuery_areaIsNull();
    void area_emptyButPresent_meansUnassignedOnly();
    void area_withValue_isPassedThrough();
    void badFrom_namesTheParameter();
    void badTo_namesTheParameter();
    void badLimit_namesTheParameter();
    void badLevel_namesTheParameter();
    void reversedRange_namesTheParameter();
    void onlyFrom_givesNoTo();
    void onlyTo_givesNoFrom();
    void failedParse_doesNotLeakPartialResult();

    // ===== hasQueryItem =====
    void hasQueryItem_distinguishesMissingFromEmpty();
};

// =============================================================================
// ① 时间戳
// =============================================================================

void TestRestQuery::timestamp_iso8601Utc() {
    qint64 ms = 0;
    QVERIFY2(parseTimestamp(QStringLiteral("2026-11-13T10:00:00Z"), &ms),
             "★ ISO8601(带 Z)必须能解析 —— 现场客户端最常用的写法");
    QVERIFY(ms > 0);
    // 2026-11-13T10:00:00Z = 1799172000000 ms
    QCOMPARE(ms, QDateTime(QDate(2026, 11, 13), QTime(10, 0), QTimeZone::UTC).toMSecsSinceEpoch());
}

void TestRestQuery::timestamp_iso8601WithOffset() {
    qint64 ms = 0;
    QVERIFY(parseTimestamp(QStringLiteral("2026-11-13T18:00:00+08:00"), &ms));
    // 跟同一个 UTC 时刻必须相等 —— 带不带时区,指的是同一时刻
    QCOMPARE(ms, QDateTime(QDate(2026, 11, 13), QTime(10, 0), QTimeZone::UTC).toMSecsSinceEpoch());
}

void TestRestQuery::timestamp_dateOnly() {
    qint64 ms = 0;
    QVERIFY(parseTimestamp(QStringLiteral("2026-11-13"), &ms));
    QVERIFY(ms > 0);
}

void TestRestQuery::timestamp_milliseconds13Digits() {
    qint64 ms = 0;
    QVERIFY(parseTimestamp(QStringLiteral("1763013600000"), &ms));
    QCOMPARE(ms, 1763013600000LL);
}

void TestRestQuery::timestamp_seconds10Digits() {
    qint64 ms = 0;
    QVERIFY(parseTimestamp(QStringLiteral("1763013600"), &ms));
    QCOMPARE(ms, 1763013600000LL);
}

void TestRestQuery::timestamp_secondsAndMillis_meanTheSameMoment() {
    // ★★★ 本文件最要紧的一条。
    //   10 位(秒)和 13 位(毫秒)必须落在【同一个时刻】上。
    //   把毫秒当秒 → 时间落在 55000 年 → 查出来永远是空,
    //   而接口回 200 + 空数组 —— 看着像"这段时间没有报警"。
    qint64 secs = 0;
    qint64 millis = 0;
    QVERIFY(parseTimestamp(QStringLiteral("1763013600"), &secs));
    QVERIFY(parseTimestamp(QStringLiteral("1763013600000"), &millis));
    QCOMPARE(secs, millis);
}

void TestRestQuery::timestamp_garbage_isRejected() {
    qint64 ms = -1;
    QVERIFY2(!parseTimestamp(QStringLiteral("abc"), &ms),
             "★ 判不出来必须说判不出来 —— 不许退回默认值(退回 = 静默失败)");
    QCOMPARE(ms, -1);   // 出参不许被改
}

void TestRestQuery::timestamp_wrongDigitCount_isRejected() {
    qint64 ms = 0;
    QVERIFY2(!parseTimestamp(QStringLiteral("176301360"), &ms), "9 位:位数不对,不猜");
    QVERIFY2(!parseTimestamp(QStringLiteral("17630136000000"), &ms), "14 位:位数不对,不猜");
}

void TestRestQuery::timestamp_empty_isRejected() {
    qint64 ms = 0;
    QVERIFY(!parseTimestamp(QString(), &ms));
    QVERIFY(!parseTimestamp(QStringLiteral("   "), &ms));
}

// =============================================================================
// ② limit
// =============================================================================

void TestRestQuery::limit_valid() {
    int n = 0;
    QVERIFY(parseLimit(QStringLiteral("50"), &n));
    QCOMPARE(n, 50);
}

void TestRestQuery::limit_nonNumeric_isRejected() {
    int n = -1;
    QVERIFY(!parseLimit(QStringLiteral("abc"), &n));
    QCOMPARE(n, -1);
}

void TestRestQuery::limit_zero_isRejected() {
    // limit=0 不是"取 0 条",是"没传对"
    int n = -1;
    QVERIFY2(!parseLimit(QStringLiteral("0"), &n), "★ limit=0 必须被拒,不能当成'取 0 条'");
}

void TestRestQuery::limit_negative_isRejected() {
    int n = -1;
    QVERIFY(!parseLimit(QStringLiteral("-5"), &n));
}

void TestRestQuery::limit_tooLarge_isClamped() {
    // ★ 超上限 → 截断,【不】报错。
    //   客户端拿不到数据比拿到部分数据更糟。
    int n = 0;
    QVERIFY2(parseLimit(QStringLiteral("999999"), &n), "★ 超上限要截断,不是让整条请求失败");
    QCOMPARE(n, kMaxAlarmLimit);
}

// =============================================================================
// ③ level
// =============================================================================

void TestRestQuery::level_allFourValues() {
    int n = -1;
    for (int i = 0; i <= 3; ++i) {
        n = -1;
        QVERIFY(parseMinLevel(QString::number(i), &n));
        QCOMPARE(n, i);
    }
}

void TestRestQuery::level_outOfRange_isRejected() {
    int n = -1;
    QVERIFY2(!parseMinLevel(QStringLiteral("4"), &n), "★ AlarmLevel 只有 4 档(0..3)");
    QVERIFY(!parseMinLevel(QStringLiteral("-1"), &n));
}

void TestRestQuery::level_nonNumeric_isRejected() {
    int n = -1;
    QVERIFY(!parseMinLevel(QStringLiteral("high"), &n));
}

// =============================================================================
// ④ 整包
// =============================================================================

void TestRestQuery::emptyQuery_usesDefaults() {
    AlarmQuery q;
    QString bad;
    QVERIFY(parseAlarmQuery(QUrlQuery(), &q, &bad));

    QCOMPARE(q.limit, kDefaultAlarmLimit);
    QCOMPARE(q.minLevel, 0);
    QVERIFY2(!q.hasFrom, "★ 没给 from 就是没给 —— 不能当成有");
    QVERIFY(!q.hasTo);
    QVERIFY(!q.hasArea);
}

void TestRestQuery::emptyQuery_areaIsNull() {
    // ★ 没给 area ⇒ 传 null(不筛)。空串(非 null)是另一回事。
    AlarmQuery q;
    QVERIFY(parseAlarmQuery(QUrlQuery(), &q));
    QVERIFY2(q.area.isNull(), "★ 没给 area 时必须是 null(不按区域筛),不是空串");
}

void TestRestQuery::area_emptyButPresent_meansUnassignedOnly() {
    // ★ 给了但是空的 = 只看未分配。老库里全部记录都在这一桶 ——
    //   写成 null 的话,"筛未分配"会退化成"不筛",结果多出一堆,而且不报任何错。
    AlarmQuery q;
    QVERIFY(parseAlarmQuery(QUrlQuery(QStringLiteral("area=")), &q));
    QVERIFY(q.hasArea);
    QVERIFY2(q.area.isEmpty(), "area 是空的");
    QVERIFY2(!q.area.isNull(), "★ 但它【不是 null】—— null 和空串在筛选器里是两回事");
}

void TestRestQuery::area_withValue_isPassedThrough() {
    AlarmQuery q;
    QVERIFY(parseAlarmQuery(QUrlQuery(QStringLiteral("area=%E6%B3%B5%E6%88%BF")), &q));
    QVERIFY(q.hasArea);
    QCOMPARE(q.area, QStringLiteral("泵房"));
}

void TestRestQuery::badFrom_namesTheParameter() {
    AlarmQuery q;
    QString bad;
    QVERIFY2(!parseAlarmQuery(QUrlQuery(QStringLiteral("from=abc")), &q, &bad),
             "★ from 解析不了必须报错,不能退回默认值");
    QCOMPARE(bad, QStringLiteral("from"));
}

void TestRestQuery::badTo_namesTheParameter() {
    AlarmQuery q;
    QString bad;
    QVERIFY(!parseAlarmQuery(QUrlQuery(QStringLiteral("to=abc")), &q, &bad));
    QCOMPARE(bad, QStringLiteral("to"));
}

void TestRestQuery::badLimit_namesTheParameter() {
    AlarmQuery q;
    QString bad;
    QVERIFY(!parseAlarmQuery(QUrlQuery(QStringLiteral("limit=0")), &q, &bad));
    QCOMPARE(bad, QStringLiteral("limit"));
}

void TestRestQuery::badLevel_namesTheParameter() {
    AlarmQuery q;
    QString bad;
    QVERIFY(!parseAlarmQuery(QUrlQuery(QStringLiteral("level=9")), &q, &bad));
    QCOMPARE(bad, QStringLiteral("level"));
}

void TestRestQuery::reversedRange_namesTheParameter() {
    // ★ from > to 是【非法区间】,不是"空结果"。
    //   回空数组会让客户端以为"这段时间没有报警" ——
    //   真相是"你的查询条件自相矛盾"。两者必须分得开。
    // ★ 时间戳要用【13 位毫秒】——位数不对它会先按"时间戳非法"拒掉,
    //   那就变成另一种错误了(range 就轮不到上场)。
    AlarmQuery q;
    QString bad;
    QVERIFY2(!parseAlarmQuery(
                 QUrlQuery(QStringLiteral("from=1763013600000&to=1763010000000")),
                 &q, &bad),
             "★ from>to 必须报错,不能回空数组");
    QCOMPARE(bad, QStringLiteral("range"));
}

void TestRestQuery::onlyFrom_givesNoTo() {
    AlarmQuery q;
    QVERIFY(parseAlarmQuery(QUrlQuery(QStringLiteral("from=1763013600000")), &q));
    QVERIFY(q.hasFrom);
    QVERIFY2(!q.hasTo, "★ 只给一半是合法的(查'从某时刻到现在'),不能报错");
}

void TestRestQuery::onlyTo_givesNoFrom() {
    AlarmQuery q;
    QVERIFY(parseAlarmQuery(QUrlQuery(QStringLiteral("to=1763013600000")), &q));
    QVERIFY(q.hasTo);
    QVERIFY(!q.hasFrom);
}

void TestRestQuery::failedParse_doesNotLeakPartialResult() {
    // ★ 解析失败时,出参必须是【干净的】——
    //   半成品(from 解出来了、area 还没解)漏给调用方的话,
    //   调用方可能当成"合法的部分结果"用。
    AlarmQuery q;
    q.limit = 999;          // 先放一个值,看解析失败会不会把它改掉
    QString bad;
    QVERIFY(!parseAlarmQuery(
        QUrlQuery(QStringLiteral("from=1763013600000&to=abc")), &q, &bad));
    QCOMPARE(q.limit, 999);   // 没被改 ⇒ 没有半成品漏出来
    QVERIFY(!q.hasFrom);      // from 虽然解出来了,但整个包失败了,不该留在出参里
}

// =============================================================================
// ⑤ hasQueryItem
// =============================================================================

void TestRestQuery::hasQueryItem_distinguishesMissingFromEmpty() {
    const QUrlQuery q(QStringLiteral("area=&limit=10"));
    QVERIFY2(hasQueryItem(q, QStringLiteral("area")), "★ 给了但是空的 —— 参数【存在】");
    QVERIFY(hasQueryItem(q, QStringLiteral("limit")));
    QVERIFY2(!hasQueryItem(q, QStringLiteral("from")), "没给的参数不存在");
}

QTEST_MAIN(TestRestQuery)
#include "tst_RestQuery.moc"

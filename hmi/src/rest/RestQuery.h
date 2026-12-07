// ============================================================================
// 阶段 G · G2 · REST 查询参数解析(公共层)
//
// 文件职责:把 HTTP query string 解析成【有类型、有边界】的查询条件。
//
// ★ 为什么单独成文件、而且必须抽到公共层 =====
//
//   这类"参数解析"是最容易写出【静默失败】的地方:
//   参数名拼错 / 时间格式不对 / limit 传了负数 ——
//   如果解析器不报错、而是"退回默认值",那么调用方拿到的是一个
//   【看起来合法的、其实不是用户要的那个】查询结果。
//   现场表现:"我筛了 10 月,怎么出来的是全部?"
//
//   ⇒ 规矩:解析【失败】必须让调用方知道(false / 明确的错误码),
//     不许悄悄用默认值顶替。
//     只有"参数根本没给"才算默认值 —— 那两件事必须分得开。
//
// ★ 区域(area)的两种"空"必须分清(这是从 AlarmRecorder 抄来的规矩) =====
//
//   src/history/AlarmRecorder.h:66-78 讲得很清楚:
//     QString()   (null) = 【不按区域筛】
//     空串(非 null) = 【只看未分配】
//   为什么:老库里所有记录都没有区域这一列(是 NULL),
//   用户在一个老库上选"一号泵房"会得到 0 行,
//   他会以为"没有历史"—— 而真相是那些记录都在、只是没有区域。
//   ⇒ 拿筛选器制造一次静默失败。
//   所以本文件用 hasArea 区分这两种情况,不用 isEmpty()。
//
// 关联:src/rest/RestServer.cpp,src/history/AlarmRecorder.h
// ============================================================================

#pragma once

#include <QString>
#include <QUrlQuery>

namespace qwhmi::rest {

// 报警历史查询条件
struct AlarmQuery {
    qint64  fromMs   = 0;
    qint64  toMs     = 0;
    bool    hasFrom  = false;
    bool    hasTo    = false;
    int     limit    = 200;      // 默认 200 条
    int     minLevel = 0;        // 0 = 不按等级筛
    QString area;                // ★ null = 不按区域筛;空串(非 null) = 只看未分配
    bool    hasArea  = false;
};

// 默认 / 上限(写在这里,不要散在各处)
inline constexpr int kDefaultAlarmLimit = 200;
inline constexpr int kMaxAlarmLimit     = 1000;

// ===== 时间参数 =====
//
// 支持三种写法(工业现场的客户端三种都有):
//   ① ISO8601   "2026-11-13T10:00:00Z" / "2026-11-13T10:00:00+08:00"
//   ② 毫秒时间戳  1763013600000   (13 位)
//   ③ 秒时间戳    1763013600      (10 位)
// 判不出来 → 返回 false(调用方必须报 400,不许退回默认值)
bool parseTimestamp(const QString& s, qint64* outMs);

// ===== limit =====
//
//   非数字 / <= 0 → false(调用方报 400)
//   > 上限 → 【截断】到上限,不报错 —— limit 太大的正确反应是"少给几条",
//   不是"整条请求失败"(客户端拿不到数据比拿到部分数据更糟)。
bool parseLimit(const QString& s, int* outLimit);

// ===== 等级 =====
//   AlarmLevel: 0=Info 1=Warning 2=Critical 3=Emergency
//   越界 → false
bool parseMinLevel(const QString& s, int* outLevel);

// ===== 整包解析 =====
//
// 返回 false = 参数【非法】(调用方回 400 并说明是哪个参数);
// 返回 true  = 参数可用(没给的用默认值)。
//
// ★ 注意 hasFrom/hasTo:from 给了 to 没给是【合法】的(查"从某时刻到现在"),
//   不能因为"只给一半"就报错。
//
// badParam(可选)= 解析失败时填上【是哪个参数出的问题】("from" / "to" /
// "limit" / "level" / "range")。
// ★ 为什么非要有它:回一句"参数错误"的话,客户端不知道该改哪个 ——
//   它要么全部重试(有的参数本来就对),要么干脆放弃。
//   错误信息必须能【指向】一个具体字段。
bool parseAlarmQuery(const QUrlQuery& q, AlarmQuery* out, QString* badParam = nullptr);

// 单个查询参数是否存在(区分"没给"和"给了但为空")
bool hasQueryItem(const QUrlQuery& q, const QString& key);

} // namespace qwhmi::rest

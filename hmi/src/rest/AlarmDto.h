// ============================================================================
// 阶段 G · G2 · 报警 JSON 序列化(公共层)
//
// 文件职责:把"当前活动报警"和"报警历史记录"变成 JSON。
//
// ★ 为什么活动报警和历史记录要分开两个函数 =====
//
//   两者字段【不一样】,混成一个会逼出一堆"这个字段在这张表里是空的":
//     活动报警:有 id / state / triggered_at / acknowledged_at / recovered_at
//     历史记录:有 alarm_id / action(4 个动作之一)/ at / user
//   一个统一函数 + 一堆 optional 字段,客户端就得为每个端点猜哪些字段有意义。
//   ⇒ 两套字段,两个函数,各自把该有的字段给全。
//
// 字段名同样是 snake_case(边界转换,见 TagDto.h 头文件里那段说明)。
//
// 关联:src/rest/RestServer.cpp, Alarm.h, src/history/AlarmRecorder.h
// ============================================================================

#pragma once

#include <QJsonObject>
#include <QString>

// ★ 必须真 include,不能只前向声明。
//   Record 是 AlarmRecorder 的【嵌套类型】,而嵌套类型要求外围类
//   【是完整类型】才能命名 —— 只写 "class AlarmRecorder;" 的话
//   引用 AlarmRecorder::Record 会编译不过(跟 Variable.h 里
//   DataType 那个坑同族,见 src/util/ValueCoercion.h 的注释)。
#include "Alarm.h"
#include "history/AlarmRecorder.h"

namespace qwhmi::rest {

// 当前活动报警 → JSON
QJsonObject alarmToJson(const Alarm& a);

// 报警历史一行 → JSON
QJsonObject alarmRecordToJson(const qwhmi::history::AlarmRecorder::Record& r);

// 报警等级 → 名字(Info/Warning/Critical/Emergency)
QString alarmLevelName(int level);

} // namespace qwhmi::rest

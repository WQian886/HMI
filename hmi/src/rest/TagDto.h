// ============================================================================
// 阶段 G · G2 · 点位 JSON 序列化(公共层)
//
// 文件职责:把 Variable 变成 JSON 对象;把一批 Variable 变成 JSON 数组。
//
// ★ 为什么单独成文件(而不是在 handler 里现拼) =====
//
//   ① 【判据要能单独测】:JSON 长什么样是【接口契约】,
//      第三方(MES/ERP)是照着这个 JSON 写代码的。
//      契约一变就是 breaking change,必须有一层能单独钉住它的判据。
//      混在 handler 里就变成"要起服务器才能测 JSON"。
//   ② 【质量必须一起给】:Variable::quality 初值是 Bad
//      (Variable.h:167 —— 还没读到 PLC 就是 Bad)。
//      只给值不给质量,客户端会拿一个"Bad 质量的值"当真值用。
//      ★ 这跟 OPC UA 的 StatusCode 是同一件事,两边必须一致。
//
// ★ 字段名用 snake_case =====
//
//   第三方集成商写代码用 snake_case(Python/JS 生态的事实标准),
//   而本仓库内部是 camelCase(Variable::displayName)。
//   ⇒ 边界上做一次转换,里面还是各写各的。
//
// 关联:src/rest/RestServer.cpp,Variable.h, AlarmDto.h
// ============================================================================

#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>

class Variable;

namespace qwhmi::rest {

// 单个点位 → JSON
//
// 字段:
//   name            变量名(唯一标识)
//   display_name    操作员看到的名字(别名优先)
//   aliases         全部别名
//   address         PLC 内地址
//   plc_id          属于哪台 PLC
//   data_type       Bool/Int16/UInt16/Int32/Float
//   access          ReadOnly/ReadWrite
//   writable        能不能写(比 access 更直接的一个布尔)
//   value           当前值(null = 还没有值)
//   quality         Good/Bad/Stale  ← ★ 别丢
//   timestamp       上次更新时刻(ISO8601,null = 从来没更新过)
//   poll_interval_ms 轮询周期
//   derived         是不是派生量
//   range           {min,max} 或 null(没配范围)
QJsonObject tagToJson(const Variable& v);

// 一批点位 → JSON 数组
QJsonArray tagsToJson(const QList<Variable*>& vars);

} // namespace qwhmi::rest

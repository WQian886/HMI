// ============================================================================
// 阶段 G · G3 · 变量写入闸(公共层)
//
// 文件职责:【唯一】的"把一个值写进 Variable"实现 —— 四道闸 + 落地 + 标脏。
//
// ===== 为什么把它从 ControlBase 里搬出来 =====
//
//   原来的四道闸住在 src/widgets/base/ControlBase.cpp:writeToPlc 里,
//   那是【控件】的写回通道。阶段 G 要开第二条写通道(REST / OPC UA 远程写),
//   如果在 REST 那边"照着抄一遍",就出现了本仓库反复吃过的那种形状:
//   两份实现,改一处忘另一处 —— 而且两边都"看起来能跑"。
//   (同类事故:src/util/ValueCoercion.h:20-25 记的那条 ——
//    24 小时长跑里"报警→联动→PLC 写"整条通路一次都没跑通,
//    根因就是各写了一份,控件写了、联动没写。)
//
//   ⇒ 所以这里把闸抽出来,ControlBase 和 REST 都调它。
//   ControlBase 那边的【文案】留在 ControlBase 自己手里(见 .cpp 里的 switch),
//   公共层只给"是哪一道闸挡的",不生产面向操作员的句子 ——
//   理由:控件说"控件未绑定变量",API 说"变量不存在",同一道闸两句话。
//
// ===== 为什么角色(role)是【参数】而不是从 CurrentUser 拿 =====
//
//   ControlBase 的闸 3 查的是【本机登录用户】的权限(CurrentUser::instance())。
//   REST 写端点没有"本机登录用户"这回事 —— 它查的应该是
//   【Bearer token 所属那个用户】的权限。
//   两者都是"某个角色有没有 WriteVariable",但来源不同。
//   ⇒ 角色由调用方显式传进来。公共层【不】去猜调用方是谁。
//
// ★ 线程:本函数只在主线程调用(整个工程是单线程,见
//   src/plc/PlcConnectionManager.h:43-47)。Variable / VariableManager
//   【无锁】,所以调用方必须保证在主线程。本函数不做任何加锁。
//
// 关联:src/widgets/base/ControlBase.cpp(writeToPlc 改成调这里),
//      src/rest/RestServer.cpp(REST 写端点),Variable.h, auth/Permission.h
// ============================================================================

#pragma once

#include "auth/Role.h"

#include <QString>
#include <QVariant>

class Variable;

namespace qwhmi::plc {

// 写入被挡下的原因。
// ★ 用枚举而不是字符串:调用方要能【分支】处理
//   (REST 要映射成不同的 HTTP 状态码,控件要显示不同的中文),
//   靠字符串比较迟早写岔。
enum class WriteGate {
    Ok = 0,        // 通过
    NoVariable,    // 变量不存在(控件语境 = 压根没绑定)
    ReadOnly,      // 变量是只读的(传感器数据)
    NotWritable,   // 变量不可写(派生量:值由表达式算出来,不是写进去的)
    NoPermission,  // 角色没有 WriteVariable 权限
    TypeMismatch,  // 值适配不成变量声明的数据类型
    OutOfRange     // 变量拒绝(超出设定范围)
};

struct WriteOutcome {
    WriteGate gate = WriteGate::Ok;

    // ★ 类型适配之后的值(闸 4 通过时才有意义,否则是无效 QVariant)。
    //   为什么要把它【带出来】:调用方要写给人看的拒绝理由,
    //   而理由里的值应该是【适配后】的那个(控件那边一直是这么写的:
    //   "变量「X」拒绝值 150(超出设定范围)" —— 150 是适配后的整数,
    //   不是调用方传进来的 "150.0")。
    //   不带出来的话,调用方只能拿原始值重新适配一遍 —— 那又是一份实现。
    QVariant typedValue;

    bool accepted() const { return gate == WriteGate::Ok; }

    // 便于日志/JSON:把闸翻成稳定的英文短名(不给中文句子 ——
    // 面向操作员的文案由调用方按自己的语境写)。
    static const char* gateName(WriteGate g);
};

// ===== 唯一的变量写入实现 =====
//
// raw     : 调用方给的值(可能是 double / 字符串 / bool,先按变量类型适配)
// role    : 【谁】在写 —— 决定闸 3(权限)
// checkRange : 是否查变量的设定范围。默认 true;
//           false 只给"PLC 回读路径"用(原始寄存器值可能超工程值范围)
//
// 行为(与搬出来之前逐条一致):
//   闸 1 变量存在
//   闸 2 变量不是只读
//   闸 3 派生量不可写
//   闸 4 role 有 WriteVariable 权限
//   闸 5 raw 能适配成变量声明的数据类型
//   闸 6 Variable::setValue 不返回 Rejected(超范围)
//
// 全过 ⇒ 变量本地值已更新 + 已 markDirty(WriteScheduler 会把它写回 PLC)。
// ★ markDirty 必须在公共层里:漏了它,值改了但【永远不会写回 PLC】——
//   而那种故障现场是"看起来完全正常"。
WriteOutcome writeVariable(Variable* v, const QVariant& raw,
                            qwhmi::auth::Role role, bool checkRange = true);

} // namespace qwhmi::plc

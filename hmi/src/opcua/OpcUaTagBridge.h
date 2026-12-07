// ============================================================================
// 阶段 G · G1 · OPC UA 点位桥(公共层)
//
// 文件职责:把 OPC UA 的"读写一个节点"翻译成工程的"读/写一个 Variable"。
//   —— 【不含 socket、不含 UA_Server】。它只认识两个东西:
//      一边是 UA_Variant(OPC UA 的值),一边是 Variable(工程的值)。
//
// ★ 为什么它单独成文件(而不是塞进 OpcUaServer 里)
//   ------------------------------------------------------------------
//   本仓库反复吃过的那一类事故:判据只能连着真服务器才测得到,
//   而"请求没到服务器"和"服务器处理错了"分不开 ——
//   一次红到底是哪边的问题,现场无从判断。
//
//   拆开之后:
//     · 类型映射的判据 → 直接调 OpcUaValueMap(纯函数)
//     · 读写语义的判据 → 直接调 TagBridge(给它一个真的 VariableManager)
//     · 端到端的判据   → 才去起真的 OPC UA 服务器 + 真的客户端
//   三层各自能红,而且红的含义不同。
//
// ★ 写为什么必须走 src/plc/VariableWriteRequest.h 那道闸
//   OPC UA 是第三条写通道(控件写回 / REST / OPC UA)。
//   如果这里自己判"能不能写",就出现了第三份闸 ——
//   "画面上写不进的值,OPC UA 能写进去"。
//   ⇒ 一律调公共闸,角色的语义写在下面。
//
// ★ 角色为什么固定是 Admin
//   OPC UA 这条通道【没有"本机登录用户"这回事】——
//   它是网络上的另一台机器发过来的请求,对应的是 REST 里的 Bearer token。
//   本阶段(G1)OPC UA 侧【还没有做用户身份认证】,
//   防护靠的是"默认只绑 127.0.0.1"(跟 REST 一样)。
//   ⇒ 这里按 Admin 放行,但【每一次写都进审计日志】(谁、写了什么、结果)。
//     将来接上 X509 / 用户名密码之后,只需要把角色换成"认证出来的那个角色",
//     闸还是这一道闸。
//
// 关联:src/opcua/OpcUaValueMap.h(类型映射), src/opcua/OpcUaServer.h(接线层),
//      src/plc/VariableWriteRequest.h(写闸), src/auth/AuditLog.h(审计)
// ============================================================================

#pragma once

#include "open62541.h"

#include <QString>
#include <QVariant>

#include "opcua/OpcUaValueMap.h"
#include "plc/VariableWriteRequest.h"

class Variable;
class VariableManager;

namespace qwhmi::opcua {

// 写闸的结果 → OPC UA 状态码。
//
// ★ 为什么映射表放【公共层】
//   UA 客户端只看得懂状态码,看不见"闸 4"这种内部说法。
//   映射表只有一份 ⇒ 客户端看到的和单测断言的是同一张表。
//   写成两处的话,迟早漂 —— 而漂了以后,"客户端说写成功了但其实没写"
//   这种故障在现场是【完全看不出来】的。
//
//   映射理由(逐条):
//     Ok           → GOOD              写成功
//     NoVariable   → BADNODEIDUNKNOWN  节点还在,但工程里的点位没了
//     ReadOnly     → BADNOTWRITABLE    这台 PLC 不许写(传感器)
//     NotWritable  → BADNOTWRITABLE    派生量,值是算出来的
//     NoPermission → BADUSERACCESSDENIED 这个角色没资格写
//     TypeMismatch → BADTYPEMISMATCH   值装不进这个点位声明的类型
//     OutOfRange   → BADOUTOFRANGE     超工程值范围(设定上下限)
UA_StatusCode statusForGate(qwhmi::plc::WriteGate g);

// 点位桥。
//
// ★ 不缓存 Variable* ——
//   VariableManager 允许"同名替换"(见 VariableManager.h 的 addVariable 注释):
//   换上去的是【另一个对象】,老指针当场失效。
//   ⇒ 每次读写都按名字重新 findVariable()。名字查不到就是"点位没了"。
class TagBridge {
public:
    explicit TagBridge(VariableManager* vars = nullptr);

    void setVariables(VariableManager* v) { vars_ = v; }
    VariableManager* variables() const { return vars_; }

    // 点位是否存在
    bool hasTag(const QString& name) const;

    // 点位的【声明类型】→ UA 类型。
    //   false = 点位不存在。
    //   ★ 服务器建节点时用这个决定 dataType;类型变了要重建节点
    //     (节点的 dataType 跟变量的类型必须一致,否则客户端写的值
    //      会被 open62541 在框架层就拒掉,压根到不了写闸)。
    bool typeFor(const QString& name, UaType* out) const;

    // 点位能不能写(只读点位在 OPC UA 里暴露成"只读")
    bool writableFor(const QString& name) const;

    // 读当前值(工程侧的值)。
    //   false = 读不到。status 一定被填上:
    //     · 点位不存在   → BADNODEIDUNKNOWN
    //     · 还没从 PLC 读到值 → BADWAITINGFORINITIALDATA(不是错误,是"还没数据")
    bool readValue(const QString& name, QVariant* out, UA_StatusCode* status) const;

    // 读当前值并转成 UA_Variant(服务器读回调用这个)。
    //   false = 读不到 / 值装不进声明的类型(status 会被填上)
    //   ★ 调用方负责 UA_Variant_clear(out)(本函数不接管已有内容)。
    bool readVariant(const QString& name, UA_Variant* out, UA_StatusCode* status) const;

    // 写 —— 走【公共写闸】(与画面写回同一道闸)。
    //   写成功 ⇒ 变量本地值已更新 + 已 markDirty(WriteScheduler 会写回 PLC)。
    //   ★ 每次写都进审计日志(成功和被拒都记)。
    bool writeValue(const QString& name, const QVariant& value, UA_StatusCode* status);

private:
    // 审计:把一次写操作记进 audit-YYYY-MM-DD.log
    void auditWrite(const QString& name, const char* gate, const QString& detail);

    VariableManager* vars_ = nullptr;
};

} // namespace qwhmi::opcua

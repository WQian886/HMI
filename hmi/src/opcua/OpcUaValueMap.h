// ============================================================================
// 阶段 G · G1 · OPC UA 值类型映射(公共层 · 纯函数)
//
// 文件职责:回答两个问题 ——
//   ① 工程的 Variable 声明类型,对应 OPC UA 的哪个内置类型?
//   ② 一个值(QVariant / UA_Variant)在两边怎么互转?
//
// ★ 为什么单独成文件(而不是塞进 OpcUaServer 里)
//   ------------------------------------------------------------------
//   类型映射是【纯函数】:给它一个值,它给你一个值,不碰服务器、不碰工程。
//   而它恰恰是最容易出错的一块 ——
//     · Variable::DataType 有 Bool/Int16/UInt16/Int32/Float 五种,
//       UA 内置类型有 Boolean/Int16/UInt16/Int32/Float/String……
//     · 漏了 UInt16 的负数回绕(int -1 → UInt16 65535),
//       现场表现是"我明明要停机,结果设备跑到了最高速"。
//   把这段逻辑埋在 server 的回调里 ⇒ 判据只能连真服务器才能测到它,
//   而连服务器慢、脆、"请求没到"和"处理错了"分不开。
//   ⇒ 抽成纯函数层,判据直接调它。
//
// ★ 为什么 include open62541.h(而不是把 UA 类型藏起来)
//   映射的【两端】就是 UA 类型。藏起来只会多一层无意义的转换。
//   open62541.h 自带 extern "C" 守卫,C++ 直接 include 是安全的。
//   ★ 但这个头很大(2.8 MB)⇒ 任何 include 它的编译单元都会慢几秒。
//     所以只有 opcua/ 目录下的文件 include 它,别的地方别碰。
//
// 关联:src/opcua/OpcUaTagBridge.h(用它的读/写),src/opcua/OpcUaServer.h
// ============================================================================

#pragma once

#include "open62541.h"

#include <QString>
#include <QVariant>

#include "Variable.h"

namespace qwhmi::opcua {

// ★ 枚举值直接取 UA_TYPES_* 的下标 —— 这样 uaDataType() 就是一次查表,
//   不用写一串 if/else(那种写法迟早漏一支)。
enum class UaType {
    Boolean = UA_TYPES_BOOLEAN,
    Int16   = UA_TYPES_INT16,
    UInt16  = UA_TYPES_UINT16,
    Int32   = UA_TYPES_INT32,
    Float   = UA_TYPES_FLOAT,
    String  = UA_TYPES_STRING
};

// 变量声明类型 → UA 类型
UaType uaTypeFor(Variable::DataType t);

// UA 类型 → 稳定的英文短名(日志/诊断/测试断言用,不是给人看的句子)
const char* uaTypeName(UaType t);

// UA 类型 → 它的 UA_DataType(查 UA_TYPES[] 表)
const UA_DataType* uaDataType(UaType t);

// QVariant → UA_Variant(标量)
//
//   返回 false = 这个值装不进这个类型(比如把字符串塞进 Float)。
//   ★ 不猜、不硬转:装不进去就说装不进去 —— 写闸那边会把它判成
//     TypeMismatch,现场看到的是"这个点位的类型不接受这个值",
//     而不是"值莫名其妙变成了 0"。
//   ★ 调用方负责 UA_Variant_clear(out)(本函数不接管已有内容)。
bool toUaVariant(const QVariant& value, UaType type, UA_Variant* out);

// UA_Variant → QVariant
//
//   返回 false = variant 里装的不是标量,或者类型认不出来。
//   数组也返回 false(本项目的点位都是标量)。
bool fromUaVariant(const UA_Variant* v, QVariant* out);

// 写路径专用:UA_Variant → QVariant,按【变量声明的类型】理解
//
//   与 fromUaVariant 的区别:fromUaVariant 保持"UA 那边是什么类型就是什么类型",
//   而这里按变量声明来解读 —— 比如变量声明是 UInt16,客户端发来一个 Int16,
//   这里把它当 UInt16 读(交给写闸去做范围检查)。
//   ★ 越界(比如 Int16 装不下的值硬塞进 UInt16)不在这里判 ——
//     那是写闸的活(闸 5/闸 6),这里只负责"读出来",不越权。
bool uaToQVariant(const UA_Variant* v, Variable::DataType type, QVariant* out);

} // namespace qwhmi::opcua

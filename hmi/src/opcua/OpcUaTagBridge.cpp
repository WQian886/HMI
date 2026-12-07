// ============================================================================
// 阶段 G · G1 · OPC UA 点位桥(实现)
//
// 见 OpcUaTagBridge.h 的文件头(为什么单独成文件、为什么写必须走公共闸)。
// ============================================================================

#include "opcua/OpcUaTagBridge.h"

#include "Variable.h"
#include "VariableManager.h"
#include "auth/AuditLog.h"
#include "auth/Role.h"

namespace qwhmi::opcua {

UA_StatusCode statusForGate(qwhmi::plc::WriteGate g)
{
    switch(g) {
    case qwhmi::plc::WriteGate::Ok:           return UA_STATUSCODE_GOOD;
    case qwhmi::plc::WriteGate::NoVariable:   return UA_STATUSCODE_BADNODEIDUNKNOWN;
    case qwhmi::plc::WriteGate::ReadOnly:     return UA_STATUSCODE_BADNOTWRITABLE;
    case qwhmi::plc::WriteGate::NotWritable:  return UA_STATUSCODE_BADNOTWRITABLE;
    case qwhmi::plc::WriteGate::NoPermission: return UA_STATUSCODE_BADUSERACCESSDENIED;
    case qwhmi::plc::WriteGate::TypeMismatch: return UA_STATUSCODE_BADTYPEMISMATCH;
    case qwhmi::plc::WriteGate::OutOfRange:   return UA_STATUSCODE_BADOUTOFRANGE;
    }
    return UA_STATUSCODE_BADUNEXPECTEDERROR;
}

// ---------------------------------------------------------------------------

TagBridge::TagBridge(VariableManager* vars)
    : vars_(vars)
{
}

bool TagBridge::hasTag(const QString& name) const
{
    return vars_ && vars_->findVariable(name) != nullptr;
}

bool TagBridge::typeFor(const QString& name, UaType* out) const
{
    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if(!v)
        return false;
    if(out)
        *out = uaTypeFor(v->dataType());
    return true;
}

bool TagBridge::writableFor(const QString& name) const
{
    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if(!v)
        return false;
    return v->access() == Variable::Access::ReadWrite;
}

bool TagBridge::readValue(const QString& name, QVariant* out,
                           UA_StatusCode* status) const
{
    if(status)
        *status = UA_STATUSCODE_BADUNEXPECTEDERROR;
    if(!out)
        return false;

    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if(!v) {
        // 节点还在,但工程里的点位没了(变量被删了/换工程了)
        if(status)
            *status = UA_STATUSCODE_BADNODEIDUNKNOWN;
        return false;
    }

    const QVariant val = v->value();
    if(!val.isValid()) {
        // ★ 不是错误,是"还没数据":Variable 的初值是空 QVariant,
        //   等第一次轮询回包才有值(见 Variable.h 的 value_)。
        //   回 BADWAITINGFORINITIALDATA 而不是 BADUNEXPECTEDERROR ——
        //   前者告诉客户端"等一下就好",后者会被当成故障。
        if(status)
            *status = UA_STATUSCODE_BADWAITINGFORINITIALDATA;
        return false;
    }

    *out = val;
    if(status)
        *status = UA_STATUSCODE_GOOD;
    return true;
}

bool TagBridge::readVariant(const QString& name, UA_Variant* out,
                             UA_StatusCode* status) const
{
    if(status)
        *status = UA_STATUSCODE_BADUNEXPECTEDERROR;
    if(!out)
        return false;

    QVariant val;
    if(!readValue(name, &val, status))
        return false;

    Variable* v = vars_->findVariable(name);
    if(!v) {
        // 理论上到不了(上面刚查到过),但两次查找之间变量可能被换掉。
        // 宁可回一个明确的错,也不要拿一个来路不明的指针往下走。
        if(status)
            *status = UA_STATUSCODE_BADNODEIDUNKNOWN;
        return false;
    }

    UA_Variant_init(out);
    const UaType t = uaTypeFor(v->dataType());
    if(!toUaVariant(val, t, out)) {
        // 值装不进声明的类型 —— 变量里存的值跟它的声明类型对不上。
        // 这在正常流程里不该发生(Variable::setValue 强制类型),
        // 真发生了就是数据被外部改坏了 —— 如实报出去,别猜。
        if(status)
            *status = UA_STATUSCODE_BADTYPEMISMATCH;
        UA_Variant_clear(out);
        UA_Variant_init(out);
        return false;
    }

    if(status)
        *status = UA_STATUSCODE_GOOD;
    return true;
}

bool TagBridge::writeValue(const QString& name, const QVariant& value,
                            UA_StatusCode* status)
{
    if(status)
        *status = UA_STATUSCODE_BADUNEXPECTEDERROR;

    Variable* v = vars_ ? vars_->findVariable(name) : nullptr;
    if(!v) {
        if(status)
            *status = UA_STATUSCODE_BADNODEIDUNKNOWN;
        auditWrite(name, "no_variable",
                   QStringLiteral("点位在工程里不存在"));
        return false;
    }

    // ★ 唯一的写通道 —— 画面写回也走这一道(闸 1~6 全在这里)。
    const qwhmi::plc::WriteOutcome out =
        qwhmi::plc::writeVariable(v, value, qwhmi::auth::Role::Admin, true);

    if(status)
        *status = statusForGate(out.gate);

    if(!out.accepted()) {
        auditWrite(name,
                   qwhmi::plc::WriteOutcome::gateName(out.gate),
                   QStringLiteral("value=%1").arg(value.toString()));
        return false;
    }

    auditWrite(name, "ok",
               QStringLiteral("value=%1").arg(out.typedValue.toString()));
    return true;
}

void TagBridge::auditWrite(const QString& name, const char* gate,
                           const QString& detail)
{
    // ★ 为什么审计写在【桥】里,而不是服务器的回调里
    //   桥是【所有】OPC UA 写的唯一入口 —— 回调只是它的一个调用方。
    //   写在回调里,就多了一个"可以绕过审计"的入口(将来加第二个回调时
    //   忘了写审计,或者某条路径直接调 writeVariable 就没记录)。
    //   同理,REST 那边的审计写在 RestApi 里 —— 两边各写各的,
    //   但【每一边的唯一入口】都有审计,这就是能守住的不变量。
    qwhmi::auth::AuditLog::instance().append(
        QStringLiteral("variable.write"),
        QStringLiteral("opcua"),
        qwhmi::auth::roleToString(qwhmi::auth::Role::Admin),
        name,
        detail.isEmpty()
            ? QStringLiteral("gate=%1").arg(QString::fromLatin1(gate))
            : QStringLiteral("gate=%1 %2").arg(QString::fromLatin1(gate), detail),
        QString::fromLatin1(gate) == QStringLiteral("ok")
            ? QStringLiteral("ok")
            : QStringLiteral("rejected"));
}

} // namespace qwhmi::opcua

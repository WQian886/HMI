// ============================================================================
// 阶段 G · G3 · 变量写入闸(公共层)—— 实现
//
// ★ 闸的顺序【刻意】跟搬出来之前一致(ControlBase.cpp:writeToPlc):
//     1 变量存在 → 2 不是只读 → 3 有权限 → 4 类型能适配 → 5 可写 → 6 不超范围
//   为什么强调顺序:闸是【短路】的,先命中哪一道决定了给操作员看哪句话。
//   顺序变了 = 同一场景换了理由 = 现场排查时对不上以前的现象。
//   唯一一处【有意】的差别:派生量(闸 5)从原来的"落到 setValue 里被 Rejected"
//   提成独立一道 —— 拒绝的结果一模一样(都拒),只是理由从
//   「拒绝值 X(超出设定范围)」变成「派生量由表达式算出来,不能直接写」
//   (原来说法是错的:派生量压根不存写进去的值,跟"超范围"没关系)。
//
//   ★ 派生量这道闸放在【权限之后】而不是最前面:
//     保持"没权限就是没权限"优先 —— 跟搬出来之前的行为一致。
// ============================================================================

#include "plc/VariableWriteRequest.h"

#include "Variable.h"
#include "auth/Permission.h"
#include "util/ValueCoercion.h"

namespace qwhmi::plc {

const char* WriteOutcome::gateName(WriteGate g) {
    switch (g) {
    case WriteGate::Ok:           return "ok";
    case WriteGate::NoVariable:   return "no_variable";
    case WriteGate::ReadOnly:     return "read_only";
    case WriteGate::NotWritable:  return "not_writable";
    case WriteGate::NoPermission: return "no_permission";
    case WriteGate::TypeMismatch: return "type_mismatch";
    case WriteGate::OutOfRange:   return "out_of_range";
    }
    return "unknown";
}

WriteOutcome writeVariable(Variable* v, const QVariant& raw,
                            qwhmi::auth::Role role, bool checkRange) {
    WriteOutcome out;

    // 闸 1:变量存在
    if (!v) {
        out.gate = WriteGate::NoVariable;
        return out;
    }

    // 闸 2:只读变量(传感器数据)。跟权限闸并列,不合并 ——
    //   一个是「这台 PLC 不许写」,一个是「这个人没资格写」,拒绝理由不同。
    if (v->access() != Variable::Access::ReadWrite) {
        out.gate = WriteGate::ReadOnly;
        return out;
    }

    // 闸 3:权限。角色由调用方给 —— 控件给本机登录用户的角色,
    //   REST 给 Bearer token 所属用户的角色。公共层不猜调用方是谁。
    if (!qwhmi::auth::checkPermission(role, qwhmi::auth::Permission::WriteVariable)) {
        out.gate = WriteGate::NoPermission;
        return out;
    }

    // 闸 4:先按变量的 DataType 把值适配成精确类型,再交 Variable 校验。
    //   Variable::setValue 的类型匹配是严格 typeId 相等(Variable.cpp:32-42),
    //   不适配就等于这一闸永远在拦 —— 写回通道看着通着,实际什么都写不进去。
    const QVariant typed = qwhmi::util::coerceToDataType(raw, v->dataType());
    if (!typed.isValid()) {
        out.gate = WriteGate::TypeMismatch;
        return out;
    }
    // 适配过了 —— 把适配后的值带出去,让调用方写理由时用的是同一个值
    out.typedValue = typed;

    // 闸 5:派生量不可写。它的值是表达式算出来的,不是写进去的
    //   (Variable.cpp:78-83 会拒收 —— 以前这个拒绝混在"超范围"里,理由是错的)。
    if (v->isDerived()) {
        out.gate = WriteGate::NotWritable;
        return out;
    }

    // 闸 6:Variable 自己的范围校验。Rejected 时不碰本地 value_,
    //   保持跟 Variable 里的真值一致 —— 免得画面显示的值和 PLC 里的值对不上。
    if (v->setValue(typed, checkRange) == Variable::SetValueResult::Rejected) {
        out.gate = WriteGate::OutOfRange;
        return out;
    }

    // 全过:本地值已更新(Accepted / NoChange 都算过)。
    // ★ 关键一行:markDirty 才是真正让 WriteScheduler 动起来的开关
    //   (WriteScheduler.cpp 每帧扫 isDirty)。光 setValue 不写 PLC。
    //   值没变也可能 PLC 端被外部改过,写回去对齐 —— 所以 NoChange 也标。
    v->markDirty();

    return out;   // gate == Ok
}

} // namespace qwhmi::plc

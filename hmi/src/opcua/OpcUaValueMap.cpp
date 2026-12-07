// ============================================================================
// 阶段 G · G1 · OPC UA 值类型映射(实现)
//
// 见 OpcUaValueMap.h 的文件头(为什么单独成文件、为什么不做模糊转换)。
// ============================================================================

#include "opcua/OpcUaValueMap.h"

namespace qwhmi::opcua {

namespace {

// ★ 这个值是不是"数值/布尔"这一类的?
//
//   为什么不能直接用 QVariant::canConvert:
//   canConvert(QString → Float) 是【真的】为 true 的!
//   ⇒ toUaVariant 会把 "abc" 装成 Float 0.0 / 把 "12" 装成 Int32 12 ——
//   现场表现是"值莫名其妙变成 0",而且【没有任何报错】。
//   (这是 tst_OpcUaValueMap 的 rejectsWrongType 抓出来的真 bug。)
//
//   所以这里只认白名单:数值和布尔。其余(尤其是 QString)一律不认 ——
//   "来路不明的值"不猜,交给写闸去判。
bool isNumericSource(const QVariant& v)
{
    switch(v.userType()) {
    case QMetaType::Bool:
    case QMetaType::Short:
    case QMetaType::UShort:
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::Long:
    case QMetaType::ULong:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Float:
    case QMetaType::Double:
        return true;
    default:
        return false;
    }
}

// 取整数部分(带小数就截掉);非整数类型返回 false
bool toInt64(const QVariant& v, qint64* out)
{
    if(!out)
        return false;
    if(v.userType() == QMetaType::Float || v.userType() == QMetaType::Double) {
        const double d = v.toDouble();
        if(d > 9223372036854775807.0 || d < -9223372036854775808.0)
            return false;
        *out = static_cast<qint64>(d);
        return true;
    }
    *out = v.toLongLong();
    return true;
}

} // namespace

UaType uaTypeFor(Variable::DataType t)
{
    switch(t) {
    case Variable::DataType::Bool:   return UaType::Boolean;
    case Variable::DataType::Int16:  return UaType::Int16;
    case Variable::DataType::UInt16: return UaType::UInt16;
    case Variable::DataType::Int32:  return UaType::Int32;
    case Variable::DataType::Float:  return UaType::Float;
    }
    return UaType::Float;   // 兜底:enum 以后加了新值,不至于掉进未定义行为
}

const char* uaTypeName(UaType t)
{
    switch(t) {
    case UaType::Boolean: return "Boolean";
    case UaType::Int16:   return "Int16";
    case UaType::UInt16:  return "UInt16";
    case UaType::Int32:   return "Int32";
    case UaType::Float:   return "Float";
    case UaType::String:  return "String";
    }
    return "Unknown";
}

const UA_DataType* uaDataType(UaType t)
{
    return &UA_TYPES[static_cast<size_t>(t)];
}

// --------------------------------------------------------------- 写方向 ---

bool toUaVariant(const QVariant& value, UaType type, UA_Variant* out)
{
    if(!out)
        return false;

    UA_Variant_init(out);

    switch(type) {
    case UaType::Boolean: {
        // ★ 只接受数值/布尔:整数 1/0 也接受(现场很常见),
        //   但字符串 "true" 不接受 —— 那属于"来路不明的值",
        //   交给写闸去判,这里不做猜测。
        if(!isNumericSource(value))
            return false;
        bool b = false;
        if(value.userType() == QMetaType::Bool) {
            b = value.toBool();
        } else if(value.userType() == QMetaType::Float ||
                  value.userType() == QMetaType::Double) {
            b = (value.toDouble() != 0.0);
        } else {
            b = (value.toLongLong() != 0);
        }
        return UA_Variant_setScalarCopy(out, &b, uaDataType(UaType::Boolean))
               == UA_STATUSCODE_GOOD;
    }
    case UaType::Int16: {
        if(!isNumericSource(value))
            return false;
        qint64 raw = 0;
        if(!toInt64(value, &raw))
            return false;
        // ★ 越界即拒:截断就是回绕(70000 → 4464)。
        if(raw < -32768LL || raw > 32767LL)
            return false;
        qint16 v = static_cast<qint16>(raw);
        return UA_Variant_setScalarCopy(out, &v, uaDataType(UaType::Int16))
               == UA_STATUSCODE_GOOD;
    }
    case UaType::UInt16: {
        // ★ 负数不回绕:直接判掉。
        //   回绕(-1 → 65535)的现场表现是"我明明要停机,设备跑到了最高速" ——
        //   比报错危险得多。
        if(!isNumericSource(value))
            return false;
        qint64 raw = 0;
        if(!toInt64(value, &raw))
            return false;
        if(raw < 0LL)
            return false;
        if(raw > 65535LL)
            return false;
        quint16 v = static_cast<quint16>(raw);
        return UA_Variant_setScalarCopy(out, &v, uaDataType(UaType::UInt16))
               == UA_STATUSCODE_GOOD;
    }
    case UaType::Int32: {
        if(!isNumericSource(value))
            return false;
        qint64 raw = 0;
        if(!toInt64(value, &raw))
            return false;
        if(raw < -2147483648LL || raw > 2147483647LL)
            return false;
        qint32 v = static_cast<qint32>(raw);
        return UA_Variant_setScalarCopy(out, &v, uaDataType(UaType::Int32))
               == UA_STATUSCODE_GOOD;
    }
    case UaType::Float: {
        if(!isNumericSource(value))
            return false;
        float v = value.toFloat();
        return UA_Variant_setScalarCopy(out, &v, uaDataType(UaType::Float))
               == UA_STATUSCODE_GOOD;
    }
    case UaType::String: {
        QString s = value.toString();
        QByteArray utf8 = s.toUtf8();
        UA_String str = UA_STRING((char*)(utf8.constData()));
        // setScalarCopy 会把字符串内容也拷一份(UA_copy 对 String 是深拷贝)
        return UA_Variant_setScalarCopy(out, &str, uaDataType(UaType::String))
               == UA_STATUSCODE_GOOD;
    }
    }
    return false;
}

// --------------------------------------------------------------- 读方向 ---

bool fromUaVariant(const UA_Variant* v, QVariant* out)
{
    if(!v || !out)
        return false;
    if(!v->data || v->arrayLength != 0)
        return false;     // 本项目的点位都是标量;数组不猜

    const UA_DataType* t = v->type;
    if(!t)
        return false;

    if(t == &UA_TYPES[UA_TYPES_BOOLEAN]) {
        *out = QVariant(*static_cast<UA_Boolean*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_INT16]) {
        *out = QVariant(*static_cast<UA_Int16*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_UINT16]) {
        *out = QVariant(*static_cast<UA_UInt16*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_INT32]) {
        *out = QVariant(*static_cast<UA_Int32*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_FLOAT]) {
        *out = QVariant(*static_cast<UA_Float*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_DOUBLE]) {
        *out = QVariant(*static_cast<UA_Double*>(v->data));
        return true;
    }
    if(t == &UA_TYPES[UA_TYPES_STRING]) {
        const UA_String* s = static_cast<const UA_String*>(v->data);
        *out = QVariant(QString::fromUtf8(reinterpret_cast<const char*>(s->data),
                                           static_cast<int>(s->length)));
        return true;
    }
    return false;
}

bool uaToQVariant(const UA_Variant* v, Variable::DataType type, QVariant* out)
{
    if(!v || !out)
        return false;
    if(!v->data || v->arrayLength != 0)
        return false;

    const UA_DataType* t = v->type;
    if(!t)
        return false;

    // ===== 第一步:把 UA 的值取成一个通用数值 =====
    qint64 raw = 0;
    double  dbl = 0.0;

    if(t == &UA_TYPES[UA_TYPES_BOOLEAN]) {
        raw = (*static_cast<UA_Boolean*>(v->data)) ? 1 : 0;
        dbl = static_cast<double>(raw);
    } else if(t == &UA_TYPES[UA_TYPES_INT16]) {
        raw = *static_cast<UA_Int16*>(v->data);
        dbl = static_cast<double>(raw);
    } else if(t == &UA_TYPES[UA_TYPES_UINT16]) {
        raw = *static_cast<UA_UInt16*>(v->data);
        dbl = static_cast<double>(raw);
    } else if(t == &UA_TYPES[UA_TYPES_INT32]) {
        raw = *static_cast<UA_Int32*>(v->data);
        dbl = static_cast<double>(raw);
    } else if(t == &UA_TYPES[UA_TYPES_INT64]) {
        raw = *static_cast<UA_Int64*>(v->data);
        dbl = static_cast<double>(raw);
    } else if(t == &UA_TYPES[UA_TYPES_FLOAT]) {
        dbl = *static_cast<UA_Float*>(v->data);
        raw = static_cast<qint64>(dbl);
    } else if(t == &UA_TYPES[UA_TYPES_DOUBLE]) {
        dbl = *static_cast<UA_Double*>(v->data);
        raw = static_cast<qint64>(dbl);
    } else {
        // 字符串之类的类型:本项目的点位都是数值,不猜。
        return false;
    }

    // ===== 第二步:按【变量声明的类型】装箱 =====
    //
    // ★ 为什么必须装成【精确类型】,而不是统统装成 qint64/double:
    //   Variable::setValue 的类型匹配是【严格 typeId 相等】
    //   (Variable.cpp:32-42 —— Float 只认 QMetaType::Float)。
    //   装成 QVariant(double) 写进 Float 点位 = 直接被拒,
    //   而被拒的表现是"写进去没反应"(静默失败)。
    //   ⇒ 这里必须跟声明类型【一模一样】。
    //
    // ★ 装不进去的(超出声明类型的表示范围)一律拒:
    //   截断就是回绕 —— 65536 塞进 UInt16 变 0、
    //   70000 塞进 Int16 变 4464 —— 现场表现是"值莫名其妙变了"。
    //   拒掉它,客户端拿到 BadTypeMismatch,那是对的。
    switch(type) {
    case Variable::DataType::Bool:
        *out = QVariant(raw != 0);
        return true;

    case Variable::DataType::Int16:
        if(raw < -32768LL || raw > 32767LL)
            return false;
        *out = QVariant(static_cast<qint16>(raw));
        return true;

    case Variable::DataType::UInt16:
        if(raw < 0LL || raw > 65535LL)
            return false;
        *out = QVariant(static_cast<quint16>(raw));
        return true;

    case Variable::DataType::Int32:
        if(raw < -2147483648LL || raw > 2147483647LL)
            return false;
        *out = QVariant(static_cast<qint32>(raw));
        return true;

    case Variable::DataType::Float:
        *out = QVariant(static_cast<float>(dbl));
        return true;
    }
    return false;
}

} // namespace qwhmi::opcua

// ============================================================================
// 阶段 G · G1 · OPC UA 服务器(接线层 · 实现)
//
// 见 OpcUaServer.h 的文件头(为什么头文件里不 include open62541.h)。
//
// ★★ 这个文件里【没有一行】业务判断 ★★
//   读一个点位 → 调 TagBridge::readVariant
//   写一个点位 → 调 TagBridge::writeValue
//   判断(能不能写、类型对不对、超没超范围)全在桥那边。
//   ⇒ 主画面 hmi.cpp 与这里调的是【同一套判断】。
//
// ★★ 服务器跑在【主线程】★★
//   open62541 的事件循环默认【不带自己的线程】——
//   UA_Server_run_iterate() 在哪个线程调,网络收发和读/写回调就在哪个线程跑。
//   这里用 Qt 定时器(50 ms)在主线程调它 ⇒ 回调里碰 Variable / VariableManager
//   就是在主线程碰 —— 而它们【无锁】(见 src/plc/VariableWriteRequest.h 的说明)。
//   ★ 千万别改成"起个后台线程跑 run_iterate" —— 那会让 Variable 变成跨线程访问。
// ============================================================================

#include "opcua/OpcUaServer.h"

#include "open62541.h"

#include "Alarm.h"
#include "AlarmManager.h"
#include "Variable.h"
#include "VariableManager.h"
#include "opcua/OpcUaTagBridge.h"
#include "opcua/OpcUaValueMap.h"
#include "rest/AlarmDto.h"
#include "rest/TagDto.h"
#include "util/Paths.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QSet>

#include <cstring>

Q_LOGGING_CATEGORY(hmiOpcUa, "hmi.opcua")

// ★ open62541 合并版里的格式化函数(不在公开头里,但它是外部符号)。
//   UA 的日志格式串带 %N(NodeId)、%S(String)这类【私有格式符】,
//   标准 vsnprintf 不认 ⇒ 必须用它,否则日志里是一堆乱码。
extern "C" int mp_vsnprintf(char* s, size_t count, const char* format, va_list arg);

namespace qwhmi::opcua {

namespace {

// ===== 节点编号(写死 —— 客户端可以硬编码它们) =====
constexpr UA_UInt32 kRootId       = 1000;   // "QianWei HMI"   对象
constexpr UA_UInt32 kTagsFolderId = 1001;   // "Tags"          文件夹
constexpr UA_UInt32 kAlarmCountId = 2001;   // "AlarmCount"    变量(只读)
constexpr UA_UInt32 kGetAlarmsId  = 3001;   // "GetActiveAlarms" 方法
constexpr UA_UInt32 kGetTagsId    = 3002;   // "GetTags"        方法

// ===== 应用身份 =====
// ★ applicationUri 必须跟证书 SAN 里的 "URI:" 项【一模一样】——
//   不一致的话客户端握手直接失败(BadCertificateUriInvalid 0x80170000)。
//   这三处(服务端 applicationDescription / 证书 SAN / 客户端
//   clientDescription)必须是同一个值。
const char* const kAppUri       = "urn:qianwie:hmi";
const char* const kNamespaceUri = "urn:qianwie:hmi:opcua";
const char* const kProductUri   = "urn:qianwie:hmi:product";
const char* const kAppName      = "QianWei HMI";

// 定时器参数
constexpr int kIterateIntervalMs = 50;    // 服务器迭代周期
constexpr int kSyncEveryTicks    = 20;    // 每 20 次(≈1 秒)同步一次节点树

// 一个点位节点建好之后要记住的东西
struct TagNodeInfo {
    // UA_TYPES[] 的下标(OpcUaValueMap.h 里的 UaType 枚举值就是这些下标)
    int  typeIndex = 0;
    bool writable  = false;
};

// ===== 把 UA 的日志转到 Qt 的日志分类 =====

// UA 的构造函数(UA_STRING / UA_QUALIFIEDNAME / UA_LOCALIZEDTEXT)收 char*,
// 而 C++ 里的字符串字面量是 const char* ⇒ 这里统一过一道。
// ★ UA 只读不写这些指针(它把内容深拷贝进节点存储),所以去掉 const 是安全的。
inline char* uaLit(const char* s)
{
    return const_cast<char*>(s);
}

void uaLogToQt(void* context, UA_LogLevel level, UA_LogCategory category,
               const char* msg, va_list args)
{
    Q_UNUSED(context);
    char buf[2048];
    buf[0] = '\0';
    mp_vsnprintf(buf, sizeof(buf), msg, args);

    const char* cat = "server";
    switch(category) {
    case UA_LOGCATEGORY_NETWORK:        cat = "net";        break;
    case UA_LOGCATEGORY_SECURECHANNEL:  cat = "secchan";    break;
    case UA_LOGCATEGORY_SESSION:        cat = "session";    break;
    case UA_LOGCATEGORY_SERVER:         cat = "server";     break;
    case UA_LOGCATEGORY_CLIENT:         cat = "client";     break;
    case UA_LOGCATEGORY_APPLICATION:    cat = "app";        break;
    case UA_LOGCATEGORY_SECURITYPOLICY: cat = "security";   break;
    case UA_LOGCATEGORY_EVENTLOOP:      cat = "eventloop";  break;
    case UA_LOGCATEGORY_PUBSUB:         cat = "pubsub";     break;
    case UA_LOGCATEGORY_DISCOVERY:      cat = "discovery";  break;
    default:                            cat = "other";      break;
    }

    switch(level) {
    case UA_LOGLEVEL_TRACE:
    case UA_LOGLEVEL_DEBUG:
    case UA_LOGLEVEL_INFO:
        // ★ UA 的 INFO 很啰嗦(每来一个会话都打一行)⇒ 落到 DEBUG。
        //   本工程默认日志级别是 info ⇒ 这些行默认不落盘,
        //   需要排查时把级别调到 debug 就全有了。
        qCDebug(hmiOpcUa).noquote() << "[" << cat << "]" << buf;
        break;
    case UA_LOGLEVEL_WARNING:
        qCWarning(hmiOpcUa).noquote() << "[" << cat << "]" << buf;
        break;
    default:
        qCCritical(hmiOpcUa).noquote() << "[" << cat << "]" << buf;
        break;
    }
}

// ===== 节点 id ↔ 点位名 =====
QString tagNameFromNodeId(const UA_NodeId& id)
{
    if(id.identifierType != UA_NODEIDTYPE_STRING)
        return QString();
    const UA_String& s = id.identifier.string;
    if(!s.data || s.length == 0)
        return QString();
    return QString::fromUtf8(reinterpret_cast<const char*>(s.data),
                             static_cast<int>(s.length));
}

// ===== 造一个【零值】=====
//
// ★ 为什么需要它:建变量节点时必须先给它一个默认值。
//
//   框架在 AddNode 的过程中会【读一次】这个新节点的值
//   (useVariableTypeAttributes —— 用来判断"要不要从变量类型里抄默认值")。
//   那一刻如果读回调已经挂上了,回调就会被调;
//   而点位还没数据时,回调按设计回 BadWaitingForInitialData
//   ⇒ ★ 节点直接建不出来:
//      "AddNode (ns=2;s=Speed): Using attributes for from the variable type
//       failed with error code BadWaitingForInitialData"
//   ⇒ 所以顺序必须是:先用零值把节点建出来,再把读/写回调挂上去。
//
//   零值只是【占位】:回调挂上之后,客户端读到的永远是工程里的真实值
//   (还没数据时是 BadWaitingForInitialData,不是这个零)。
//
//   typeIndex = UA_TYPES[] 的下标(跟 UaType 的取值一致)。
UA_Variant zeroVariantFor(int typeIndex)
{
    UA_Variant v;
    UA_Variant_init(&v);
    switch(typeIndex) {
    case UA_TYPES_BOOLEAN: {
        UA_Boolean x = false;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_BOOLEAN]);
        break;
    }
    case UA_TYPES_INT16: {
        UA_Int16 x = 0;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_INT16]);
        break;
    }
    case UA_TYPES_UINT16: {
        UA_UInt16 x = 0;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_UINT16]);
        break;
    }
    case UA_TYPES_INT32: {
        UA_Int32 x = 0;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_INT32]);
        break;
    }
    case UA_TYPES_UINT32: {
        UA_UInt32 x = 0;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_UINT32]);
        break;
    }
    case UA_TYPES_FLOAT: {
        UA_Float x = 0;
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_FLOAT]);
        break;
    }
    case UA_TYPES_STRING: {
        UA_String x;
        UA_String_init(&x);
        UA_Variant_setScalarCopy(&v, &x, &UA_TYPES[UA_TYPES_STRING]);
        break;
    }
    default:
        break;
    }
    return v;
}

// ===== 文件读写(DER 证书/私钥) =====
bool writeByteStringToFile(const QString& path, const UA_ByteString& bs)
{
    QFile f(path);
    if(!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    if(bs.length == 0)
        return true;
    return f.write(reinterpret_cast<const char*>(bs.data),
                   static_cast<qint64>(bs.length)) == static_cast<qint64>(bs.length);
}

bool readByteStringFromFile(const QString& path, UA_ByteString* out)
{
    UA_ByteString_init(out);
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray data = f.readAll();
    if(data.isEmpty())
        return false;
    if(UA_ByteString_allocBuffer(out, static_cast<size_t>(data.size())) != UA_STATUSCODE_GOOD)
        return false;
    memcpy(out->data, data.constData(), static_cast<size_t>(data.size()));
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
// 上下文(头文件里只有前向声明 —— 定义在这里)
// ---------------------------------------------------------------------------
struct OpcUaContext {
    UA_Server*       server  = nullptr;
    UA_UInt16        nsIndex = 0;
    TagBridge        bridge;
    VariableManager* vars    = nullptr;
    AlarmManager*    alarms  = nullptr;
    QHash<QString, TagNodeInfo> tagNodes;

    // ★ logger 必须【比服务器活得久】——
    //   UA_ServerConfig 里存的是 logger 的【指针】,
    //   UA_Server_newWithConfig 只是把这个指针搬过去(浅拷贝)。
    //   ⇒ 它放在这里(而不是 OpcUaServer 的成员里)最稳:
    //     析构时先 UA_Server_delete(server) 再 delete ctx_。
    UA_Logger        logger;
};

namespace {

// ===== 读回调(点位) =====
UA_StatusCode readTagCallback(UA_Server* server, const UA_NodeId* sessionId,
                               void* sessionContext, const UA_NodeId* nodeId,
                               void* nodeContext, UA_Boolean includeSourceTimeStamp,
                               const UA_NumericRange* range, UA_DataValue* value)
{
    Q_UNUSED(server);
    Q_UNUSED(sessionId);
    Q_UNUSED(sessionContext);
    Q_UNUSED(range);

    OpcUaContext* ctx = static_cast<OpcUaContext*>(nodeContext);
    if(!ctx || !ctx->bridge.variables())
        return UA_STATUSCODE_BADINTERNALERROR;

    const QString name = tagNameFromNodeId(*nodeId);
    if(name.isEmpty())
        return UA_STATUSCODE_BADNODEIDUNKNOWN;

    UA_Variant v;
    UA_StatusCode st = UA_STATUSCODE_GOOD;
    if(!ctx->bridge.readVariant(name, &v, &st)) {
        // ★ 失败时把状态码原样带回 —— 客户端看到的是
        //   "这个点位还没有值"(BadWaitingForInitialData)
        //   还是 "这个点位没了"(BadNodeIdUnknown),
        //   而不是笼统的 BadInternalError。
        value->hasValue = false;
        return st;
    }

    value->hasValue = true;
    value->value = v;              // 所有权转移给框架(它会负责清)
    if(includeSourceTimeStamp) {
        value->hasSourceTimestamp = true;
        value->sourceTimestamp = UA_DateTime_now();
    }
    return UA_STATUSCODE_GOOD;
}

// ===== 写回调(点位) =====
UA_StatusCode writeTagCallback(UA_Server* server, const UA_NodeId* sessionId,
                                void* sessionContext, const UA_NodeId* nodeId,
                                void* nodeContext, const UA_NumericRange* range,
                                const UA_DataValue* value)
{
    Q_UNUSED(server);
    Q_UNUSED(sessionId);
    Q_UNUSED(sessionContext);
    Q_UNUSED(range);

    OpcUaContext* ctx = static_cast<OpcUaContext*>(nodeContext);
    if(!ctx || !ctx->bridge.variables() || !ctx->vars)
        return UA_STATUSCODE_BADINTERNALERROR;

    const QString name = tagNameFromNodeId(*nodeId);
    if(name.isEmpty())
        return UA_STATUSCODE_BADNODEIDUNKNOWN;

    if(!value || !value->hasValue)
        return UA_STATUSCODE_BADTYPEMISMATCH;

    // ★ 按【变量声明的类型】解读客户端送来的值。
    //   越界/类型不合不在这里判 —— 那是写闸的活(见 src/plc/VariableWriteRequest.h)。
    Variable* v = ctx->vars->findVariable(name);
    if(!v)
        return UA_STATUSCODE_BADNODEIDUNKNOWN;

    QVariant qv;
    if(!uaToQVariant(&value->value, v->dataType(), &qv))
        return UA_STATUSCODE_BADTYPEMISMATCH;

    UA_StatusCode st = UA_STATUSCODE_GOOD;
    if(!ctx->bridge.writeValue(name, qv, &st))
        return st;
    return UA_STATUSCODE_GOOD;
}

// ===== 读回调(AlarmCount) =====
UA_StatusCode readAlarmCountCallback(UA_Server* server, const UA_NodeId* sessionId,
                                      void* sessionContext, const UA_NodeId* nodeId,
                                      void* nodeContext, UA_Boolean includeSourceTimeStamp,
                                      const UA_NumericRange* range, UA_DataValue* value)
{
    Q_UNUSED(server);
    Q_UNUSED(sessionId);
    Q_UNUSED(sessionContext);
    Q_UNUSED(nodeId);
    Q_UNUSED(range);

    OpcUaContext* ctx = static_cast<OpcUaContext*>(nodeContext);
    if(!ctx || !ctx->alarms)
        return UA_STATUSCODE_BADINTERNALERROR;

    UA_UInt32 count = static_cast<UA_UInt32>(ctx->alarms->count());
    value->hasValue = true;
    if(UA_Variant_setScalarCopy(&value->value, &count,
                                &UA_TYPES[UA_TYPES_UINT32]) != UA_STATUSCODE_GOOD) {
        value->hasValue = false;
        return UA_STATUSCODE_BADOUTOFMEMORY;
    }
    if(includeSourceTimeStamp) {
        value->hasSourceTimestamp = true;
        value->sourceTimestamp = UA_DateTime_now();
    }
    return UA_STATUSCODE_GOOD;
}

// ===== 方法回调 =====
void setStringOutput(UA_Variant* out, const QByteArray& utf8)
{
    UA_String s = UA_STRING((char*)utf8.constData());
    UA_Variant_setScalarCopy(out, &s, &UA_TYPES[UA_TYPES_STRING]);
}

UA_StatusCode methodGetActiveAlarms(UA_Server* server, const UA_NodeId* sessionId,
                                     void* sessionContext, const UA_NodeId* methodId,
                                     void* methodContext, const UA_NodeId* objectId,
                                     void* objectContext, size_t inputSize,
                                     const UA_Variant* input, size_t outputSize,
                                     UA_Variant* output)
{
    Q_UNUSED(server);
    Q_UNUSED(sessionId);
    Q_UNUSED(sessionContext);
    Q_UNUSED(methodId);
    Q_UNUSED(objectId);
    Q_UNUSED(objectContext);
    Q_UNUSED(inputSize);
    Q_UNUSED(input);

    OpcUaContext* ctx = static_cast<OpcUaContext*>(methodContext);
    if(!ctx || !ctx->alarms)
        return UA_STATUSCODE_BADINTERNALERROR;
    if(outputSize < 2)
        return UA_STATUSCODE_BADINVALIDARGUMENT;

    const QList<Alarm> alarms = ctx->alarms->activeAlarms();

    QJsonArray arr;
    for(const Alarm& a : alarms)
        arr.append(qwhmi::rest::alarmToJson(a));

    UA_UInt32 count = static_cast<UA_UInt32>(alarms.size());
    UA_Variant_setScalarCopy(&output[0], &count, &UA_TYPES[UA_TYPES_UINT32]);
    setStringOutput(&output[1], QJsonDocument(arr).toJson(QJsonDocument::Compact));
    return UA_STATUSCODE_GOOD;
}

UA_StatusCode methodGetTags(UA_Server* server, const UA_NodeId* sessionId,
                             void* sessionContext, const UA_NodeId* methodId,
                             void* methodContext, const UA_NodeId* objectId,
                             void* objectContext, size_t inputSize,
                             const UA_Variant* input, size_t outputSize,
                             UA_Variant* output)
{
    Q_UNUSED(server);
    Q_UNUSED(sessionId);
    Q_UNUSED(sessionContext);
    Q_UNUSED(methodId);
    Q_UNUSED(objectId);
    Q_UNUSED(objectContext);
    Q_UNUSED(inputSize);
    Q_UNUSED(input);

    OpcUaContext* ctx = static_cast<OpcUaContext*>(methodContext);
    if(!ctx || !ctx->vars)
        return UA_STATUSCODE_BADINTERNALERROR;
    if(outputSize < 2)
        return UA_STATUSCODE_BADINVALIDARGUMENT;

    const QList<Variable*> vars = ctx->vars->allVariables();

    QJsonArray arr;
    for(const Variable* v : vars)
        arr.append(qwhmi::rest::tagToJson(*v));

    UA_UInt32 count = static_cast<UA_UInt32>(vars.size());
    UA_Variant_setScalarCopy(&output[0], &count, &UA_TYPES[UA_TYPES_UINT32]);
    setStringOutput(&output[1], QJsonDocument(arr).toJson(QJsonDocument::Compact));
    return UA_STATUSCODE_GOOD;
}

// ===== 自签证书 =====
UA_StatusCode createSelfSignedCertificate(const QString& dir,
                                           UA_ByteString* outCert,
                                           UA_ByteString* outKey)
{
    UA_ByteString_init(outCert);
    UA_ByteString_init(outKey);

    // ★ 必须是 RSA —— 安全策略 Aes256_Sha256_RsaPss / Basic256Sha256 要 RSA 密钥。
    //   用 EC 证书的话,客户端一连安全端点就是访问违例(0xC0000005)。
    QByteArray keyType = "RSA";
    UA_String keyTypeStr = UA_STRING(keyType.data());
    UA_UInt16 keyBits = 2048;
    UA_UInt16 expiresDays = 365;

    UA_KeyValueMap* params = UA_KeyValueMap_new();
    if(!params)
        return UA_STATUSCODE_BADOUTOFMEMORY;
    UA_KeyValueMap_setScalar(params, UA_QUALIFIEDNAME(0, uaLit("key-type")),
                              &keyTypeStr, &UA_TYPES[UA_TYPES_STRING]);
    UA_KeyValueMap_setScalar(params, UA_QUALIFIEDNAME(0, uaLit("key-size-bits")),
                              &keyBits, &UA_TYPES[UA_TYPES_UINT16]);
    UA_KeyValueMap_setScalar(params, UA_QUALIFIEDNAME(0, uaLit("expires-in-days")),
                              &expiresDays, &UA_TYPES[UA_TYPES_UINT16]);

    // SAN:URI 必须跟 applicationUri 一致(见文件头那段)
    QByteArray sanUri = QStringLiteral("URI:%1").arg(QString::fromLatin1(kAppUri)).toUtf8();
    QByteArray sanDns = QByteArrayLiteral("DNS:localhost");
    UA_String san[2];
    san[0] = UA_STRING(sanDns.data());
    san[1] = UA_STRING(sanUri.data());

    QByteArray subject = QByteArrayLiteral("CN=QianWei-HMI-OPCUA");
    UA_String subjectStr = UA_STRING(subject.data());

    UA_StatusCode rc = UA_CreateCertificate(UA_Log_Stdout, &subjectStr, 1,
                                             san, 2, UA_CERTIFICATEFORMAT_DER,
                                             params, outKey, outCert);
    UA_KeyValueMap_delete(params);
    if(rc != UA_STATUSCODE_GOOD)
        return rc;

    // 落盘 —— 证书要跨重启保持不变,不然客户端每次都要重新信任
    if(!QDir().mkpath(dir)) {
        UA_ByteString_clear(outCert);
        UA_ByteString_clear(outKey);
        return UA_STATUSCODE_BADINTERNALERROR;
    }
    const QString certPath = QDir(dir).filePath(QStringLiteral("server-cert.der"));
    const QString keyPath  = QDir(dir).filePath(QStringLiteral("server-key.der"));
    if(!writeByteStringToFile(certPath, *outCert) ||
       !writeByteStringToFile(keyPath, *outKey)) {
        qCWarning(hmiOpcUa) << "证书落盘失败(下次启动会重新生成):" << certPath;
    }
    return UA_STATUSCODE_GOOD;
}

// 读盘上的证书;没有就现生成
UA_StatusCode loadOrCreateCertificate(const QString& dir,
                                       UA_ByteString* outCert,
                                       UA_ByteString* outKey)
{
    const QString certPath = QDir(dir).filePath(QStringLiteral("server-cert.der"));
    const QString keyPath  = QDir(dir).filePath(QStringLiteral("server-key.der"));

    if(readByteStringFromFile(certPath, outCert) &&
       readByteStringFromFile(keyPath, outKey)) {
        return UA_STATUSCODE_GOOD;
    }
    UA_ByteString_clear(outCert);
    UA_ByteString_clear(outKey);
    return createSelfSignedCertificate(dir, outCert, outKey);
}

} // namespace

// ---------------------------------------------------------------------------
// OpcUaServer
// ---------------------------------------------------------------------------

OpcUaServer::OpcUaServer(VariableManager* vars, AlarmManager* alarms,
                         QObject* parent)
    : QObject(parent)
{
    ctx_ = new OpcUaContext();
    ctx_->vars = vars;
    ctx_->alarms = alarms;
    ctx_->bridge.setVariables(vars);

    // 自定义 logger:把 UA 的日志转到 Qt 的日志分类 "hmi.opcua"。
    //   ★ 不用默认的 UA_Log_Stdout —— 它往 stdout 写,
    //     而本工程是 WIN32 子系统的 GUI 程序,stdout 没人看得见。
    ctx_->logger.log    = uaLogToQt;
    ctx_->logger.context = ctx_;
    ctx_->logger.clear  = nullptr;

    connect(&timer_, &QTimer::timeout, this, [this]() { iterate(); });
}

OpcUaServer::~OpcUaServer()
{
    stop();
    delete ctx_;
    ctx_ = nullptr;
}

OpcUaServer::Config OpcUaServer::configFromEnvironment()
{
    Config cfg;

    const QByteArray addr = qgetenv("HMI_OPCUA_ADDRESS");
    if(!addr.isEmpty())
        cfg.address = QString::fromLocal8Bit(addr);

    bool ok = false;
    const int port = qEnvironmentVariableIntValue("HMI_OPCUA_PORT", &ok);
    if(ok) {
        if(port == 0) {
            // ★ 端口 0 = "不起服务"(跟 REST 的 HMI_REST_PORT=0 一个意思)。
            //   TCP 语义里端口 0 是"让系统随便挑一个",但这个环境变量是给
            //   现场用的 ⇒ 选部署语义。测试要随机端口直接调 start(Config{port=0})。
            cfg.enabled = false;
        } else if(port > 0 && port <= 65535) {
            cfg.port = static_cast<quint16>(port);
        }
    }

    const QByteArray enabled = qgetenv("HMI_OPCUA_ENABLED");
    if(!enabled.isEmpty()) {
        const QString v = QString::fromLatin1(enabled).trimmed().toLower();
        cfg.enabled = !(v == "0" || v == "false" || v == "no" || v == "off");
    }

    const QByteArray secure = qgetenv("HMI_OPCUA_SECURE");
    if(!secure.isEmpty()) {
        const QString v = QString::fromLatin1(secure).trimmed().toLower();
        cfg.secure = (v == "1" || v == "true" || v == "yes" || v == "on");
    }

    const QByteArray certDir = qgetenv("HMI_OPCUA_CERT_DIR");
    if(!certDir.isEmpty())
        cfg.certDir = QString::fromLocal8Bit(certDir);

    return cfg;
}

bool OpcUaServer::start(const Config& cfg, QString* error)
{
    auto fail = [error](const QString& msg) {
        if(error)
            *error = msg;
        return false;
    };

    if(ctx_->server)
        return true;   // 已经在跑

    if(!cfg.enabled) {
        // ★ 环境变量把它关掉了(或者端口=0)⇒ 不起服务,也不算失败。
        //   现场关 OPC UA 的时候,不该在日志里留一条"启动失败"。
        cfgAddress_ = cfg.address;
        port_ = 0;
        return true;
    }

    UA_ServerConfig config;
    memset(&config, 0, sizeof(config));

    // 日志:转到 Qt 的日志分类(默认的 stdout logger 在 GUI 程序里没人看得见)
    config.logging = &ctx_->logger;

    UA_StatusCode rc = UA_STATUSCODE_GOOD;
    UA_ByteString cert = UA_BYTESTRING_NULL;
    UA_ByteString key  = UA_BYTESTRING_NULL;

    if(cfg.secure) {
        // ===== 安全模式:Sign / SignAndEncrypt =====
        const QString certDir = cfg.certDir.isEmpty()
            ? QDir(qwhmi::util::appDataDir()).filePath(QStringLiteral("opcua"))
            : cfg.certDir;

        rc = loadOrCreateCertificate(certDir, &cert, &key);
        if(rc != UA_STATUSCODE_GOOD) {
            UA_ByteString_clear(&cert);
            UA_ByteString_clear(&key);
            return fail(QStringLiteral("证书准备失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
        }

        rc = UA_ServerConfig_setBasics_withPort(&config, cfg.port);
        if(rc != UA_STATUSCODE_GOOD)
            return fail(QStringLiteral("服务器基础配置失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));

        rc = UA_ServerConfig_addAllSecurityPolicies(&config, &cert, &key);
        if(rc != UA_STATUSCODE_GOOD) {
            UA_ByteString_clear(&cert);
            UA_ByteString_clear(&key);
            return fail(QStringLiteral("安全策略装配失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
        }
        rc = UA_ServerConfig_addAllEndpoints(&config);
        if(rc != UA_STATUSCODE_GOOD) {
            UA_ByteString_clear(&cert);
            UA_ByteString_clear(&key);
            return fail(QStringLiteral("端点装配失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
        }
        // ★ 必须装访问控制 —— 不装的话启动就失败:
        //   "The server has no userIdentificationPolicies defined"(0x80020000)
        rc = UA_AccessControl_default(&config, true, nullptr, 0, nullptr);
        if(rc != UA_STATUSCODE_GOOD) {
            UA_ByteString_clear(&cert);
            UA_ByteString_clear(&key);
            return fail(QStringLiteral("访问控制装配失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
        }
    } else {
        // ===== 明文模式:只有 SecurityPolicy#None =====
        rc = UA_ServerConfig_setMinimal(&config, cfg.port, nullptr);
        if(rc != UA_STATUSCODE_GOOD)
            return fail(QStringLiteral("服务器基础配置失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
    }

    UA_ByteString_clear(&cert);
    UA_ByteString_clear(&key);

    // ===== 绑定地址 =====
    // ★ 必须【在】setBasics 之后改 —— setBasics 会把 serverUrls 覆盖成
    //   "opc.tcp://:<port>"(监听所有网卡)。
    //   要只听回环(默认),必须在这里换掉。
    {
        const QByteArray url = QStringLiteral("opc.tcp://%1:%2")
                                   .arg(cfg.address)
                                   .arg(cfg.port)
                                   .toUtf8();
        UA_String one = UA_STRING_ALLOC(url.constData());
        UA_Array_delete(config.serverUrls, config.serverUrlsSize,
                        &UA_TYPES[UA_TYPES_STRING]);
        config.serverUrls = nullptr;
        config.serverUrlsSize = 0;
        rc = UA_Array_copy(&one, 1, (void**)&config.serverUrls,
                           &UA_TYPES[UA_TYPES_STRING]);
        UA_String_clear(&one);
        if(rc != UA_STATUSCODE_GOOD)
            return fail(QStringLiteral("监听地址设置失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
        // ★★★ 必须自己把 size 也填上 ★★★
        //   UA_Array_copy 只管【指针】,不管【长度】—— 框架自己的
        //   setDefaultConfig 也是 "UA_Array_copy(...) 之后紧跟一句
        //   conf->serverUrlsSize = serverUrlsSize"。
        //   漏掉这一句的后果(踩过):
        //     指针是对的、长度是 0 ⇒ UA_BinaryProtocolManager_start 以为
        //     "没配监听地址" ⇒ 打印 "No Server URL configured" 并改听 4840
        //     ⇒ 客户端连配置里的那个随机端口 = 连接被拒(0x80AC0000)。
        //   现场表现是"服务器日志说启动了,但客户端就是连不上"。
        config.serverUrlsSize = 1;
    }

    // ===== 应用身份 =====
    UA_ApplicationDescription_clear(&config.applicationDescription);
    config.applicationDescription.applicationUri = UA_STRING_ALLOC(kAppUri);
    config.applicationDescription.productUri = UA_STRING_ALLOC(kProductUri);
    config.applicationDescription.applicationName =
        UA_LOCALIZEDTEXT_ALLOC("en", kAppName);
    config.applicationDescription.applicationType = UA_APPLICATIONTYPE_SERVER;

    // ★ 名字空间:标签节点都挂在自己的名字空间下(ns>=2)
    ctx_->nsIndex = 0;

    // ===== 建服务器 =====
    //   ★ UA_Server_newWithConfig 之后 config 被【清空】(所有权转给 server),
    //     所以这之后不能再碰 config,也不能再 UA_ServerConfig_clear 它。
    ctx_->server = UA_Server_newWithConfig(&config);
    if(!ctx_->server)
        return fail(QStringLiteral("服务器创建失败"));

    ctx_->nsIndex = UA_Server_addNamespace(ctx_->server, kNamespaceUri);

    // ===== 节点树 =====
    buildNodeTree();

    // ===== 起服务 =====
    // ★ UA_Server_run_startup 必须调 —— 不调的话服务器【不监听端口】,
    //   客户端连上来是 TCP 10061(连接被拒绝)。
    rc = UA_Server_run_startup(ctx_->server);
    if(rc != UA_STATUSCODE_GOOD) {
        UA_Server_delete(ctx_->server);
        ctx_->server = nullptr;
        return fail(QStringLiteral("服务器启动失败(%1)").arg(QString::fromLatin1(UA_StatusCode_name(rc))));
    }

    port_ = cfg.port;
    cfgAddress_ = cfg.address;
    timer_.start(kIterateIntervalMs);

    qCInfo(hmiOpcUa) << "OPC UA 服务器已启动:" << endpointUrl()
                     << "| 安全模式:" << (cfg.secure ? "Sign/SignAndEncrypt" : "None")
                     << "| 已暴露点位:" << ctx_->tagNodes.size();
    return true;
}

void OpcUaServer::stop()
{
    timer_.stop();
    if(ctx_->server) {
        UA_Server_run_shutdown(ctx_->server);
        UA_Server_delete(ctx_->server);
        ctx_->server = nullptr;
        qCInfo(hmiOpcUa) << "OPC UA 服务器已停止";
    }
    ctx_->tagNodes.clear();
    port_ = 0;
}

QString OpcUaServer::endpointUrl() const
{
    return QStringLiteral("opc.tcp://%1:%2").arg(cfgAddress_).arg(port_);
}

bool OpcUaServer::isRunning() const
{
    return ctx_ && ctx_->server != nullptr;
}

QStringList OpcUaServer::exposedTagNames() const
{
    if(!ctx_)
        return QStringList();
    QStringList names = ctx_->tagNodes.keys();
    names.sort();
    return names;
}

int OpcUaServer::tagNodeCount() const
{
    return ctx_ ? static_cast<int>(ctx_->tagNodes.size()) : 0;
}

void OpcUaServer::iterate()
{
    if(!ctx_ || !ctx_->server)
        return;

    // ★ 事件循环没有自己的线程 ⇒ 在哪个线程调,网络收发和读/写回调就在哪个线程。
    //   这里在主线程调 ⇒ 回调里碰 Variable 是安全的。
    UA_Server_run_iterate(ctx_->server, false);

    if(++tick_ % kSyncEveryTicks == 0)
        syncTagNodes();
}

void OpcUaServer::syncTagNodes()
{
    if(!ctx_ || !ctx_->server || !ctx_->vars)
        return;

    const QList<Variable*> vars = ctx_->vars->allVariables();

    // ① 工程里已经没有的点位 → 把节点删掉
    //   (否则客户端会看到一个"幽灵点位",读它得到 BadNodeIdUnknown)
    const QStringList known = ctx_->tagNodes.keys();
    for(const QString& name : known) {
        bool stillThere = false;
        for(const Variable* v : vars) {
            if(v && v->name() == name) {
                stillThere = true;
                break;
            }
        }
        if(!stillThere)
            removeTagNode(name);
    }

    // ② 新点位 → 建节点;类型/可写性变了 → 重建节点
    for(const Variable* v : vars) {
        if(!v)
            continue;
        const QString& name = v->name();
        if(name.isEmpty())
            continue;

        const UaType type = uaTypeFor(v->dataType());
        const int typeIndex = static_cast<int>(type);
        const bool writable = (v->access() == Variable::Access::ReadWrite);

        auto it = ctx_->tagNodes.constFind(name);
        if(it != ctx_->tagNodes.constEnd()) {
            if(it->typeIndex == typeIndex && it->writable == writable)
                continue;   // 没变,不用动
            // 变了 ⇒ 节点的 dataType / accessLevel 跟变量对不上了 ⇒ 重建
            removeTagNode(name);
        }
        addTagNode(name, typeIndex, writable);
    }
}

void OpcUaServer::addTagNode(const QString& name, int typeIndex, bool writable)
{
    if(!ctx_ || !ctx_->server)
        return;

    const UA_UInt16 ns = ctx_->nsIndex;
    QByteArray nameUtf8 = name.toUtf8();

    UA_NodeId nodeId = UA_NODEID_STRING(ns, nameUtf8.data());
    UA_QualifiedName browseName = UA_QUALIFIEDNAME(ns, nameUtf8.data());

    UA_VariableAttributes attr;
    UA_VariableAttributes_init(&attr);
    attr.displayName = UA_LOCALIZEDTEXT((char*)"en", nameUtf8.data());
    attr.dataType = uaDataType(static_cast<UaType>(typeIndex))->typeId;
    // ★★ accessLevel 里【必须】带 TIMESTAMPWRITE 位(2026-11-16 G-39 修)★★
    //
    //   真实客户端(UaExpert / asyncua / .NET / Python 各家栈)在写的时候
    //   **都会带上源时间戳**(SourceTimestamp = now)。
    //   而 open62541 在【框架层】会判(不是我们的回调):
    //       客户端带了非零 SourceTimestamp
    //       且节点的 AccessLevel 没有 TIMESTAMPWRITE 位
    //       ⇒ BadWriteNotSupported("The server does not support writing
    //         the combination of value, status and timestamps provided")
    //   ⇒ 不带这个位 = 【所有真实客户端的写一律被拒】,
    //     连"写进去的值对不对"都轮不到谈。
    //
    //   ★ 为什么本仓库原来的判据看不见这一条 ★
    //     tst_OpcUaServer 用的是 open62541 的客户端(UA_Client_writeValueAttribute),
    //     它【不带源时间戳】⇒ 框架那一条判据根本不触发 ⇒ 测试全绿。
    //     而 UaExpert 这台机器上没装 ⇒ 这条路一直没人走过。
    //     ⇒ 是 2026-11-16 用【另一个实现】(asyncua)当客户端才发现的
    //       (见 scripts/opcua_indep_check.py)。
    //
    //   ★ 为什么是【允许并忽略】,而不是"拒掉带时间戳的写" ★
    //     值的来源是 PLC / Variable,不是客户端 ——
    //     时间戳由服务器说了算(读的时候也是服务器给的时间戳)。
    //     声明"可以写时间戳"却不采用它,是 OPC UA 里常见的做法:
    //     客户端要一个能带时间戳的写通道,服务器保留时间戳的最终解释权。
    //     而"拒掉"只会有一个后果:真实客户端全都写不进去。
    //
    //   只读点位【不带】这个位是对的:它的 accessLevel 连 WRITE 都没有,
    //   框架会先回 BadNotWritable(顺序在时间戳那条判据之前),
    //   语义正好是"这个点位不能写"。
    attr.accessLevel = writable
        ? static_cast<UA_Byte>(UA_ACCESSLEVELMASK_READ
                                | UA_ACCESSLEVELMASK_WRITE
                                | UA_ACCESSLEVELMASK_TIMESTAMPWRITE)
        : static_cast<UA_Byte>(UA_ACCESSLEVELMASK_READ);
    attr.valueRank = UA_VALUERANK_SCALAR;
    // ★ 必须给一个默认值 —— 见 zeroVariantFor() 的注释:
    //   不给的话,AddNode 会去调读回调,而回调这时回 BadWaitingForInitialData
    //   ⇒ 节点建不出来。
    attr.value = zeroVariantFor(typeIndex);

    // 第一步:把节点建出来(不带回调)
    UA_StatusCode rc = UA_Server_addVariableNode(
        ctx_->server, nodeId,
        UA_NODEID_NUMERIC(ns, kTagsFolderId),
        UA_NODEID_NUMERIC(0, UA_NS0ID_HASCOMPONENT),
        browseName,
        UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
        attr, ctx_, nullptr);

    // 我自己这份默认值:AddNode 已经深拷贝了一份进节点 ⇒ 这份可以放掉
    UA_Variant_clear(&attr.value);

    if(rc != UA_STATUSCODE_GOOD) {
        qCWarning(hmiOpcUa) << "点位节点建失败:" << name
                            << "(" << UA_StatusCode_name(rc) << ")";
        return;
    }

    // 第二步:挂上读/写回调
    UA_CallbackValueSource evs;
    memset(&evs, 0, sizeof(evs));
    evs.read = readTagCallback;
    // ★ 只读点位【不装】写回调 —— 框架会回 BadWriteNotSupported,
    //   加上 accessLevel 只有 Read,客户端在属性层就能看出这个点位不能写。
    evs.write = writable ? writeTagCallback : nullptr;

    rc = UA_Server_setVariableNode_callbackValueSource(ctx_->server, nodeId, evs);
    if(rc != UA_STATUSCODE_GOOD) {
        qCWarning(hmiOpcUa) << "点位回调挂不上:" << name
                            << "(" << UA_StatusCode_name(rc) << ")";
        return;
    }

    TagNodeInfo info;
    info.typeIndex = typeIndex;
    info.writable = writable;
    ctx_->tagNodes.insert(name, info);
}

void OpcUaServer::removeTagNode(const QString& name)
{
    if(!ctx_ || !ctx_->server)
        return;
    QByteArray nameUtf8 = name.toUtf8();
    UA_NodeId nodeId = UA_NODEID_STRING(ctx_->nsIndex, nameUtf8.data());
    UA_Server_deleteNode(ctx_->server, nodeId, true);
    ctx_->tagNodes.remove(name);
}

void OpcUaServer::buildNodeTree()
{
    if(!ctx_ || !ctx_->server)
        return;
    const UA_UInt16 ns = ctx_->nsIndex;

    // ===== "QianWei HMI" 对象 =====
    {
        UA_ObjectAttributes attr;
        UA_ObjectAttributes_init(&attr);
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en", (char*)"QianWei HMI");
        UA_Server_addObjectNode(ctx_->server,
                                UA_NODEID_NUMERIC(ns, kRootId),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
                                UA_QUALIFIEDNAME(ns, (char*)"QianWei HMI"),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_BASEOBJECTTYPE),
                                attr, ctx_, nullptr);
    }

    // ===== "Tags" 文件夹 =====
    {
        UA_ObjectAttributes attr;
        UA_ObjectAttributes_init(&attr);
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en", (char*)"Tags");
        UA_Server_addObjectNode(ctx_->server,
                                UA_NODEID_NUMERIC(ns, kTagsFolderId),
                                UA_NODEID_NUMERIC(ns, kRootId),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
                                UA_QUALIFIEDNAME(ns, (char*)"Tags"),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_FOLDERTYPE),
                                attr, ctx_, nullptr);
    }

    // ===== "AlarmCount"(只读 UInt32) =====
    {
        UA_VariableAttributes attr;
        UA_VariableAttributes_init(&attr);
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en", (char*)"AlarmCount");
        attr.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
        attr.accessLevel = UA_ACCESSLEVELMASK_READ;
        attr.valueRank = UA_VALUERANK_SCALAR;
        // ★ 默认值 —— 见 zeroVariantFor() 的注释(不给就建不出节点)
        attr.value = zeroVariantFor(UA_TYPES_UINT32);

        const UA_NodeId nodeId = UA_NODEID_NUMERIC(ns, kAlarmCountId);
        UA_StatusCode rc = UA_Server_addVariableNode(
            ctx_->server, nodeId,
            UA_NODEID_NUMERIC(ns, kRootId),
            UA_NODEID_NUMERIC(0, UA_NS0ID_HASCOMPONENT),
            UA_QUALIFIEDNAME(ns, (char*)"AlarmCount"),
            UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
            attr, ctx_, nullptr);

        UA_Variant_clear(&attr.value);

        if(rc != UA_STATUSCODE_GOOD) {
            qCWarning(hmiOpcUa) << "AlarmCount 节点建失败:"
                                << UA_StatusCode_name(rc);
        } else {
            UA_CallbackValueSource evs;
            memset(&evs, 0, sizeof(evs));
            evs.read = readAlarmCountCallback;
            evs.write = nullptr;
            rc = UA_Server_setVariableNode_callbackValueSource(ctx_->server, nodeId, evs);
            if(rc != UA_STATUSCODE_GOOD)
                qCWarning(hmiOpcUa) << "AlarmCount 回调挂不上:" << UA_StatusCode_name(rc);
        }
    }

    // ===== 方法 "GetActiveAlarms" =====
    {
        UA_Argument out[2];
        UA_Argument_init(&out[0]);
        out[0].name = UA_STRING((char*)"count");
        out[0].dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
        out[0].valueRank = UA_VALUERANK_SCALAR;
        out[0].description = UA_LOCALIZEDTEXT((char*)"en", (char*)"number of active alarms");

        UA_Argument_init(&out[1]);
        out[1].name = UA_STRING((char*)"alarms");
        out[1].dataType = UA_TYPES[UA_TYPES_STRING].typeId;
        out[1].valueRank = UA_VALUERANK_SCALAR;
        out[1].description = UA_LOCALIZEDTEXT((char*)"en", (char*)"active alarms as JSON array");

        UA_MethodAttributes attr;
        UA_MethodAttributes_init(&attr);
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en", (char*)"GetActiveAlarms");
        attr.executable = true;
        attr.userExecutable = true;

        UA_Server_addMethodNode(ctx_->server,
                                UA_NODEID_NUMERIC(ns, kGetAlarmsId),
                                UA_NODEID_NUMERIC(ns, kRootId),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_HASCOMPONENT),
                                UA_QUALIFIEDNAME(ns, (char*)"GetActiveAlarms"),
                                attr, methodGetActiveAlarms,
                                0, nullptr,
                                2, out,
                                ctx_, nullptr);
    }

    // ===== 方法 "GetTags" =====
    {
        UA_Argument out[2];
        UA_Argument_init(&out[0]);
        out[0].name = UA_STRING((char*)"count");
        out[0].dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
        out[0].valueRank = UA_VALUERANK_SCALAR;
        out[0].description = UA_LOCALIZEDTEXT((char*)"en", (char*)"number of tags");

        UA_Argument_init(&out[1]);
        out[1].name = UA_STRING((char*)"tags");
        out[1].dataType = UA_TYPES[UA_TYPES_STRING].typeId;
        out[1].valueRank = UA_VALUERANK_SCALAR;
        out[1].description = UA_LOCALIZEDTEXT((char*)"en", (char*)"tags as JSON array");

        UA_MethodAttributes attr;
        UA_MethodAttributes_init(&attr);
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en", (char*)"GetTags");
        attr.executable = true;
        attr.userExecutable = true;

        UA_Server_addMethodNode(ctx_->server,
                                UA_NODEID_NUMERIC(ns, kGetTagsId),
                                UA_NODEID_NUMERIC(ns, kRootId),
                                UA_NODEID_NUMERIC(0, UA_NS0ID_HASCOMPONENT),
                                UA_QUALIFIEDNAME(ns, (char*)"GetTags"),
                                attr, methodGetTags,
                                0, nullptr,
                                2, out,
                                ctx_, nullptr);
    }

    // ===== 点位节点 =====
    syncTagNodes();
}

} // namespace qwhmi::opcua

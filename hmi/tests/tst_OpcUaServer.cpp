// ============================================================================
// 阶段 G · G1(2026-11-13)· tst_OpcUaServer —— OPC UA 端到端(真客户端 + 真服务器)
// ============================================================================
//
// 【这一层在验什么】
//   "UaExpert 能浏览所有 Tag" 和 "OPC UA 写一个 Tag,HMI 立即更新" ——
//   这两条是阶段 G 的验收标准,只能用【真的客户端连真的服务器】来验。
//   前面两个文件(tst_OpcUaValueMap / tst_OpcUaTagBridge)验的是语义层,
//   它们全绿也不能证明"网络上这一路通" ——
//   那种故障的现场表现是:语义全对,客户端就是连不上/读不到。
//
// 【为什么客户端要跑在【另一个线程】】
//   open62541 客户端的同步调用(connect / read / write)会阻塞在【自己的】
//   事件循环里等回包。而服务器只在【主线程】被 iterate(生产要求:
//   回调里要碰 Variable,Variable 是无锁的单线程对象)。
//   ⇒ 同一个线程里:客户端等服务器,服务器等客户端 ⇒ 死等。
//   所以:服务器在主线程,客户端在 worker 线程,主线程负责泵服务器。
//
// 【判据清单】
//   ① 服务起得来,端口对得上,暴露的点位数对得上
//   ② 客户端能浏览到 "QianWei HMI" → "Tags" → 每个点位(★ 验收标准第一条)
//   ③ 客户端能读到点位的值(类型跟变量声明一致)
//   ④ 客户端写一个点位 ⇒ 工程的 Variable 立刻变(★ 验收标准第二条)
//   ⑤ 写只读点位 ⇒ 被拒,值没变
//   ⑥ 写超范围 ⇒ 被拒,值没变
//   ⑦ 方法 GetTags 返回的 JSON 跟 REST 的 /api/v1/tags 是【同一份契约】
//   ⑧ 服务停掉之后端口不再服务
//   ⑨ ★ 带【源时间戳】的写必须被接受(2026-11-16 G-39)★
//       —— 真实客户端(UaExpert / asyncua / .NET / Python 各家栈)写的时候
//          都会带 SourceTimestamp = now,而 open62541 自己的客户端【不带】。
//          ⇒ 只用 open62541 客户端的判据【永远看不见这一条】。
//   ⑩ 带源时间戳地写只读点位 ⇒ 仍然被拒(而且回的是 BadNotWritable,
//       不是 BadWriteNotSupported —— 顺序不能反)
// ============================================================================

#include <QtTest>

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QThread>

#include <atomic>
#include <cstring>
#include <functional>
#include <thread>

#include "open62541.h"

#include "Variable.h"
#include "VariableManager.h"
#include "auth/AuditLog.h"
#include "opcua/OpcUaServer.h"
#include "rest/TagDto.h"

using namespace qwhmi::opcua;

namespace {

// 客户端的日志:静音。
// ★ 为什么不让它默认往 stdout 写:一条 connect 就能刷十几行,
//   而这些行跟本文件要验的东西没关系 —— 只会在失败输出里把人淹掉。
void quietLog(void*, UA_LogLevel, UA_LogCategory, const char*, va_list) {}
UA_Logger g_quietLogger = { quietLog, nullptr, nullptr };

// 浏览结果:browseName → NodeId
using BrowseMap = QMap<QString, UA_NodeId>;

// 浏览 parent 的【直接】子节点。
//
// ★ 为什么用 UA_Client_Service_browse 自己写,不用 UA_Client_forEachChildNodeCall:
//   后者返回的 ReferenceDescription 不带 browseName(它的 resultMask 是 ALL,
//   但我们只想要名字),要拿到名字就得再发一次读请求 ——
//   浏览 Objects 文件夹(几十个子节点)就是几十次额外往返。
//   自己发 Browse 请求、只要 BROWSENAME 那一位,一趟就够。
BrowseMap browseChildren(UA_Client* client, const UA_NodeId& parent)
{
    BrowseMap out;

    UA_BrowseRequest req;
    UA_BrowseRequest_init(&req);
    req.requestedMaxReferencesPerNode = 0;
    req.nodesToBrowse = UA_BrowseDescription_new();
    req.nodesToBrowseSize = 1;
    UA_NodeId_copy(&parent, &req.nodesToBrowse[0].nodeId);
    req.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_BROWSENAME;
    req.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_FORWARD;

    UA_BrowseResponse resp = UA_Client_Service_browse(client, req);

    for(size_t i = 0; i < resp.resultsSize; ++i) {
        for(size_t j = 0; j < resp.results[i].referencesSize; ++j) {
            const UA_ReferenceDescription* ref = &resp.results[i].references[j];
            if(ref->isForward)
                continue;   // 反向引用(父节点)不算子节点
            const UA_String& bn = ref->browseName.name;
            if(!bn.data)
                continue;
            const QString name = QString::fromUtf8(reinterpret_cast<const char*>(bn.data),
                                                   static_cast<int>(bn.length));
            UA_NodeId copy;
            UA_NodeId_copy(&ref->nodeId.nodeId, &copy);
            out.insert(name, copy);
        }
    }

    UA_BrowseRequest_clear(&req);
    UA_BrowseResponse_clear(&resp);
    return out;
}

// 找一条路径上的节点:Objects → "QianWei HMI" → "Tags"
bool findTagsFolder(UA_Client* client, UA_NodeId* out)
{
    const UA_NodeId objects = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    const BrowseMap top = browseChildren(client, objects);
    if(!top.contains(QStringLiteral("QianWei HMI")))
        return false;

    const BrowseMap root = browseChildren(client, top.value(QStringLiteral("QianWei HMI")));
    if(!root.contains(QStringLiteral("Tags")))
        return false;

    // ★ value() 返回的是【临时对象】,不能取地址 —— 先落到局部变量再拷。
    const UA_NodeId tagsId = root.value(QStringLiteral("Tags"));
    UA_NodeId_copy(&tagsId, out);
    return true;
}

} // namespace

// ============================================================================

class tst_OpcUaServer : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void serverStartsAndExposesTags();
    void clientCanBrowseTheTagTree();
    void clientCanReadTagValue();
    void clientWriteUpdatesTheVariable();
    void writeWithSourceTimestampIsAccepted();
    void writeWithSourceTimestampToReadOnlyTagIsRejected();
    void writeToReadOnlyTagIsRejected();
    void writeOutOfRangeIsRejected();
    void methodGetTagsReturnsTheRestContract();
    void stoppedServerNoLongerServes();

private:
    // 在 worker 线程里跑一个客户端会话;主线程负责泵服务器。
    void runClient(const std::function<void(UA_Client*)>& job);

    QScopedPointer<QTemporaryDir>  m_dataDir;
    VariableManager* m_vars = nullptr;
    OpcUaServer*    m_server = nullptr;
    Variable*  m_speed    = nullptr;
    Variable*  m_temp     = nullptr;
    Variable*  m_setpoint = nullptr;
    quint16    m_port     = 0;
    UA_StatusCode m_connectStatus = UA_STATUSCODE_GOOD;
};

// ---------------------------------------------------------------------------
void tst_OpcUaServer::initTestCase()
{
    // 审计日志要落到临时目录(见 tst_OpcUaTagBridge 的说明)
    m_dataDir.reset(new QTemporaryDir);
    QVERIFY(m_dataDir->isValid());
    qputenv("HMI_DATA_DIR", m_dataDir->path().toUtf8());
    qwhmi::auth::AuditLog::instance().resetForTesting();
}

void tst_OpcUaServer::cleanupTestCase()
{
    qwhmi::auth::AuditLog::instance().resetForTesting();
    qunsetenv("HMI_DATA_DIR");
    m_dataDir.reset();
}

void tst_OpcUaServer::init()
{
    m_vars = new VariableManager(this);

    m_speed = new Variable(QStringLiteral("Speed"), 0, Variable::DataType::Float,
                            Variable::Access::ReadWrite);
    m_vars->addVariable(m_speed);

    m_temp = new Variable(QStringLiteral("Temp"), 1, Variable::DataType::Int16,
                          Variable::Access::ReadOnly);
    m_vars->addVariable(m_temp);

    m_setpoint = new Variable(QStringLiteral("Setpoint"), 2, Variable::DataType::Int32,
                              Variable::Access::ReadWrite);
    m_setpoint->setRange(QVariant(0), QVariant(3000));
    m_vars->addVariable(m_setpoint);

    // ★ 找一个空闲端口。
    //   open62541 不会把"实际挑中的端口"回填到 serverUrls ⇒ 事后没人知道
    //   它到底监听了哪一号 ⇒ 不能用端口 0 让系统随机挑,得自己先挑。
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    m_port = probe.serverPort();
    probe.close();

    m_server = new OpcUaServer(m_vars, nullptr, this);

    OpcUaServer::Config cfg;
    cfg.address = QStringLiteral("127.0.0.1");
    cfg.port = m_port;
    cfg.enabled = true;
    cfg.secure = false;

    QString err;
    QVERIFY2(m_server->start(cfg, &err), qPrintable(err));
}

void tst_OpcUaServer::cleanup()
{
    if(m_server) {
        m_server->stop();
        delete m_server;
        m_server = nullptr;
    }
    delete m_vars;
    m_vars = nullptr;
}

// ---------------------------------------------------------------------------
void tst_OpcUaServer::runClient(const std::function<void(UA_Client*)>& job)
{
    const QString url = m_server->endpointUrl();
    const QByteArray urlBytes = url.toUtf8();
    std::atomic<bool> done(false);

    std::thread th([&]() {
        UA_ClientConfig config;
        memset(&config, 0, sizeof(config));
        // ★ 必须在 setDefault 【之前】设:setDefault 只在 logging==NULL 时才填默认值,
        //   填了就是 UA_Log_Stdout —— 一次 connect 刷十几行。
        config.logging = &g_quietLogger;
        UA_ClientConfig_setDefault(&config);

        UA_Client* client = UA_Client_newWithConfig(&config);
        if(client) {
            m_connectStatus = UA_Client_connect(client, urlBytes.constData());
            if(m_connectStatus == UA_STATUSCODE_GOOD)
                job(client);
            // ★ UA_Client_delete 会连带清掉 config 里的 eventLoop 和 logger
            //   (它持的是同一份指针)⇒ 这里【不能】再 UA_ClientConfig_clear。
            UA_Client_delete(client);
        } else {
            m_connectStatus = UA_STATUSCODE_BADOUTOFMEMORY;
        }
        done = true;
    });

    // 主线程:一边泵服务器,一边等客户端线程结束
    while(!done) {
        m_server->iterate();
        QTest::qWait(1);
    }
    th.join();
}

// ---------------------------------------------------------------------------
// ① 服务起得来
// ---------------------------------------------------------------------------
void tst_OpcUaServer::serverStartsAndExposesTags()
{
    QVERIFY(m_server->isRunning());
    QCOMPARE(m_server->endpointUrl(), QStringLiteral("opc.tcp://127.0.0.1:%1").arg(m_port));
    QCOMPARE(m_server->tagNodeCount(), 3);

    const QStringList names = m_server->exposedTagNames();
    QVERIFY(names.contains(QStringLiteral("Speed")));
    QVERIFY(names.contains(QStringLiteral("Temp")));
    QVERIFY(names.contains(QStringLiteral("Setpoint")));
}

// ---------------------------------------------------------------------------
// ② ★ 验收标准第一条:客户端能浏览到所有 Tag
// ---------------------------------------------------------------------------
void tst_OpcUaServer::clientCanBrowseTheTagTree()
{
    QStringList browsed;
    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        browsed = tags.keys();
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(m_connectStatus, UA_STATUSCODE_GOOD);
    QVERIFY2(browsed.contains(QStringLiteral("Speed")),
             qPrintable(QStringLiteral("浏览不到 Speed,只看到:%1").arg(browsed.join(','))));
    QVERIFY(browsed.contains(QStringLiteral("Temp")));
    QVERIFY(browsed.contains(QStringLiteral("Setpoint")));
}

// ---------------------------------------------------------------------------
// ③ 读:拿到值,类型跟变量声明一致
// ---------------------------------------------------------------------------
void tst_OpcUaServer::clientCanReadTagValue()
{
    m_speed->setValue(QVariant(12.5f));

    UA_StatusCode readStatus = UA_STATUSCODE_BADUNEXPECTEDERROR;
    double readValue = -1.0;
    const UA_DataType* readType = nullptr;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Speed")))
            return;

        UA_Variant v;
        UA_Variant_init(&v);
        readStatus = UA_Client_readValueAttribute(client,
                                                  tags.value(QStringLiteral("Speed")), &v);
        if(readStatus == UA_STATUSCODE_GOOD && v.data) {
            readType = v.type;
            if(v.type == &UA_TYPES[UA_TYPES_FLOAT])
                readValue = *static_cast<UA_Float*>(v.data);
        }
        UA_Variant_clear(&v);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(m_connectStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(readStatus, UA_STATUSCODE_GOOD);
    // 类型必须跟变量的声明类型一致(客户端按节点的 dataType 解析)
    QVERIFY(readType == &UA_TYPES[UA_TYPES_FLOAT]);
    QCOMPARE(readValue, 12.5);
}

// ---------------------------------------------------------------------------
// ④ ★ 验收标准第二条:OPC UA 写一个 Tag,HMI 侧立刻更新
// ---------------------------------------------------------------------------
void tst_OpcUaServer::clientWriteUpdatesTheVariable()
{
    UA_StatusCode writeStatus = UA_STATUSCODE_BADUNEXPECTEDERROR;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Speed")))
            return;

        UA_Float v = 42.5f;
        UA_Variant var;
        UA_Variant_init(&var);
        // ★ 必须 setScalarCopy,不能 setScalar:
        //   setScalar 是【借用】调用方的指针,而 UA_Variant_clear 会
        //   把 v->data 释放掉 ⇒ 传栈变量的地址 = free(栈地址) = 堆损坏。
        UA_Variant_setScalarCopy(&var, &v, &UA_TYPES[UA_TYPES_FLOAT]);
        writeStatus = UA_Client_writeValueAttribute(
            client, tags.value(QStringLiteral("Speed")), &var);
        UA_Variant_clear(&var);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(m_connectStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(writeStatus, UA_STATUSCODE_GOOD);

    // ★ 工程侧的变量必须已经变了 —— 这就是"HMI UI 立即更新"的底层事实
    //   (UI 那边靠 valueChanged 信号刷新,信号是 Variable::setValue 发的)。
    QCOMPARE(m_speed->value().toFloat(), 42.5f);
    // 而且必须标了脏,否则这个值永远不会写回 PLC
    QVERIFY(m_speed->isDirty());
}

// ---------------------------------------------------------------------------
// ④-b ★ 带【源时间戳】的写必须被接受(2026-11-16 · G-39)
// ---------------------------------------------------------------------------
//
// ★ 这条判据是【被另一个实现逼出来的】★
//   真实客户端(UaExpert / asyncua / .NET / Python 各家栈)写的时候都会带上
//   SourceTimestamp = now。而 open62541 在【框架层】会判:
//       客户端带了非零 SourceTimestamp
//       且节点的 AccessLevel 没有 TIMESTAMPWRITE 位
//       ⇒ BadWriteNotSupported("does not support writing the combination
//         of value, status and timestamps provided")
//   ⇒ 少了 TIMESTAMPWRITE 位 ⇒ 【所有真实客户端的写一律被拒】,
//     连"写进去的值对不对"都轮不到谈。
//
// ★ 为什么本文件原来的判据看不见这一条 ★
//   ④ 用的是 UA_Client_writeValueAttribute —— open62541 的客户端,
//   它【不带源时间戳】⇒ 框架那一条判据根本不触发 ⇒ 测试全绿。
//   而 UaExpert 这台机器上没装 ⇒ 这条路一直没人走过。
//   ⇒ 2026-11-16 用【另一个实现】(asyncua)当客户端才发现
//     (见 scripts/opcua_indep_check.py 的第 ⑤ 项)。
//
// ⇒ 所以这里【自己发原始 Write 请求】,把 SourceTimestamp 填上,
//   模拟"真实客户端"的行为 —— 让这一条进 ctest,以后谁动了 accessLevel
//   都会当场变红。
void tst_OpcUaServer::writeWithSourceTimestampIsAccepted()
{
    UA_StatusCode writeStatus = UA_STATUSCODE_BADUNEXPECTEDERROR;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Speed")))
            return;

        UA_Float v = 42.5f;

        // ★ nodesToWrite 必须是【堆上的数组】★
        //   UA_WriteRequest_clear 会 free(nodesToWrite) ——
        //   传栈数组进去 = free(栈地址) = 堆损坏。
        UA_WriteValue* wvs = UA_WriteValue_new();
        wvs[0].attributeId = UA_ATTRIBUTEID_VALUE;
        const UA_NodeId speedId = tags.value(QStringLiteral("Speed"));
        UA_NodeId_copy(&speedId, &wvs[0].nodeId);
        wvs[0].value.hasValue = true;
        UA_Variant_setScalarCopy(&wvs[0].value.value, &v,
                                 &UA_TYPES[UA_TYPES_FLOAT]);
        // ★★★ 这一行才是这条判据的全部意义:带一个非零的源时间戳 ★★★
        wvs[0].value.hasSourceTimestamp = true;
        wvs[0].value.sourceTimestamp = UA_DateTime_now();

        UA_WriteRequest req;
        UA_WriteRequest_init(&req);
        req.nodesToWrite = wvs;
        req.nodesToWriteSize = 1;

        UA_WriteResponse resp = UA_Client_Service_write(client, req);
        if(resp.resultsSize > 0)
            writeStatus = resp.results[0];

        UA_WriteResponse_clear(&resp);
        // 释放 wvs 及其内容(nodeId 的拷贝 + variant)
        UA_WriteRequest_clear(&req);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(m_connectStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(writeStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(m_speed->value().toFloat(), 42.5f);
    QVERIFY(m_speed->isDirty());
}

// ---------------------------------------------------------------------------
// ④-c 带源时间戳地写只读点位 ⇒ 仍然被拒
// ---------------------------------------------------------------------------
//
// ★ 为什么单独判这一条 ★
//   框架的判据有先后顺序:
//     先看 AccessLevel 有没有 WRITE 位(没有 ⇒ BadNotWritable)
//     再看时间戳/状态码那些位(没有 ⇒ BadWriteNotSupported)
//   ⇒ 如果只判"被拒了",那么"因为时间戳被拒"也会被当成通过 ——
//     而那恰恰是这一族缺陷的形状:为了让真客户端能写,
//     不小心把只读点位也放开了。
//   ⇒ 这里把状态码【钉死】成 BadNotWritable。
void tst_OpcUaServer::writeWithSourceTimestampToReadOnlyTagIsRejected()
{
    UA_StatusCode writeStatus = UA_STATUSCODE_GOOD;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Temp")))
            return;

        UA_Int16 v = 50;

        UA_WriteValue* wvs = UA_WriteValue_new();
        wvs[0].attributeId = UA_ATTRIBUTEID_VALUE;
        const UA_NodeId tempId = tags.value(QStringLiteral("Temp"));
        UA_NodeId_copy(&tempId, &wvs[0].nodeId);
        wvs[0].value.hasValue = true;
        UA_Variant_setScalarCopy(&wvs[0].value.value, &v,
                                 &UA_TYPES[UA_TYPES_INT16]);
        wvs[0].value.hasSourceTimestamp = true;
        wvs[0].value.sourceTimestamp = UA_DateTime_now();

        UA_WriteRequest req;
        UA_WriteRequest_init(&req);
        req.nodesToWrite = wvs;
        req.nodesToWriteSize = 1;

        UA_WriteResponse resp = UA_Client_Service_write(client, req);
        if(resp.resultsSize > 0)
            writeStatus = resp.results[0];

        UA_WriteResponse_clear(&resp);
        UA_WriteRequest_clear(&req);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(m_connectStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(writeStatus, UA_STATUSCODE_BADNOTWRITABLE);
    QVERIFY(!m_temp->value().isValid());
}

// ---------------------------------------------------------------------------
// ⑤ 写只读点位 ⇒ 被拒
// ---------------------------------------------------------------------------
void tst_OpcUaServer::writeToReadOnlyTagIsRejected()
{
    UA_StatusCode writeStatus = UA_STATUSCODE_GOOD;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Temp")))
            return;

        UA_Int16 v = 50;
        UA_Variant var;
        UA_Variant_init(&var);
        UA_Variant_setScalarCopy(&var, &v, &UA_TYPES[UA_TYPES_INT16]);
        writeStatus = UA_Client_writeValueAttribute(
            client, tags.value(QStringLiteral("Temp")), &var);
        UA_Variant_clear(&var);
        UA_NodeId_clear(&tagsFolder);
    });

    QVERIFY2(writeStatus != UA_STATUSCODE_GOOD, "只读点位竟然写成功了");
    // 值必须没被动过
    QVERIFY(!m_temp->value().isValid());
}

// ---------------------------------------------------------------------------
// ⑥ 写超范围 ⇒ 被拒
// ---------------------------------------------------------------------------
void tst_OpcUaServer::writeOutOfRangeIsRejected()
{
    UA_StatusCode writeStatus = UA_STATUSCODE_GOOD;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;
        const BrowseMap tags = browseChildren(client, tagsFolder);
        if(!tags.contains(QStringLiteral("Setpoint")))
            return;

        UA_Int32 v = 5000;   // 范围是 0~3000
        UA_Variant var;
        UA_Variant_init(&var);
        UA_Variant_setScalarCopy(&var, &v, &UA_TYPES[UA_TYPES_INT32]);
        writeStatus = UA_Client_writeValueAttribute(
            client, tags.value(QStringLiteral("Setpoint")), &var);
        UA_Variant_clear(&var);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(writeStatus, UA_STATUSCODE_BADOUTOFRANGE);
    QVERIFY(!m_setpoint->value().isValid());
}

// ---------------------------------------------------------------------------
// ⑦ 方法 GetTags 的 JSON 跟 REST 是同一份契约
// ---------------------------------------------------------------------------
void tst_OpcUaServer::methodGetTagsReturnsTheRestContract()
{
    UA_StatusCode callStatus = UA_STATUSCODE_BADUNEXPECTEDERROR;
    QJsonArray fromOpcUa;
    int count = -1;

    runClient([&](UA_Client* client) {
        UA_NodeId tagsFolder;
        if(!findTagsFolder(client, &tagsFolder))
            return;

        // 方法节点挂在 "QianWei HMI" 下面,不在 "Tags" 里面
        const UA_NodeId objects = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
        const BrowseMap top = browseChildren(client, objects);
        if(!top.contains(QStringLiteral("QianWei HMI")))
            return;
        const BrowseMap root = browseChildren(client, top.value(QStringLiteral("QianWei HMI")));
        if(!root.contains(QStringLiteral("GetTags")))
            return;

        size_t outSize = 0;
        UA_Variant* out = nullptr;
        callStatus = UA_Client_call(client, top.value(QStringLiteral("QianWei HMI")),
                                    root.value(QStringLiteral("GetTags")),
                                    0, nullptr, &outSize, &out);
        if(callStatus == UA_STATUSCODE_GOOD && out && outSize >= 2) {
            if(out[0].type == &UA_TYPES[UA_TYPES_UINT32] && out[0].data)
                count = static_cast<int>(*static_cast<UA_UInt32*>(out[0].data));
            if(out[1].type == &UA_TYPES[UA_TYPES_STRING] && out[1].data) {
                const UA_String* s = static_cast<const UA_String*>(out[1].data);
                const QByteArray json(reinterpret_cast<const char*>(s->data),
                                      static_cast<int>(s->length));
                QJsonParseError err;
                const QJsonDocument doc = QJsonDocument::fromJson(json, &err);
                if(err.error == QJsonParseError::NoError && doc.isArray())
                    fromOpcUa = doc.array();
            }
        }
        if(out)
            UA_Array_delete(out, outSize, &UA_TYPES[UA_TYPES_VARIANT]);
        UA_NodeId_clear(&tagsFolder);
    });

    QCOMPARE(callStatus, UA_STATUSCODE_GOOD);
    QCOMPARE(count, 3);

    // ★ 契约一致性:OPC UA 方法返回的 JSON 必须跟 REST 的 /api/v1/tags
    //   【逐字节一样】—— 两边调的是同一个 tagToJson,不是两份实现。
    //   两份实现迟早漂,而漂了以后"两套接口说的不一样"是最难查的一类故障。
    QJsonArray fromRest = qwhmi::rest::tagsToJson(m_vars->allVariables());
    QCOMPARE(fromOpcUa, fromRest);
}

// ---------------------------------------------------------------------------
// ⑧ 停掉之后端口不再服务
// ---------------------------------------------------------------------------
void tst_OpcUaServer::stoppedServerNoLongerServes()
{
    const quint16 port = m_port;
    m_server->stop();
    QVERIFY(!m_server->isRunning());

    // 连不上(而不是连上了但服务异常)—— 这才是"停了"该有的样子
    UA_ClientConfig config;
    memset(&config, 0, sizeof(config));
    config.logging = &g_quietLogger;
    UA_ClientConfig_setDefault(&config);
    UA_Client* client = UA_Client_newWithConfig(&config);
    QVERIFY(client);

    const QByteArray url = QStringLiteral("opc.tcp://127.0.0.1:%1").arg(port).toUtf8();
    const UA_StatusCode rc = UA_Client_connect(client, url.constData());
    QVERIFY(rc != UA_STATUSCODE_GOOD);
    UA_Client_delete(client);
}

QTEST_GUILESS_MAIN(tst_OpcUaServer)
#include "tst_OpcUaServer.moc"

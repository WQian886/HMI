// ============================================================================
// 阶段 G · G1 · OPC UA 服务器(接线层 · 对外接口)
//
// 文件职责:把"工程的点位/报警"挂成一棵 OPC UA 节点树,让 UaExpert 之类的
//   客户端能浏览、能读、能写。
//
// ★ 为什么头文件里【不】include open62541.h
//   open62541.h 有 2.8 MB,谁 include 它谁编译慢好几秒。
//   而 OpcUaServer.h 要被 main.cpp 和单测 include ——
//   那些文件【根本不需要】知道 UA 的类型。
//   ⇒ 头文件里只有一行前向声明:
//        namespace qwhmi::opcua { struct OpcUaContext; }
//     UA 的所有状态(服务器指针、名字空间下标、logger、点位表)
//     全在这个结构体里,而它【只在 .cpp 里定义】。
//     ⇒ 头文件干净,业务代码不碰 UA 类型。
//
// ★ 这个类跟 TagBridge 的分工
//   TagBridge  = "读一个点位 / 写一个点位"的语义(可单测,不用起服务器)
//   OpcUaServer = "把点位挂到节点树上 + 收发网络报文"(接线层)
//   ⇒ 判断在桥里,这里只做接线。
//
// ★ 线程模型(最容易踩的一条)
//   open62541 的事件循环【没有自己的线程】——
//   UA_Server_run_iterate() 在哪个线程调,网络收发和读/写回调就在哪个线程跑。
//   这里用 QTimer(50 ms)在【主线程】调它 ⇒ 回调里碰 Variable / VariableManager
//   就是主线程访问,而它们是无锁的(见 src/plc/VariableWriteRequest.h 的说明)。
//   ★ 千万别改成"起个后台线程跑 run_iterate"——那会让 Variable 变成跨线程访问,
//     而本仓库的 Variable/VariableManager 全是单线程假设。
//
// ★ 安全模型(本阶段的边界,别误读)
//   · 默认只绑 127.0.0.1(跟 REST 一个口径)——外部机器连不上。
//   · HMI_OPCUA_SECURE=1 时起 Sign / SignAndEncrypt 端点(自签 RSA-2048 证书,
//     持久化在 appDataDir()/opcua,跨重启不变,免得客户端每次都要重新信任)。
//   · 本阶段【没有】OPC UA 侧的用户身份认证 ⇒ 写权限按 Admin 放行,
//     但【每一次写都进审计日志】。将来接 X509/用户名密码,
//     只要把角色换成"认证出来的那个角色",闸还是那道闸(见 OpcUaTagBridge.h)。
//
// ★ 环境变量
//   HMI_OPCUA_ENABLED   0/1           关掉 OPC UA(默认开)
//   HMI_OPCUA_ADDRESS   监听地址       默认 127.0.0.1
//   HMI_OPCUA_PORT      端口           默认 4840;0 = 不起服务
//   HMI_OPCUA_SECURE    0/1           0 = SecurityPolicy#None,1 = Sign/SignAndEncrypt
//   HMI_OPCUA_CERT_DIR  证书目录       默认 appDataDir()/opcua
//
// 关联:src/opcua/OpcUaTagBridge.h(语义层), src/opcua/OpcUaValueMap.h(类型映射),
//      src/plc/VariableWriteRequest.h(写闸), src/rest/TagDto.h(JSON 契约)
// ============================================================================

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

class VariableManager;
class AlarmManager;

namespace qwhmi::opcua {

// 所有 UA 相关状态藏在这里(定义在 .cpp 里)。
struct OpcUaContext;

class OpcUaServer : public QObject {
    Q_OBJECT

public:
    // 运行参数。
    //
    // ★ port 的语义有两套,别混:
    //   · Config::port == 0 ⇒ 【不起服务】(环境变量 HMI_OPCUA_PORT=0 用这个意思)
    //   · 想要"让系统随便挑一个空闲端口" ⇒ 测试自己先找一个空闲端口再填进来
    //     —— 因为 open62541 不会把实际挑中的端口回填到 serverUrls,
    //     事后没人知道它到底监听了哪一号。
    struct Config {
        QString address = QStringLiteral("127.0.0.1");
        quint16 port    = 4840;
        bool    enabled = true;
        bool    secure  = false;      // true = Sign / SignAndEncrypt
        QString certDir;              // 空 ⇒ appDataDir()/opcua
    };

    explicit OpcUaServer(VariableManager* vars, AlarmManager* alarms,
                         QObject* parent = nullptr);
    ~OpcUaServer() override;

    // 从环境变量读配置(见文件头的变量表)。
    static Config configFromEnvironment();

    // 起服务。
    //   失败时 error 里带可读的原因(中文),返回 false。
    //   已经在跑时直接返回 true(不重复起)。
    bool start(const Config& cfg, QString* error = nullptr);

    // 停服务(可重复调用)。
    void stop();

    // ★ 不能写成 inline —— OpcUaContext 在头文件里是不完整的,
    //   头文件里解引用 ctx_->server 编译不过。
    bool isRunning() const;

    // 客户端连过来的地址,例如 opc.tcp://127.0.0.1:4840
    QString endpointUrl() const;

    // 已经挂到节点树上的点位名(排序过的)。
    QStringList exposedTagNames() const;

    // 节点树里点位节点的个数。
    int tagNodeCount() const;

    // 迭代一次服务器(处理网络收发 + 读/写回调)。
    //   正常情况下由内部定时器驱动;单测里可以手动调。
    void iterate();

private:
    void buildNodeTree();
    void syncTagNodes();

    // ★ typeIndex 是 UA_TYPES[] 的下标 —— 不是 UA 的类型名。
    //   (OpcUaValueMap.h 里的 UaType 枚举值【就是】这些下标,
    //    但那个枚举要 include open62541.h,头文件里用不了 ⇒ 传 int。)
    void addTagNode(const QString& name, int typeIndex, bool writable);
    void removeTagNode(const QString& name);

    OpcUaContext* ctx_ = nullptr;
    QTimer        timer_;
    quint16       port_ = 0;
    QString       cfgAddress_;
    int           tick_ = 0;      // 迭代计数(每隔 N 次同步一次节点树)
};

} // namespace qwhmi::opcua

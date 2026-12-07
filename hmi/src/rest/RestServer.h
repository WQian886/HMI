// ============================================================================
// 阶段 G · G2/G3 · REST 服务器(接线层)
//
// 文件职责:开一个 TCP 端口,把 URL 映射到 RestApi 的方法上。
//   —— 【不含任何业务判断】。判断都在 RestApi 里。
//
// ★ 为什么默认只听 127.0.0.1 =====
//
//   这是个工业 HMI,跑在车间网里,常常跟 PLC 同一张网。
//   一个默认监听 0.0.0.0 的接口 = 把整个车间的网暴露给任何能连上来的人。
//   ⇒ 默认绑【回环地址】:本机脚本能调,别人连不上。
//     要对外,必须显式改地址 —— 那一下改动会留在日志里,有人看得见。
//
// ★ 为什么不用 HTTPS =====
//
//   现在还没有证书体系(B6 阶段的活)。在有证书之前,
//   "监听回环 + Bearer token" 的组合是合理的:
//     · 明文只在回环上跑,不出网卡
//     · 真正的远程访问要走反向代理/网关,那里才有 TLS
//   ⇒ 本文件不做 TLS,但把地址做成可配置的 —— 部署到网关后面时不用改代码。
//
// 关联:src/rest/RestApi.h(判断在这),src/rest/OpenApiDoc.h(G4)
// ============================================================================

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class QHttpServer;
class QTcpServer;

namespace qwhmi::rest {

class RestApi;

class RestServer : public QObject {
    Q_OBJECT
public:
    struct Config {
        QString address = QStringLiteral("127.0.0.1");   // ★ 默认只听回环
        quint16 port    = 8080;
        bool    enabled = true;                           // false = 不起服务
    };

    explicit RestServer(RestApi* api, QObject* parent = nullptr);
    ~RestServer() override;

    // 从环境变量读配置:
    //   HMI_REST_ADDRESS —— 监听地址(默认 127.0.0.1)
    //   HMI_REST_PORT    —— 端口(默认 8080)
    // ★ HMI_REST_PORT=0 表示"【不起服务】"。
    //   TCP 语义里端口 0 = "让系统随便挑一个"(单元测试要用这个),
    //   而在部署语义里 0 更自然地读作"不要开"。
    //   冲突时选【部署语义】:这个环境变量是给现场用的;
    //   测试要随机端口就直接调 start(Config{port=0}),不走环境变量。
    static Config configFromEnvironment();

    // 起服务。返回 false + error 说明为什么起不来
    bool start(const Config& cfg = Config(), QString* error = nullptr);
    void stop();

    bool    isRunning() const;
    quint16 port() const;              // 实际监听的端口(端口填 0 时是随机端口)
    QString baseUrl() const;            // http://127.0.0.1:8080
    int     requestCount() const { return requestCount_; }

    // ★ 注册了哪些路径(路径参数统一写成 {name},跟 OpenAPI 文档一个写法)。
    //   存在的理由:文档跟路由【对不上】是这类系统最常见的"骗人"故障 ——
    //   文档里有、路由里没有 ⇒ 客户端照文档调,拿到 404;
    //   路由里有、文档里没有 ⇒ 客户端根本不知道有这个接口。
    //   有这个列表,单测就能把两者【逐条比对】,而不是靠人肉看。
    QStringList registeredPaths() const { return routePaths_; }

    // ★ 每条路由【实际】会回的媒体类型(跟 registeredPaths() 一一对应)。
    //   为什么也要登记:路径对上了、媒体类型对不上,一样是骗人 ——
    //   文档写 application/json、实际回 text/html 时,按文档写出来的客户端
    //   会在【那个端点上】解析就炸,而别的端点全对,极难排查。
    //   G-41(2026-11-17)在 /api/v1/docs 上抓到过一处。
    QStringList registeredMediaTypes() const { return routeMedia_; }

private:
    void registerRoutes();
    // 所有路由都经过它:数一下请求数 + 把 ApiResponse 变成 HTTP 响应
    void countRequest() { ++requestCount_; }

    RestApi*    api_ = nullptr;
    QHttpServer* server_ = nullptr;
    QTcpServer*  tcp_ = nullptr;
    Config       cfg_;
    int          requestCount_ = 0;
    QStringList  routePaths_;
    QStringList  routeMedia_;
};

} // namespace qwhmi::rest

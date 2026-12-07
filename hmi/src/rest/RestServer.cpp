// ============================================================================
// 阶段 G · G2/G3 · REST 服务器(接线层)—— 实现
// ============================================================================

#include "rest/RestServer.h"

#include "rest/RestApi.h"
#include "rest/OpenApiDoc.h"

#include <QHostAddress>
#include <QHttpHeaders>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponder>
#include <QHttpServerResponse>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QMetaEnum>
#include <QTcpServer>

Q_LOGGING_CATEGORY(hmiRestSrv, "hmi.rest.server")

namespace qwhmi::rest {

namespace {

// ApiResponse → HTTP 响应。
//
// ★ 显式给 Content-Type(application/json),不靠 QHttpServerResponse 的
//   JSON 构造函数的默认值 —— 那个默认值【没有文档承诺】,
//   哪天 Qt 改了它,客户端就在解析 JSON 时撞墙。
QHttpServerResponse toHttp(const ApiResponse& r) {
    const auto status = static_cast<QHttpServerResponse::StatusCode>(r.status);

    QByteArray payload;
    if (r.body.isObject()) {
        payload = QJsonDocument(r.body.toObject()).toJson(QJsonDocument::Compact);
    } else if (r.body.isArray()) {
        payload = QJsonDocument(r.body.toArray()).toJson(QJsonDocument::Compact);
    } else {
        payload = QByteArrayLiteral("{}");
    }
    return QHttpServerResponse(QByteArrayLiteral("application/json"), payload, status);
}

// 取 Authorization 头。
//
// ★ 用 headers().value(WellKnownHeader::Authorization) 而不是
//   request.value("Authorization") —— 后者的语义(到底读头还是读 query)
//   在 Qt 文档里没写清楚,赌它读头属于"靠记忆写代码"。
QByteArray authHeader(const QHttpServerRequest& req) {
    return req.headers().value(QHttpHeaders::WellKnownHeader::Authorization).toByteArray();
}

// HTTP 方法 → 文本(错误信息里要用)
QString methodName(QHttpServerRequest::Method m) {
    const QMetaEnum me = QMetaEnum::fromType<QHttpServerRequest::Method>();
    const char* key = me.valueToKey(static_cast<int>(m));
    return key ? QString::fromLatin1(key) : QStringLiteral("?");
}

} // namespace

RestServer::RestServer(RestApi* api, QObject* parent)
    : QObject(parent), api_(api) {
}

RestServer::~RestServer() {
    stop();
}

RestServer::Config RestServer::configFromEnvironment() {
    Config cfg;

    const QByteArray addr = qgetenv("HMI_REST_ADDRESS");
    if (!addr.isEmpty()) cfg.address = QString::fromLocal8Bit(addr);

    const QByteArray port = qgetenv("HMI_REST_PORT");
    if (!port.isEmpty()) {
        bool ok = false;
        const int n = port.toInt(&ok);
        if (!ok || n < 0 || n > 65535) {
            qCWarning(hmiRestSrv) << "[REST] HMI_REST_PORT 不是合法端口,沿用默认:"
                                  << cfg.port;
        } else if (n == 0) {
            // ★ 0 = 不起服务(见头文件里那段说明)
            cfg.enabled = false;
        } else {
            cfg.port = static_cast<quint16>(n);
        }
    }
    return cfg;
}

bool RestServer::start(const Config& cfg, QString* error) {
    if (server_ && tcp_) {
        if (error) *error = QStringLiteral("服务已经在跑了");
        return false;
    }
    if (!api_) {
        if (error) *error = QStringLiteral("没有 RestApi");
        return false;
    }
    if (!cfg.enabled) {
        if (error) *error = QStringLiteral("配置里 enabled=false —— 不起服务");
        return false;
    }

    cfg_ = cfg;

    tcp_ = new QTcpServer(this);
    // ★ 只监听回环,除非明确改了地址 —— 见头文件那段说明。
    if (!tcp_->listen(QHostAddress(cfg_.address), cfg_.port)) {
        if (error) {
            *error = QStringLiteral("监听 %1:%2 失败:%3")
                         .arg(cfg_.address)
                         .arg(cfg_.port)
                         .arg(tcp_->errorString());
        }
        qCWarning(hmiRestSrv) << "[REST] 监听失败:" << cfg_.address << cfg_.port
                              << tcp_->errorString();
        delete tcp_;
        tcp_ = nullptr;
        return false;
    }

    server_ = new QHttpServer(this);
    registerRoutes();

    if (!server_->bind(tcp_)) {
        if (error) *error = QStringLiteral("QHttpServer 绑定失败");
        qCWarning(hmiRestSrv) << "[REST] QHttpServer::bind 失败";
        server_->deleteLater();
        server_ = nullptr;
        tcp_->close();
        delete tcp_;
        tcp_ = nullptr;
        return false;
    }

    // ★ 用 INFO 不用 DEBUG:默认日志级别是 info,DEBUG 一行都不落盘
    //   (见 docs/现状.md 关于日志级别的记述)。
    //   "服务起在哪个端口"是现场排查的第一个问题,必须是【能查到的】。
    qCInfo(hmiRestSrv) << "[REST] 服务已启动:" << baseUrl();
    return true;
}

void RestServer::stop() {
    if (tcp_) {
        tcp_->close();
    }
    if (server_) {
        server_->deleteLater();
        server_ = nullptr;
    }
    if (tcp_) {
        delete tcp_;
        tcp_ = nullptr;
    }
}

bool RestServer::isRunning() const {
    return server_ != nullptr && tcp_ != nullptr && tcp_->isListening();
}

quint16 RestServer::port() const {
    return tcp_ ? tcp_->serverPort() : 0;
}

QString RestServer::baseUrl() const {
    return QStringLiteral("http://%1:%2").arg(cfg_.address).arg(port());
}

void RestServer::registerRoutes() {
    QHttpServer* s = server_;

    // ★ 登记"注册了哪些路径 + 它们会回什么媒体类型" ——
    //   供单测把 OpenAPI 文档跟真实路由逐条比对。
    //   路径参数统一写成 {name},跟文档一个写法(否则没法比)。
    //   ★ 媒体类型也要登记:路径对上了但媒体类型对不上,一样是骗人。
    routePaths_.clear();
    routeMedia_.clear();
    const auto note = [this](const QString& p, const QString& media) {
        routePaths_ << QString(p).replace(QStringLiteral("<arg>"), QStringLiteral("{name}"));
        routeMedia_ << media;
    };
    const QString kJson = QStringLiteral("application/json");

    // ===== 只读 =====

    s->route(QStringLiteral("/api/v1/health"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest&) {
                 countRequest();
                 return toHttp(api_->health());
             });
    note(QStringLiteral("/api/v1/health"), kJson);

    s->route(QStringLiteral("/api/v1/tags"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->listTags(req.query()));
             });
    note(QStringLiteral("/api/v1/tags"), kJson);

    s->route(QStringLiteral("/api/v1/tags/<arg>"), QHttpServerRequest::Method::Get,
             [this](const QString& name, const QHttpServerRequest&) {
                 countRequest();
                 return toHttp(api_->getTag(name));
             });
    note(QStringLiteral("/api/v1/tags/<arg>"), kJson);

    s->route(QStringLiteral("/api/v1/alarms"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->listAlarms(req.query()));
             });
    note(QStringLiteral("/api/v1/alarms"), kJson);

    s->route(QStringLiteral("/api/v1/alarms/active"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest&) {
                 countRequest();
                 return toHttp(api_->listActiveAlarms());
             });
    note(QStringLiteral("/api/v1/alarms/active"), kJson);

    // ===== 写(要 token) =====

    s->route(QStringLiteral("/api/v1/tags/<arg>/value"), QHttpServerRequest::Method::Post,
             [this](const QString& name, const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->writeTagValue(name, req.body(), authHeader(req)));
             });
    note(QStringLiteral("/api/v1/tags/<arg>/value"), kJson);

    // ===== token =====

    s->route(QStringLiteral("/api/v1/auth/token"), QHttpServerRequest::Method::Post,
             [this](const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->issueToken(req.body()));
             });
    note(QStringLiteral("/api/v1/auth/token"), kJson);

    s->route(QStringLiteral("/api/v1/auth/tokens"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->listMyTokens(authHeader(req)));
             });
    note(QStringLiteral("/api/v1/auth/tokens"), kJson);

    s->route(QStringLiteral("/api/v1/auth/token/revoke"), QHttpServerRequest::Method::Post,
             [this](const QHttpServerRequest& req) {
                 countRequest();
                 return toHttp(api_->revokeToken(req.body(), authHeader(req)));
             });
    note(QStringLiteral("/api/v1/auth/token/revoke"), kJson);

    // ===== G4 · 文档 =====

    s->route(QStringLiteral("/api/v1/openapi.json"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest&) {
                 countRequest();
                 return QHttpServerResponse(
                     QByteArrayLiteral("application/json"),
                     QJsonDocument(qwhmi::rest::openApiDocument())
                         .toJson(QJsonDocument::Compact),
                     QHttpServerResponse::StatusCode::Ok);
             });
    note(QStringLiteral("/api/v1/openapi.json"), kJson);

    s->route(QStringLiteral("/api/v1/docs"), QHttpServerRequest::Method::Get,
             [this](const QHttpServerRequest&) {
                 countRequest();
                 return QHttpServerResponse(
                     QByteArrayLiteral("text/html; charset=utf-8"),
                     qwhmi::rest::openApiHtmlPage(),
                     QHttpServerResponse::StatusCode::Ok);
             });
    note(QStringLiteral("/api/v1/docs"), QStringLiteral("text/html"));

    // 路径不匹配时也给 JSON —— 客户端拿到的是一段 HTML 的话,
    // 它多半会以为"服务端出错了",而不是"你 URL 写错了"。
    // ★ Qt 6.8 的 setMissingHandler 签名是 (context, handler):
    //   context 是 QObject* —— 不给的话连不上线程/生命周期,
    //   handler 必须是 (const QHttpServerRequest&, QHttpServerResponder&)。
    s->setMissingHandler(this, [this](const QHttpServerRequest& req, QHttpServerResponder& responder) {
        countRequest();
        const ApiResponse r = ApiResponse::error(
            404, QStringLiteral("not_found"),
            QStringLiteral("没有这个接口:%1 %2").arg(methodName(req.method()),
                                                   req.url().path()));
        const QByteArray payload =
            QJsonDocument(r.body.toObject()).toJson(QJsonDocument::Compact);
        responder.write(payload, QByteArrayLiteral("application/json"),
                        QHttpServerResponder::StatusCode::NotFound);
    });
}

} // namespace qwhmi::rest

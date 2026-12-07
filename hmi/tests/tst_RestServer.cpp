// ============================================================================
// 阶段 G · G-39(2026-11-13)· tst_RestServer —— REST 端到端(真 socket)
//
// 【这一层在验什么】
//   tst_RestApi 验的是"业务判断对不对";本文件验的是
//   "这些判断有没有真的挂到 HTTP 上" ——
//   路由对不对、状态码传没传出去、Content-Type 对不对、
//   路径参数(/api/v1/tags/{name})通不通。
//
//   ★ 这两件事必须分开验:
//     业务全对但路由没注册 ⇒ 客户端 404,而服务端日志一片安静;
//     路由全对但业务错 ⇒ 请求通了,结果是错的。
//     只验一头,另一种故障照样上线。
//
// 【判据清单】
//   ① 起得来、报得出端口(端口是 0 = 临时端口)
//   ② GET /api/v1/health ⇒ 200 + Content-Type: application/json
//   ③ GET /api/v1/tags ⇒ 200 + JSON
//   ④ GET /api/v1/tags/Speed ⇒ 200(路径参数通了)
//   ⑤ 不存在的路径 ⇒ 404 + 【JSON】(不是 HTML ——
//     客户端拿到 HTML 会以为"服务端崩了",而不是"你 URL 写错了")
//   ⑥ 写接口没带 token ⇒ 401;带对 token ⇒ 200 且值真的变了
//   ⑦ GET /api/v1/openapi.json ⇒ 200 + 能解析的 JSON
//   ⑧ GET /api/v1/docs ⇒ 200 + text/html
//   ⑨ 停掉之后端口不再服务
//   ⑩ HMI_REST_PORT=0 ⇒ 不起服务(这是"关掉这个功能"的开关)
//
// ★ 关于"怎么发请求"
//   本文件用【裸 QTcpSocket + 事件循环】,不用 QNetworkAccessManager ——
//   因为要断言的是【原始 HTTP 报文】(状态行、Content-Type),
//   而 QNAM 会把一些头改掉。
//   ★ 关键:必须跑事件循环,不能阻塞在 waitForReadyRead ——
//     服务端和客户端在同一个线程(整个工程单线程),
//     阻塞等就等于"等自己干活",死锁。
// ============================================================================

#include <QtTest>

#include <QAbstractSocket>
#include <QByteArray>
#include <QDir>
#include <QEventLoop>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>

#include "Variable.h"
#include "VariableManager.h"
#include "auth/ApiTokenStore.h"
#include "auth/Role.h"
#include "auth/UserManager.h"
#include "rest/RestApi.h"
#include "rest/RestServer.h"

using namespace qwhmi::auth;
using namespace qwhmi::rest;

namespace {

struct Reply {
    int status = 0;
    QByteArray body;
    QByteArray contentType;
    QString rawHead;
    bool completed = false;
};

// 发一个裸 HTTP 请求,收一个裸 HTTP 响应。
//
// ★ 必须跑事件循环(loop.exec()):服务端跟客户端在同一个线程。
// ★ 也【不能】只等"对端关闭连接"当完成标志 ——
//   服务端不一定关(keep-alive),那样每次请求都要等满超时,
//   九条用例就是 45 秒。正确做法是按 Content-Length 判"收全了"。
Reply httpExchange(quint16 port, const QByteArray& request) {
    Reply out;
    QTcpSocket* sock = new QTcpSocket;

    QEventLoop loop;
    QByteArray raw;
    bool disconnected = false;

    // 已经收全了吗?(按 Content-Length 判)
    const auto complete = [&raw]() {
        const int sep = raw.indexOf("\r\n\r\n");
        if (sep < 0) return false;
        const QByteArray head = raw.left(sep);
        int contentLength = -1;
        for (const QByteArray& line : head.split('\n')) {
            const QByteArray t = line.trimmed();
            if (t.toLower().startsWith("content-length:")) {
                contentLength = t.mid(15).trimmed().toInt();
                break;
            }
        }
        if (contentLength < 0) return true;    // 没有长度 ⇒ 头到 body 结束就是全部
        return raw.size() - (sep + 4) >= contentLength;
    };

    QObject::connect(sock, &QTcpSocket::readyRead, [&raw, &loop, &complete, sock]() {
        raw += sock->readAll();
        if (complete()) loop.quit();
    });
    QObject::connect(sock, &QTcpSocket::disconnected, [&]() {
        disconnected = true;
        loop.quit();
    });
    QObject::connect(sock, &QTcpSocket::errorOccurred,
                     [&](QAbstractSocket::SocketError) { loop.quit(); });
    // ★ 兜底:5 秒不回就当失败(绝不让测试挂死)
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);

    sock->connectToHost(QHostAddress::LocalHost, port);
    if (!sock->waitForConnected(3000)) {
        sock->deleteLater();
        return out;
    }
    sock->write(request);
    sock->flush();

    // 等"收全"或"对端关闭"
    if (!disconnected) loop.exec();

    raw += sock->readAll();
    sock->close();
    sock->deleteLater();

    // 解析
    const int sep = raw.indexOf("\r\n\r\n");
    if (sep < 0) return out;
    const QByteArray head = raw.left(sep);
    out.body = raw.mid(sep + 4);
    out.rawHead = QString::fromLatin1(head);

    const int eol = head.indexOf("\r\n");
    const QByteArray statusLine = head.left(eol < 0 ? head.size() : eol);
    const QList<QByteArray> parts = statusLine.split(' ');
    if (parts.size() >= 2) out.status = parts.at(1).toInt();

    for (const QByteArray& line : head.split('\n')) {
        const QByteArray t = line.trimmed();
        if (t.toLower().startsWith("content-type:")) {
            out.contentType = t.mid(13).trimmed();
            break;
        }
    }
    out.completed = true;
    return out;
}

QByteArray httpGet(quint16 port, const QByteArray& path,
                   const QByteArray& auth = {}) {
    QByteArray req = "GET " + path + " HTTP/1.1\r\n";
    req += "Host: 127.0.0.1\r\n";
    if (!auth.isEmpty()) req += "Authorization: " + auth + "\r\n";
    req += "Connection: close\r\n\r\n";
    return req;
}

QByteArray httpPost(quint16 port, const QByteArray& path,
                    const QByteArray& body,
                    const QByteArray& auth = {}) {
    QByteArray req = "POST " + path + " HTTP/1.1\r\n";
    req += "Host: 127.0.0.1\r\n";
    req += "Content-Type: application/json\r\n";
    req += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    if (!auth.isEmpty()) req += "Authorization: " + auth + "\r\n";
    req += "Connection: close\r\n\r\n";
    req += body;
    return req;
}

} // namespace

class TestRestServer : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    // ===== 生命周期 =====
    void server_startsAndReportsItsPort();
    void server_stopsAndReleasesThePort();
    void env_portZero_meansDisabled();

    // ===== 只读端点 =====
    void get_health_is200Json();
    void get_tags_is200Json();
    void get_tagByName_works();
    void get_unknownPath_is404Json();

    // ===== 写端点 =====
    void post_write_withoutToken_is401();
    void post_write_withToken_is200();

    // ===== 文档 =====
    void get_openapi_is200Json();
    void get_docs_isHtml();

private:
    QTemporaryDir tmp_;
    VariableManager* vars_ = nullptr;
    UserManager*    users_ = nullptr;
    RestApi*        api_ = nullptr;
    RestServer*     server_ = nullptr;

    QString plainToken_;
};

void TestRestServer::initTestCase() {
    QVERIFY(tmp_.isValid());
    qputenv("HMI_DATA_DIR", tmp_.path().toUtf8());
}

void TestRestServer::cleanupTestCase() {
    qunsetenv("HMI_DATA_DIR");
}

void TestRestServer::init() {
    vars_  = new VariableManager;
    users_ = new UserManager;
    QVERIFY(vars_->addVariable(
        new Variable("Speed", 0x4001, Variable::DataType::Float, Variable::Access::ReadWrite)));
    QVERIFY(users_->addUser(QStringLiteral("op1"), QStringLiteral("pw1"), Role::Operator));

    api_ = new RestApi(vars_, nullptr, nullptr, users_);
    api_->setTokenFilePath(tmp_.path() + QStringLiteral("/api_tokens.json"));

    // 一把能用的 token
    const IssuedApiToken issued = issueApiToken();
    plainToken_ = issued.token;
    ApiToken rec;
    rec.id = QStringLiteral("id-op1");
    rec.userName = QStringLiteral("op1");
    rec.tokenHash = issued.hash;
    rec.salt = issued.salt;
    rec.createdAtMs = 1000;
    api_->setTokensForTesting({rec});

    server_ = new RestServer(api_);
    RestServer::Config cfg;
    cfg.address = QStringLiteral("127.0.0.1");
    cfg.port = 0;          // ★ 0 = 让系统给一个临时端口(测试不能占用固定端口)
    cfg.enabled = true;
    QString err;
    QVERIFY2(server_->start(cfg, &err), qPrintable(err));
}

void TestRestServer::cleanup() {
    delete server_;
    server_ = nullptr;
    delete api_;
    api_ = nullptr;
    delete vars_;
    vars_ = nullptr;
    delete users_;
    users_ = nullptr;
}

// =============================================================================
// ① 生命周期
// =============================================================================

void TestRestServer::server_startsAndReportsItsPort() {
    QVERIFY(server_->isRunning());
    QVERIFY2(server_->port() != 0, "★ 端口必须是真端口(0 = 临时端口没拿到)");
    QVERIFY(server_->baseUrl().contains(QString::number(server_->port())));
}

void TestRestServer::server_stopsAndReleasesThePort() {
    const quint16 port = server_->port();
    server_->stop();
    QVERIFY2(!server_->isRunning(), "★ 停掉之后必须不再是 running");
    QCOMPARE(server_->port(), 0);

    // 端口不再服务
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/health"));
    QVERIFY2(r.status == 0, "★ 停掉之后连不上 —— 端口还在监听就是没停干净");
}

void TestRestServer::env_portZero_meansDisabled() {
    // ★ HMI_REST_PORT=0 = "不起这个服务"(这是关掉这个功能的开关)
    qputenv("HMI_REST_PORT", "0");
    const RestServer::Config cfg = RestServer::configFromEnvironment();
    qunsetenv("HMI_REST_PORT");
    QVERIFY2(!cfg.enabled, "★ HMI_REST_PORT=0 必须表示'不起服务'");
}

// =============================================================================
// ② 只读端点
// =============================================================================

void TestRestServer::get_health_is200Json() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/health"));

    QVERIFY2(r.completed, "★ 没收到完整响应");
    QCOMPARE(r.status, 200);
    QVERIFY2(r.contentType.startsWith("application/json"),
             qPrintable(QStringLiteral("Content-Type 应该是 application/json,实际:%1")
                            .arg(QString::fromLatin1(r.contentType))));
    const QJsonObject o = QJsonDocument::fromJson(r.body).object();
    QCOMPARE(o.value(QStringLiteral("status")).toString(), QStringLiteral("ok"));
}

void TestRestServer::get_tags_is200Json() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/tags"));

    QCOMPARE(r.status, 200);
    const QJsonObject o = QJsonDocument::fromJson(r.body).object();
    QVERIFY2(o.contains(QStringLiteral("items")), "★ 要有 items");
    QCOMPARE(o.value(QStringLiteral("items")).toArray().size(), 1);
}

void TestRestServer::get_tagByName_works() {
    // ★ 路径参数(/api/v1/tags/{name})是 Qt 6.8 才有的能力 ——
    //   6.5 的 QHttpServer 根本没有 <arg> 占位符。
    //   这条红了就说明有人在用低版本的 Qt 语法硬凑,或者路由没注册。
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/tags/Speed"));

    QCOMPARE(r.status, 200);
    const QJsonObject o = QJsonDocument::fromJson(r.body).object();
    QCOMPARE(o.value(QStringLiteral("name")).toString(), QStringLiteral("Speed"));
}

void TestRestServer::get_unknownPath_is404Json() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/nope"));

    QCOMPARE(r.status, 404);
    QVERIFY2(r.contentType.startsWith("application/json"),
             qPrintable(QStringLiteral("★ 404 也要给 JSON —— HTML 会让客户端以为服务端崩了,实际:%1")
                            .arg(QString::fromLatin1(r.contentType))));
    const QJsonObject o = QJsonDocument::fromJson(r.body).object();
    QVERIFY2(o.contains(QStringLiteral("error")), "★ 404 的错误体也要是 {error:{...}}");
}

// =============================================================================
// ⑥ 写端点
// =============================================================================

void TestRestServer::post_write_withoutToken_is401() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port,
        httpPost(port, "/api/v1/tags/Speed/value", "{\"value\":7}"));

    QCOMPARE(r.status, 401);
    QVERIFY(!vars_->findVariable(QStringLiteral("Speed"))->isDirty());
}

void TestRestServer::post_write_withToken_is200() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port,
        httpPost(port, "/api/v1/tags/Speed/value", "{\"value\":7}",
                 "Bearer " + plainToken_.toUtf8()));

    QVERIFY2(r.status == 200,
             qPrintable(QStringLiteral("带 token 写应该 200,实际 %1,响应:%2")
                            .arg(r.status).arg(QString::fromUtf8(r.body))));
    QCOMPARE(vars_->findVariable(QStringLiteral("Speed"))->value().toFloat(), 7.0f);
    QVERIFY(vars_->findVariable(QStringLiteral("Speed"))->isDirty());
}

// =============================================================================
// ⑦ 文档
// =============================================================================

void TestRestServer::get_openapi_is200Json() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/openapi.json"));

    QCOMPARE(r.status, 200);
    QJsonParseError err{};
    const QJsonDocument d = QJsonDocument::fromJson(r.body, &err);
    QVERIFY2(err.error == QJsonParseError::NoError,
             qPrintable(QStringLiteral("OpenAPI 文档必须是合法 JSON:%1").arg(err.errorString())));
    QVERIFY(d.isObject());
    QCOMPARE(d.object().value(QStringLiteral("openapi")).toString(),
             QStringLiteral("3.0.3"));
}

void TestRestServer::get_docs_isHtml() {
    const quint16 port = server_->port();
    const Reply r = httpExchange(port, httpGet(port, "/api/v1/docs"));

    QCOMPARE(r.status, 200);
    QVERIFY2(r.contentType.startsWith("text/html"),
             qPrintable(QStringLiteral("文档页应该是 text/html,实际:%1")
                            .arg(QString::fromLatin1(r.contentType))));
    QVERIFY(r.body.contains("QianWei HMI REST API"));
}

QTEST_MAIN(TestRestServer)
#include "tst_RestServer.moc"

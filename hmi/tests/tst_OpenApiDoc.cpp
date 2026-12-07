// ============================================================================
// 阶段 G · G-40(2026-11-13)· tst_OpenApiDoc —— OpenAPI 3.0 文档(公共层)
//
// 【这一层为什么必须有判据】
//   文档是【客户端唯一的接口依据】。它一旦跟实现对不上,就是两种坏:
//     文档有、实现没有 ⇒ 客户端照文档调,拿到 404,
//                              而服务端日志一片安静("没人调我")
//     实现有、文档没有 ⇒ 客户端根本不知道有这个接口
//   ⇒ 判据里有一条是【把文档里的路径跟服务器【真正注册的路由】逐条比】,
//     不是拿"我以为的清单"跟文档比(那样只是抄一遍自己)。
//
// 【判据清单】
//   ① 是合法的 OpenAPI 3.0 文档(openapi 字段/info/paths/components 齐全)
//   ② 路径参数写成 {name}(跟路由的 <arg> 对得上)
//   ③ 每个 path 至少有一个操作;每个操作都有 responses
//   ④ 写接口:POST + 带 security + 请求体必须有 value
//   ⑤ 只读接口【不带】security(不然文档会骗人说看点位也要 token)
//   ⑥ 查询参数(from/to/limit/level/area)都写在文档里
//   ⑦ 四个主 schema(Tag/AlarmRecord/ActiveAlarm/TokenInfo)都在
//   ⑧ bearerAuth 安全方案是 http/bearer
//   ⑨ 文档【可重复生成且完全一致】(两次生成结果一样)
//   ⑩ 序列化成 JSON 再读回来还是一样(没有 QJsonObject 的怪癖)
//   ⑪ ★ 文档的路径集合 == 服务器注册的路径集合
//   ⑫ HTML 页自带端点清单(不依赖外网),且清单里的路径跟文档对得上
//   ⑬ ★★ 响应对象的形态是对的(媒体类型那一层套着 {"schema": ...})
//   ⑭ ★★ 文档声明的媒体类型 == 服务器【真的】会回的那个
//
// 【负向对照】
//   把 ⑪ 里的"比较"换成"抄一份期望清单"⇒ 这条判据就白写了 ——
//   它的价值就在于：【服务器加了路由而忘了改文档】时,它会红。
//
// ★★ G-41(2026-11-17)补的两条判据,是被【独立的 OpenAPI 校验器】逼出来的 ——
//   ⑬ 这条最贵:在 ⑬ 之前,本文件只查"每个操作都有 responses",
//     而 responses 里的【形态】从来没查过 ——
//     于是文档可以是"内容写得很全,但整份不是合法的 OpenAPI 3.0",
//     独立的校验器会判它不合法,按文档生成出来的客户端也拿不到响应体的类型。
//     ⇒ ⑬ 咬住的正是那个形态(媒体类型那一层必须是 Media Type Object,
//       body 的形状写在它的 schema 字段里)。
// ============================================================================

#include <QtTest>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStringList>

#include "Variable.h"
#include "VariableManager.h"
#include "rest/OpenApiDoc.h"
#include "rest/RestApi.h"
#include "rest/RestServer.h"

using namespace qwhmi::rest;

class TestOpenApiDoc : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();

    // ===== 文档结构 =====
    void doc_isOpenApi3();
    void doc_hasInfoWithTitleAndVersion();
    void doc_pathsUseCurlyBracePlaceholders();
    void doc_everyPathHasOperations();
    void doc_everyOperationHasResponses();
    void doc_hasTheFourMainSchemas();
    void doc_hasBearerSecurityScheme();

    // ===== 具体端点的形状 =====
    void doc_writeEndpoint_isPostSecureAndRequiresValue();
    void doc_readEndpoints_haveNoSecurity();
    void doc_alarms_hasTheFiveQueryParams();
    void doc_tagByName_hasThePathParameter();

    // ===== 稳定性 =====
    void doc_isStableAcrossCalls();
    void doc_survivesJsonRoundTrip();

    // ===== 文档 vs 真实路由 =====
    void doc_paths_matchTheServerRoutes();
    void doc_mediaTypes_matchTheServerRoutes();

    // ===== 响应对象的形态 =====
    void doc_responseMediaTypeObjectsHaveSchema();
    void doc_everyResponseHasDescription();

    // ===== HTML 页 =====
    void html_hasEndpointTable();
    void html_tableListsEveryDocumentedPath();
    void html_hasSwaggerUi();
    void html_isHtml();

private:
    QJsonObject doc() const { return openApiDocument(); }
    QJsonObject paths() const { return doc().value(QStringLiteral("paths")).toObject(); }

    VariableManager* vars_ = nullptr;
    RestApi*        api_  = nullptr;
    RestServer*     server_ = nullptr;
};

void TestOpenApiDoc::initTestCase() {
    vars_ = new VariableManager;
    QVERIFY(vars_->addVariable(new Variable(
        QStringLiteral("Speed"), 0x4001, Variable::DataType::Float,
        Variable::Access::ReadWrite)));

    api_ = new RestApi(vars_, nullptr, nullptr, nullptr);
    server_ = new RestServer(api_);

    RestServer::Config cfg;
    cfg.address = QStringLiteral("127.0.0.1");
    cfg.port = 0;
    cfg.enabled = true;
    QString err;
    QVERIFY2(server_->start(cfg, &err), qPrintable(err));
}

void TestOpenApiDoc::cleanupTestCase() {
    delete server_;
    delete api_;
    delete vars_;
}

// =============================================================================
// ① 文档结构
// =============================================================================

void TestOpenApiDoc::doc_isOpenApi3() {
    const QJsonObject d = doc();
    QVERIFY2(d.contains(QStringLiteral("openapi")), "★ 顶层必须有 openapi 字段");
    QVERIFY(d.value(QStringLiteral("openapi")).toString().startsWith(QStringLiteral("3.0")));
    QVERIFY(d.contains(QStringLiteral("info")));
    QVERIFY(d.contains(QStringLiteral("paths")));
    QVERIFY(d.contains(QStringLiteral("components")));
}

void TestOpenApiDoc::doc_hasInfoWithTitleAndVersion() {
    const QJsonObject info = doc().value(QStringLiteral("info")).toObject();
    QVERIFY2(!info.value(QStringLiteral("title")).toString().isEmpty(), "★ info.title 不能空");
    QVERIFY2(!info.value(QStringLiteral("version")).toString().isEmpty(),
             "★ info.version 不能空 —— 客户端靠它判兼容性");
}

void TestOpenApiDoc::doc_pathsUseCurlyBracePlaceholders() {
    // ★ 路径参数写 {name}(OpenAPI 的写法),
    //   而不是 Qt 路由里的 <arg>(那是实现细节,不该出现在文档里)。
    // ★ paths() 返回的是【临时对象】—— 迭代器不能直接挂在它上面
    //   (语句一结束对象就没了,迭代器变野指针,现场表现是 Qt 内部断言,
    //    跟"文档里有没有 <arg>"八竿子打不着)。先落到一个有名变量里。
    const QJsonObject p = paths();
    for (auto it = p.begin(); it != p.end(); ++it) {
        QVERIFY2(!it.key().contains(QStringLiteral("<arg>")),
                 qPrintable(QStringLiteral("★ 文档路径不该出现 Qt 的 <arg> 占位符:%1").arg(it.key())));
    }
    QVERIFY(p.contains(QStringLiteral("/api/v1/tags/{name}")));
}

void TestOpenApiDoc::doc_everyPathHasOperations() {
    const QJsonObject p = paths();
    QVERIFY(!p.isEmpty());
    for (auto it = p.begin(); it != p.end(); ++it) {
        const QJsonObject item = it.value().toObject();
        QVERIFY2(!item.isEmpty(),
                 qPrintable(QStringLiteral("★ 路径「%1」下面一个操作都没有").arg(it.key())));
        QVERIFY2(item.contains(QStringLiteral("get")) || item.contains(QStringLiteral("post")),
                 qPrintable(QStringLiteral("★ 路径「%1」既没有 get 也没有 post").arg(it.key())));
    }
}

void TestOpenApiDoc::doc_everyOperationHasResponses() {
    const QJsonObject p = paths();
    for (auto it = p.begin(); it != p.end(); ++it) {
        const QJsonObject item = it.value().toObject();
        for (auto opIt = item.begin(); opIt != item.end(); ++opIt) {
            const QJsonObject op = opIt.value().toObject();
            QVERIFY2(op.contains(QStringLiteral("responses")),
                     qPrintable(QStringLiteral("★ %1 %2 没有 responses")
                                    .arg(it.key(), opIt.key())));
            QVERIFY2(!op.value(QStringLiteral("responses")).toObject().isEmpty(),
                     qPrintable(QStringLiteral("★ %1 %2 的 responses 是空的")
                                    .arg(it.key(), opIt.key())));
        }
    }
}

void TestOpenApiDoc::doc_hasTheFourMainSchemas() {
    const QJsonObject schemas = doc()
                                    .value(QStringLiteral("components")).toObject()
                                    .value(QStringLiteral("schemas")).toObject();
    for (const QString& s : {QStringLiteral("Tag"), QStringLiteral("AlarmRecord"),
                             QStringLiteral("ActiveAlarm"), QStringLiteral("TokenInfo")}) {
        QVERIFY2(schemas.contains(s), qPrintable(QStringLiteral("★ 少了 schema:%1").arg(s)));
    }
    // Tag 的字段跟实际 JSON 对不上是最常见的"文档骗人"
    const QJsonObject tag = schemas.value(QStringLiteral("Tag")).toObject();
    const QJsonObject props = tag.value(QStringLiteral("properties")).toObject();
    for (const QString& f : {QStringLiteral("name"), QStringLiteral("value"),
                             QStringLiteral("quality"), QStringLiteral("writable"),
                             QStringLiteral("data_type"), QStringLiteral("address")}) {
        QVERIFY2(props.contains(f), qPrintable(QStringLiteral("★ Tag schema 少了字段:%1").arg(f)));
    }
}

void TestOpenApiDoc::doc_hasBearerSecurityScheme() {
    const QJsonObject schemes = doc()
                                    .value(QStringLiteral("components")).toObject()
                                    .value(QStringLiteral("securitySchemes")).toObject();
    QVERIFY2(schemes.contains(QStringLiteral("bearerAuth")), "★ 少了 bearerAuth");
    const QJsonObject b = schemes.value(QStringLiteral("bearerAuth")).toObject();
    QCOMPARE(b.value(QStringLiteral("type")).toString(), QStringLiteral("http"));
    QCOMPARE(b.value(QStringLiteral("scheme")).toString(), QStringLiteral("bearer"));
}

// =============================================================================
// ④ ⑤ ⑥ 端点形状
// =============================================================================

void TestOpenApiDoc::doc_writeEndpoint_isPostSecureAndRequiresValue() {
    const QJsonObject op = paths()
                               .value(QStringLiteral("/api/v1/tags/{name}/value")).toObject()
                               .value(QStringLiteral("post")).toObject();
    QVERIFY2(!op.isEmpty(), "★ 写端点必须是 post");

    // ★ 要 token 的端点必须在文档里写明 security ——
    //   不写,客户端就以为不用带,现场表现为"照文档写但全是 401"。
    QVERIFY2(op.contains(QStringLiteral("security")),
             "★ 写端点必须声明 security(客户端才知道要带 token)");
    const QJsonArray sec = op.value(QStringLiteral("security")).toArray();
    QVERIFY(!sec.isEmpty());
    QVERIFY(sec.at(0).toObject().contains(QStringLiteral("bearerAuth")));

    // 请求体必须有 value
    const QJsonObject body = op.value(QStringLiteral("requestBody")).toObject();
    QVERIFY2(body.contains(QStringLiteral("content")), "★ requestBody 必须有 content");
    const QJsonObject schema = body.value(QStringLiteral("content")).toObject()
                                   .value(QStringLiteral("application/json")).toObject()
                                   .value(QStringLiteral("schema")).toObject();
    const QJsonArray required = schema.value(QStringLiteral("required")).toArray();
    bool hasValue = false;
    for (const QJsonValue& v : required) {
        if (v.toString() == QStringLiteral("value")) hasValue = true;
    }
    QVERIFY2(hasValue, "★ 写端点的请求体必须把 value 列为必填");
}

void TestOpenApiDoc::doc_readEndpoints_haveNoSecurity() {
    // ★ 只读端点【不带】security ——
    //   带了,文档就在骗人:"看点位也要 token" —— 而实现是不需要的,
    //   客户端可能白白去实现一套登录流程。
    for (const QString& p : {QStringLiteral("/api/v1/health"),
                              QStringLiteral("/api/v1/tags"),
                              QStringLiteral("/api/v1/tags/{name}"),
                              QStringLiteral("/api/v1/alarms"),
                              QStringLiteral("/api/v1/alarms/active"),
                              QStringLiteral("/api/v1/openapi.json"),
                              QStringLiteral("/api/v1/docs")}) {
        const QJsonObject item = paths().value(p).toObject();
        QVERIFY2(!item.isEmpty(), qPrintable(QStringLiteral("★ 文档里没有路径:%1").arg(p)));
        for (auto it = item.begin(); it != item.end(); ++it) {
            QVERIFY2(!it.value().toObject().contains(QStringLiteral("security")),
                     qPrintable(QStringLiteral("★ 只读端点 %1 %2 不该声明 security")
                                    .arg(p, it.key())));
        }
    }
}

void TestOpenApiDoc::doc_alarms_hasTheFiveQueryParams() {
    const QJsonObject op = paths()
                               .value(QStringLiteral("/api/v1/alarms")).toObject()
                               .value(QStringLiteral("get")).toObject();
    const QJsonArray params = op.value(QStringLiteral("parameters")).toArray();
    QSet<QString> names;
    for (const QJsonValue& v : params) names.insert(v.toObject().value(QStringLiteral("name")).toString());

    for (const QString& n : {QStringLiteral("from"), QStringLiteral("to"),
                             QStringLiteral("limit"), QStringLiteral("level"),
                             QStringLiteral("area")}) {
        QVERIFY2(names.contains(n),
                 qPrintable(QStringLiteral("★ 报警端点的查询参数文档里少了「%1」").arg(n)));
    }
}

void TestOpenApiDoc::doc_tagByName_hasThePathParameter() {
    const QJsonObject op = paths()
                               .value(QStringLiteral("/api/v1/tags/{name}")).toObject()
                               .value(QStringLiteral("get")).toObject();
    const QJsonArray params = op.value(QStringLiteral("parameters")).toArray();
    QVERIFY2(!params.isEmpty(), "★ 路径参数必须声明在 parameters 里");
    const QJsonObject p0 = params.at(0).toObject();
    QCOMPARE(p0.value(QStringLiteral("name")).toString(), QStringLiteral("name"));
    QVERIFY2(p0.value(QStringLiteral("in")).toString() == QStringLiteral("path"),
             "★ name 参数的 in 必须是 path");
    QVERIFY2(p0.value(QStringLiteral("required")).toBool(),
             "★ 路径参数是必填的");
}

// =============================================================================
// ⑨ ⑩ 稳定性
// =============================================================================

void TestOpenApiDoc::doc_isStableAcrossCalls() {
    // ★ 两次生成必须【完全一样】——
    //   不一样意味着里面有随机/时间戳之类的,
    //   而客户端会缓存文档做 diff —— 每次都"有变化"等于没法用。
    const QByteArray a = QJsonDocument(doc()).toJson(QJsonDocument::Compact);
    const QByteArray b = QJsonDocument(openApiDocument()).toJson(QJsonDocument::Compact);
    QVERIFY2(a == b, "★ 文档两次生成结果不一致");
}

void TestOpenApiDoc::doc_survivesJsonRoundTrip() {
    const QByteArray raw = QJsonDocument(doc()).toJson(QJsonDocument::Compact);
    QJsonParseError err{};
    const QJsonDocument back = QJsonDocument::fromJson(raw, &err);
    QVERIFY2(err.error == QJsonParseError::NoError,
             qPrintable(QStringLiteral("★ 文档序列化后读不回来:%1").arg(err.errorString())));
    QVERIFY(back.isObject());
    QCOMPARE(back.object().value(QStringLiteral("paths")).toObject().keys(),
             paths().keys());
}

// =============================================================================
// ⑪ 文档 vs 真实路由
// =============================================================================

void TestOpenApiDoc::doc_paths_matchTheServerRoutes() {
    // ★★★ 本文件最有价值的一条。
    //   把【服务器真正注册的路径】跟【文档里的路径】逐条比。
    //   少一条 = 文档骗人(或者路由没注册);
    //   多一条 = 文档说了但根本调不通。
    const QStringList routes = server_->registeredPaths();
    QVERIFY2(!routes.isEmpty(), "★ 服务器一条路由都没注册 —— 这条判据就没意义了");

    // ★ 两个 keys() 是【两个不同的临时对象】——
    //   分别拿它们的 begin()/end() 造 QSet,迭代器根本不属于同一个容器,
    //   结果是野指针(现场表现:在 QSet::insert 里段错误)。
    //   ⇒ 先落到有名变量里。
    const QStringList docKeys = paths().keys();
    const QSet<QString> routeSet(routes.begin(), routes.end());
    const QSet<QString> docSet(docKeys.begin(), docKeys.end());

    for (const QString& d : docSet) {
        QVERIFY2(routeSet.contains(d),
                 qPrintable(QStringLiteral("★ 文档里有「%1」,但服务器没注册这条路由").arg(d)));
    }
    for (const QString& r : routeSet) {
        QVERIFY2(docSet.contains(r),
                 qPrintable(QStringLiteral("★ 服务器注册了「%1」,但文档里没有 —— 客户端根本不知道有它").arg(r)));
    }
    QCOMPARE(docSet.size(), routeSet.size());
}

// =============================================================================
// ⑫ HTML 页
// =============================================================================

void TestOpenApiDoc::html_hasEndpointTable() {
    const QByteArray html = openApiHtmlPage();
    QVERIFY(!html.isEmpty());
    // ★ 自带清单 —— 车间网常常没外网,Swagger UI 加载不出来时页面还得有用
    QVERIFY2(html.contains("端点一览"), "★ HTML 页必须有自带的端点清单");
    QVERIFY(html.contains("<table>"));
}

void TestOpenApiDoc::html_tableListsEveryDocumentedPath() {
    // ★ 清单里【要跟文档一致】—— 两处都写着路径,就会有一处忘了更新。
    const QByteArray html = openApiHtmlPage();
    const QJsonObject p = paths();
    for (auto it = p.begin(); it != p.end(); ++it) {
        if (it.key() == QStringLiteral("/api/v1/openapi.json") ||
            it.key() == QStringLiteral("/api/v1/docs")) {
            continue;   // 这两个在 HTML 里是链接/标题,不进端点表
        }
        QVERIFY2(html.contains(it.key().toUtf8()),
                 qPrintable(QStringLiteral("★ HTML 端点清单里少了「%1」").arg(it.key())));
    }
}

void TestOpenApiDoc::html_hasSwaggerUi() {
    const QByteArray html = openApiHtmlPage();
    QVERIFY2(html.contains("swagger-ui"), "★ 应该挂 Swagger UI");
    QVERIFY(html.contains("/api/v1/openapi.json"));
}

void TestOpenApiDoc::html_isHtml() {
    const QByteArray html = openApiHtmlPage();
    QVERIFY(html.startsWith("<!DOCTYPE html>"));
    QVERIFY(html.contains("</html>"));
}

// =============================================================================
// ⑬ 响应对象的形态(G-41 补)
// =============================================================================

void TestOpenApiDoc::doc_responseMediaTypeObjectsHaveSchema() {
    // ★★★ 本文件最贵的一条 —— 查的是【形态】,不是"有没有"。
    //
    //   OpenAPI 3.0 里 content 的结构是:
    //       "content": { "application/json": { "schema": { ... } } }
    //   媒体类型那一层是【Media Type Object】,body 的形状写在它的 schema 字段里。
    //
    //   ★ 把 schema 直接塞在媒体类型那一层(长成
    //     {"application/json": {"type":"object","properties":{...}}})
    //     不是合法的 Media Type Object ⇒
    //       ① 独立的 OpenAPI 校验器判整份文档【不合法】;
    //       ② 按文档生成出来的客户端拿不到响应体的类型(全是空壳)。
    //
    //   在这条判据之前,本文件只查"每个操作都有 responses" ——
    //   于是"内容写得很全,但整份不是合法 OpenAPI 3.0"完全可以全绿。
    const QJsonObject p = paths();
    for (auto it = p.begin(); it != p.end(); ++it) {
        const QJsonObject item = it.value().toObject();
        for (auto opIt = item.begin(); opIt != item.end(); ++opIt) {
            const QJsonObject op = opIt.value().toObject();
            const QJsonObject responses =
                op.value(QStringLiteral("responses")).toObject();
            for (auto rIt = responses.begin(); rIt != responses.end(); ++rIt) {
                const QJsonObject resp = rIt.value().toObject();
                const QJsonObject content =
                    resp.value(QStringLiteral("content")).toObject();
                for (auto cIt = content.begin(); cIt != content.end(); ++cIt) {
                    const QJsonObject mediaObj = cIt.value().toObject();
                    const QString where = QStringLiteral("%1 %2 → %3 → %4")
                        .arg(it.key(), opIt.key(), rIt.key(), cIt.key());
                    QVERIFY2(mediaObj.contains(QStringLiteral("schema")),
                             qPrintable(QStringLiteral(
                                 "★ %1:媒体类型那一层没有 schema —— body 的形状没地方放"
                                 "(OpenAPI 3.0 要写成 {\"schema\": {...}})").arg(where)));
                    // ★ 媒体类型对象【不能】直接长成 schema 的样子 ——
                    //   这些键属于 Schema Object,不属于 Media Type Object。
                    for (const QString& k : {QStringLiteral("type"),
                                             QStringLiteral("properties"),
                                             QStringLiteral("required"),
                                             QStringLiteral("items"),
                                             QStringLiteral("$ref")}) {
                        QVERIFY2(!mediaObj.contains(k),
                                 qPrintable(QStringLiteral(
                                     "★ %1:媒体类型那一层出现了「%2」—— "
                                     "schema 被直接塞在这一层了(该放进 schema 字段里)")
                                 .arg(where, k)));
                    }
                }
            }
        }
    }
}

void TestOpenApiDoc::doc_everyResponseHasDescription() {
    // OpenAPI 3.0 的 Response Object【必须】有 description。
    // 缺了它,独立的校验器会判这份文档不合法。
    const QJsonObject p = paths();
    for (auto it = p.begin(); it != p.end(); ++it) {
        const QJsonObject item = it.value().toObject();
        for (auto opIt = item.begin(); opIt != item.end(); ++opIt) {
            const QJsonObject responses =
                opIt.value().toObject().value(QStringLiteral("responses")).toObject();
            for (auto rIt = responses.begin(); rIt != responses.end(); ++rIt) {
                const QJsonObject resp = rIt.value().toObject();
                QVERIFY2(resp.contains(QStringLiteral("description")),
                         qPrintable(QStringLiteral("★ %1 %2 → %3 没有 description")
                                    .arg(it.key(), opIt.key(), rIt.key())));
            }
        }
    }
}

// =============================================================================
// ⑭ 文档的媒体类型 vs 服务器真的回的那个(G-41 补)
// =============================================================================

void TestOpenApiDoc::doc_mediaTypes_matchTheServerRoutes() {
    // ★★ 路径对上了、媒体类型对不上,一样是骗人 ——
    //   文档写 application/json、服务器实际回 text/html 时,
    //   按文档写出来的客户端会在【那个端点】上解析就炸,
    //   而别的端点全对 ⇒ 极难排查。
    //   G-41(2026-11-17)在 /api/v1/docs 上抓到过一处。
    const QStringList routes = server_->registeredPaths();
    const QStringList medias = server_->registeredMediaTypes();
    QCOMPARE(routes.size(), medias.size());
    QVERIFY(!routes.isEmpty());

    const QJsonObject p = paths();
    for (int i = 0; i < routes.size(); ++i) {
        const QString route = routes.at(i);
        // ★ 只取基类型("text/html; charset=utf-8" → "text/html")
        const QString actual = medias.at(i).section(QChar(';'), 0, 0).trimmed();

        const QJsonObject item = p.value(route).toObject();
        QVERIFY2(!item.isEmpty(),
                 qPrintable(QStringLiteral("★ 文档里没有路径:%1").arg(route)));

        // 这个路径的【所有操作的所有响应】里声明过的媒体类型
        QStringList declared;
        for (auto opIt = item.begin(); opIt != item.end(); ++opIt) {
            const QJsonObject responses =
                opIt.value().toObject().value(QStringLiteral("responses")).toObject();
            for (auto rIt = responses.begin(); rIt != responses.end(); ++rIt) {
                const QJsonObject content =
                    rIt.value().toObject().value(QStringLiteral("content")).toObject();
                for (auto cIt = content.begin(); cIt != content.end(); ++cIt) {
                    declared << cIt.key();
                }
            }
        }
        QVERIFY2(declared.contains(actual),
                 qPrintable(QStringLiteral(
                     "★ 路由「%1」实际回 %2,文档里声明的媒体类型是 [%3] —— 对不上")
                     .arg(route, actual, declared.join(QStringLiteral(", ")))));
    }
}

QTEST_MAIN(TestOpenApiDoc)
#include "tst_OpenApiDoc.moc"

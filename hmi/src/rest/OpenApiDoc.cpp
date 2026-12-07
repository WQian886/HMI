// ============================================================================
// 阶段 G · G4 · OpenAPI 3.0 文档(公共层)—— 实现
//
// ★ 这个文件的写法:一律"平铺 insert",不用嵌套的 {} 初始化列表。
//   原因很实在:嵌套 5 层括号时数错一个花括号,MSVC 给的是
//   一屏"缺少';'"的语法错误,真正错的那一行反而藏在最后 ——
//   定位一次要数三遍括号(已踩过)。
//   现在每个 helper 只做一件事,调用处一眼能数清层级。
// ============================================================================

#include "rest/OpenApiDoc.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QString>
#include <QStringList>

namespace qwhmi::rest {

namespace {

// ===== schema 小工具 =====

// 一个带类型说明的属性
QJsonObject prop(const QString& type, const QString& desc) {
    QJsonObject o;
    o.insert(QStringLiteral("type"), type);
    if (!desc.isEmpty()) o.insert(QStringLiteral("description"), desc);
    return o;
}

QJsonObject strProp(const QString& desc)  { return prop(QStringLiteral("string"), desc); }
QJsonObject intProp(const QString& desc)  { return prop(QStringLiteral("integer"), desc); }
QJsonObject boolProp(const QString& desc) { return prop(QStringLiteral("boolean"), desc); }

// 任意类型(值可能是数字/布尔/null)—— 只给说明,不给 type
QJsonObject anyProp(const QString& desc) {
    QJsonObject o;
    o.insert(QStringLiteral("description"), desc);
    return o;
}

QJsonObject arrayOfType(const QString& itemType, const QString& desc) {
    QJsonObject items;
    items.insert(QStringLiteral("type"), itemType);
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("array"));
    o.insert(QStringLiteral("items"), items);
    if (!desc.isEmpty()) o.insert(QStringLiteral("description"), desc);
    return o;
}

// 引用 components.schemas 里的一个 schema
QJsonObject refTo(const QString& name) {
    QJsonObject o;
    o.insert(QStringLiteral("$ref"), QStringLiteral("#/components/schemas/") + name);
    return o;
}

// 一个对象 schema(可带 required)
QJsonObject objSchema(const QStringList& required, const QJsonObject& props) {
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("object"));
    if (!required.isEmpty()) {
        o.insert(QStringLiteral("required"), QJsonArray::fromStringList(required));
    }
    o.insert(QStringLiteral("properties"), props);
    return o;
}

// 一个响应体(媒体类型可指定)
//
// ★★★ media 那一层【必须】套一个 {"schema": ...} ★★★
//
//   OpenAPI 3.0 里 content 的结构是:
//       "content": { "application/json": { "schema": { ... } } }
//   —— 媒体类型那一层是【Media Type Object】,body 的形状写在它的 schema 字段里。
//
//   ★ 把 schema 直接塞在媒体类型那一层(写成
//     "content": { "application/json": { "type": "object", "properties": {...} } })
//     是**不合法的**:Media Type Object 没有 type / properties / $ref 这些键,
//     它只有 schema / example / examples / encoding。
//     ⇒ 后果有两层:
//       ① 【独立的 OpenAPI 校验器会判这份文档不合法】——
//          而我们自己的判据只查"有没有 responses",看不出来;
//       ② 按文档生成出来的客户端拿不到响应体的类型(全是空壳)。
//     G-41(2026-11-17)就是被独立的校验器抓到的 —— 详见 docs/现状.md。
QJsonObject respEntryMedia(const QString& media, const QString& desc,
                            const QJsonObject& schema) {
    QJsonObject mediaObj;
    mediaObj.insert(QStringLiteral("schema"), schema);

    QJsonObject content;
    content.insert(media, mediaObj);

    QJsonObject o;
    o.insert(QStringLiteral("description"), desc);
    o.insert(QStringLiteral("content"), content);
    return o;
}

// 一个响应体(媒体类型固定 application/json)
QJsonObject respEntry(const QString& desc, const QJsonObject& schema) {
    return respEntryMedia(QStringLiteral("application/json"), desc, schema);
}

// 错误外壳:{error:{code,message}}
QJsonObject errorEnvelope() {
    QJsonObject errProps;
    errProps.insert(QStringLiteral("code"), strProp(QStringLiteral("稳定的机器可读错误码")));
    errProps.insert(QStringLiteral("message"), strProp(QStringLiteral("人话说明")));

    QJsonObject err;
    err.insert(QStringLiteral("type"), QStringLiteral("object"));
    err.insert(QStringLiteral("properties"), errProps);

    QJsonObject root;
    root.insert(QStringLiteral("error"), err);
    return objSchema(QStringList{QStringLiteral("error")}, root);
}

// 列表外壳:{items:[...], count:n}
QJsonObject listEnvelope(const QString& itemRef) {
    QJsonObject items;
    items.insert(QStringLiteral("type"), QStringLiteral("array"));
    items.insert(QStringLiteral("items"), refTo(itemRef));

    QJsonObject props;
    props.insert(QStringLiteral("items"), items);
    props.insert(QStringLiteral("count"), intProp(QStringLiteral("本次返回的条数")));

    return objSchema(QStringList{QStringLiteral("items"), QStringLiteral("count")}, props);
}

// 一个 query 参数
QJsonObject param(const QString& name, const QString& type,
                  const QString& desc, bool required) {
    QJsonObject schema;
    schema.insert(QStringLiteral("type"), type);

    QJsonObject o;
    o.insert(QStringLiteral("name"), name);
    o.insert(QStringLiteral("in"), QStringLiteral("query"));
    o.insert(QStringLiteral("required"), required);
    o.insert(QStringLiteral("description"), desc);
    o.insert(QStringLiteral("schema"), schema);
    return o;
}

// 一个路径参数(in = path)
//
// ★ 路径参数【必须】声明出来 ——
//   文档里只有 "/api/v1/tags/{name}" 而没有 name 这个参数的话,
//   按文档生成出来的客户端不知道该把哪个值填进 URL,
//   而 Swagger UI 也不会在"Try it out"里给你一个输入框。
QJsonObject pathParam(const QString& name, const QString& type,
                      const QString& desc, bool required = true) {
    QJsonObject schema;
    schema.insert(QStringLiteral("type"), type);

    QJsonObject o;
    o.insert(QStringLiteral("name"), name);
    o.insert(QStringLiteral("in"), QStringLiteral("path"));
    o.insert(QStringLiteral("required"), required);
    o.insert(QStringLiteral("description"), desc);
    o.insert(QStringLiteral("schema"), schema);
    return o;
}

// 一个 JSON 请求体
QJsonObject jsonBody(const QJsonObject& schema, const QString& desc) {
    QJsonObject media;
    media.insert(QStringLiteral("schema"), schema);

    QJsonObject content;
    content.insert(QStringLiteral("application/json"), media);

    QJsonObject o;
    o.insert(QStringLiteral("description"), desc);
    o.insert(QStringLiteral("content"), content);
    o.insert(QStringLiteral("required"), true);
    return o;
}

// 一个 operation(端点)
struct Op {
    QString method;
    QString summary;
    QStringList tags;
    QJsonObject responses;
    QJsonArray parameters;
    QJsonObject requestBody;
    bool secure = false;
};

QJsonObject buildOperation(const Op& op) {
    QJsonObject o;
    o.insert(QStringLiteral("summary"), op.summary);
    o.insert(QStringLiteral("tags"), QJsonArray::fromStringList(op.tags));
    if (!op.parameters.isEmpty()) o.insert(QStringLiteral("parameters"), op.parameters);
    if (!op.requestBody.isEmpty()) o.insert(QStringLiteral("requestBody"), op.requestBody);
    o.insert(QStringLiteral("responses"), op.responses);

    if (op.secure) {
        QJsonObject scheme;
        scheme.insert(QStringLiteral("bearerAuth"), QJsonArray());
        QJsonArray sec;
        sec.append(scheme);
        o.insert(QStringLiteral("security"), sec);
    }
    return o;
}

// 往 paths 里塞一个 path item
void addPath(QJsonObject& paths, const QString& path, const Op& op) {
    QJsonObject operation = buildOperation(op);
    QJsonObject item;
    item.insert(op.method, operation);
    paths.insert(path, item);
}

} // namespace

QJsonObject openApiDocument() {
    // ===== components.schemas =====

    QJsonObject tagProps;
    tagProps.insert(QStringLiteral("name"), strProp(QStringLiteral("点名(唯一)")));
    tagProps.insert(QStringLiteral("display_name"),
                    strProp(QStringLiteral("显示名(首个别名,没有别名就是点名)")));
    tagProps.insert(QStringLiteral("aliases"),
                    arrayOfType(QStringLiteral("string"), QStringLiteral("别名表")));
    tagProps.insert(QStringLiteral("address"), intProp(QStringLiteral("PLC 内地址")));
    tagProps.insert(QStringLiteral("plc_id"), strProp(QStringLiteral("所属 PLC")));
    tagProps.insert(QStringLiteral("data_type"),
                    strProp(QStringLiteral("Bool/Int16/UInt16/Int32/Float")));
    tagProps.insert(QStringLiteral("access"),
                    strProp(QStringLiteral("ReadOnly/ReadWrite")));
    tagProps.insert(QStringLiteral("writable"), boolProp(QStringLiteral("能不能写")));
    tagProps.insert(QStringLiteral("value"),
                    anyProp(QStringLiteral("当前值;无效时为 null")));
    tagProps.insert(QStringLiteral("quality"),
                    strProp(QStringLiteral("Good/Bad/Stale —— 值可不可信")));
    tagProps.insert(QStringLiteral("timestamp"),
                    anyProp(QStringLiteral("ISO8601;无效时为 null")));
    tagProps.insert(QStringLiteral("poll_interval_ms"), intProp(QStringLiteral("轮询周期")));
    tagProps.insert(QStringLiteral("derived"),
                    boolProp(QStringLiteral("是不是派生量(派生量不能直接写)")));
    tagProps.insert(QStringLiteral("range"),
                    anyProp(QStringLiteral("设定范围;没配时为 null")));

    QJsonObject recordProps;
    recordProps.insert(QStringLiteral("alarm_id"), intProp(QStringLiteral("报警 id")));
    recordProps.insert(QStringLiteral("name"), strProp(QStringLiteral("报警名")));
    recordProps.insert(QStringLiteral("level"), intProp(QStringLiteral("0=Info 3=Emergency")));
    recordProps.insert(QStringLiteral("level_name"),
                       strProp(QStringLiteral("Info/Warning/Critical/Emergency")));
    recordProps.insert(QStringLiteral("action"),
                       intProp(QStringLiteral("0=触发 1=确认 2=恢复 3=清除")));
    recordProps.insert(QStringLiteral("action_name"),
                       strProp(QStringLiteral("triggered/acknowledged/recovered/cleared")));
    recordProps.insert(QStringLiteral("at"), anyProp(QStringLiteral("ISO8601")));
    recordProps.insert(QStringLiteral("variable_name"), strProp(QStringLiteral("关联点位")));
    recordProps.insert(QStringLiteral("trigger_value"), strProp(QStringLiteral("触发时的值快照")));
    recordProps.insert(QStringLiteral("threshold"), strProp(QStringLiteral("阈值描述")));
    recordProps.insert(QStringLiteral("user"), strProp(QStringLiteral("谁确认的")));
    recordProps.insert(QStringLiteral("area"),
                       strProp(QStringLiteral("区域;空串 = 未分配")));

    QJsonObject activeProps;
    activeProps.insert(QStringLiteral("id"), intProp(QStringLiteral("报警 id")));
    activeProps.insert(QStringLiteral("name"), strProp(QStringLiteral("报警名")));
    activeProps.insert(QStringLiteral("variable_name"), strProp(QStringLiteral("关联点位")));
    activeProps.insert(QStringLiteral("level"), intProp(QStringLiteral("0=Info 3=Emergency")));
    activeProps.insert(QStringLiteral("level_name"), strProp(QStringLiteral("等级名")));
    activeProps.insert(QStringLiteral("state"),
                       strProp(QStringLiteral("active/acknowledged/cleared")));
    activeProps.insert(QStringLiteral("triggered_at"), anyProp(QStringLiteral("ISO8601")));
    activeProps.insert(QStringLiteral("acknowledged_at"), anyProp(QStringLiteral("ISO8601")));
    activeProps.insert(QStringLiteral("recovered_at"), anyProp(QStringLiteral("ISO8601")));
    activeProps.insert(QStringLiteral("trigger_value"), strProp(QStringLiteral("触发值快照")));
    activeProps.insert(QStringLiteral("threshold"), strProp(QStringLiteral("阈值")));
    activeProps.insert(QStringLiteral("area"), strProp(QStringLiteral("区域")));

    QJsonObject tokenProps;
    tokenProps.insert(QStringLiteral("id"), strProp(QStringLiteral("公开 id")));
    tokenProps.insert(QStringLiteral("created_at"), strProp(QStringLiteral("签发时间")));
    tokenProps.insert(QStringLiteral("expires_at"),
                      anyProp(QStringLiteral("ISO8601;永不过期时为 null")));
    tokenProps.insert(QStringLiteral("revoked"), boolProp(QStringLiteral("是不是已经被吊销")));

    QJsonObject schemas;
    schemas.insert(QStringLiteral("Tag"),
                   objSchema(QStringList{QStringLiteral("name")}, tagProps));
    schemas.insert(QStringLiteral("AlarmRecord"),
                   objSchema(QStringList{QStringLiteral("alarm_id")}, recordProps));
    schemas.insert(QStringLiteral("ActiveAlarm"),
                   objSchema(QStringList{QStringLiteral("id")}, activeProps));
    schemas.insert(QStringLiteral("TokenInfo"),
                   objSchema(QStringList{QStringLiteral("id")}, tokenProps));
    schemas.insert(QStringLiteral("Error"), errorEnvelope());
    schemas.insert(QStringLiteral("TagList"), listEnvelope(QStringLiteral("Tag")));
    schemas.insert(QStringLiteral("AlarmRecordList"),
                   listEnvelope(QStringLiteral("AlarmRecord")));
    schemas.insert(QStringLiteral("ActiveAlarmList"),
                   listEnvelope(QStringLiteral("ActiveAlarm")));
    schemas.insert(QStringLiteral("TokenInfoList"), listEnvelope(QStringLiteral("TokenInfo")));

    QJsonObject bearer;
    bearer.insert(QStringLiteral("type"), QStringLiteral("http"));
    bearer.insert(QStringLiteral("scheme"), QStringLiteral("bearer"));
    bearer.insert(QStringLiteral("description"),
                  QStringLiteral("POST /api/v1/auth/token 拿到的 token"));

    QJsonObject securitySchemes;
    securitySchemes.insert(QStringLiteral("bearerAuth"), bearer);

    QJsonObject components;
    components.insert(QStringLiteral("schemas"), schemas);
    components.insert(QStringLiteral("securitySchemes"), securitySchemes);

    // ===== paths =====

    QJsonObject paths;

    // --- GET /api/v1/health ---
    {
        QJsonObject props;
        props.insert(QStringLiteral("status"), strProp(QStringLiteral("ok")));
        props.insert(QStringLiteral("time"), strProp(QStringLiteral("服务器时间")));
        props.insert(QStringLiteral("tags"), intProp(QStringLiteral("点位总数")));
        props.insert(QStringLiteral("active_alarms"), intProp(QStringLiteral("活动报警数")));
        props.insert(QStringLiteral("write_enabled"),
                     boolProp(QStringLiteral("写接口开没开")));

        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("健康检查");
        op.tags = QStringList{QStringLiteral("system")};
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("正常"),
                                      objSchema(QStringList(), props)));
        addPath(paths, QStringLiteral("/api/v1/health"), op);
    }

    // --- GET /api/v1/tags ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("全部点位");
        op.tags = QStringList{QStringLiteral("tags")};
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("点位列表"), refTo(QStringLiteral("TagList"))));
        addPath(paths, QStringLiteral("/api/v1/tags"), op);
    }

    // --- GET /api/v1/tags/{name} ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("单个点位");
        op.tags = QStringList{QStringLiteral("tags")};
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("点位"), refTo(QStringLiteral("Tag"))));
        op.responses.insert(QStringLiteral("404"),
                            respEntry(QStringLiteral("没有这个点位"), refTo(QStringLiteral("Error"))));
        op.parameters.append(pathParam(QStringLiteral("name"), QStringLiteral("string"),
                                       QStringLiteral("点名")));
        addPath(paths, QStringLiteral("/api/v1/tags/{name}"), op);
    }

    // --- GET /api/v1/alarms ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("报警历史");
        op.tags = QStringList{QStringLiteral("alarms")};
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("报警历史(最新在前)"),
                                      refTo(QStringLiteral("AlarmRecordList"))));
        op.responses.insert(QStringLiteral("400"),
                            respEntry(QStringLiteral("查询参数不合法"),
                                      refTo(QStringLiteral("Error"))));
        op.parameters.append(param(QStringLiteral("from"), QStringLiteral("string"),
                                   QStringLiteral("起始时间(ISO8601 或 13 位毫秒时间戳)"),
                                   false));
        op.parameters.append(param(QStringLiteral("to"), QStringLiteral("string"),
                                   QStringLiteral("结束时间(ISO8601 或 13 位毫秒时间戳)"),
                                   false));
        op.parameters.append(param(QStringLiteral("limit"), QStringLiteral("integer"),
                                   QStringLiteral("最多返回多少条(默认 200,上限 1000)"),
                                   false));
        op.parameters.append(param(QStringLiteral("level"), QStringLiteral("integer"),
                                   QStringLiteral("最低等级(0=Info 3=Emergency)"),
                                   false));
        op.parameters.append(param(QStringLiteral("area"), QStringLiteral("string"),
                                   QStringLiteral("区域;空串 = 只看未分配"),
                                   false));
        addPath(paths, QStringLiteral("/api/v1/alarms"), op);
    }

    // --- GET /api/v1/alarms/active ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("当前活动报警");
        op.tags = QStringList{QStringLiteral("alarms")};
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("活动报警"),
                                      refTo(QStringLiteral("ActiveAlarmList"))));
        addPath(paths, QStringLiteral("/api/v1/alarms/active"), op);
    }

    // --- POST /api/v1/tags/{name}/value ---
    {
        QJsonObject bodyProps;
        bodyProps.insert(QStringLiteral("value"),
                         anyProp(QStringLiteral("要写的值;按点位的数据类型适配")));

        QJsonObject okProps;
        okProps.insert(QStringLiteral("ok"), boolProp(QStringLiteral("恒为 true")));
        okProps.insert(QStringLiteral("tag"), refTo(QStringLiteral("Tag")));

        Op op;
        op.method = QStringLiteral("post");
        op.summary = QStringLiteral("写点位值");
        op.tags = QStringList{QStringLiteral("tags")};
        op.secure = true;
        op.requestBody = jsonBody(
            objSchema(QStringList{QStringLiteral("value")}, bodyProps),
            QStringLiteral("要写的值"));
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("写成功"),
                                      objSchema(QStringList(), okProps)));
        op.responses.insert(QStringLiteral("400"),
                            respEntry(QStringLiteral("值不合法(类型不对/超范围)"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("401"),
                            respEntry(QStringLiteral("没带 token 或 token 不可用"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("403"),
                            respEntry(QStringLiteral("没有写权限"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("404"),
                            respEntry(QStringLiteral("没有这个点位"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("409"),
                            respEntry(QStringLiteral("点位是只读的/派生量,不能写"),
                                      refTo(QStringLiteral("Error"))));
        op.parameters.append(pathParam(QStringLiteral("name"), QStringLiteral("string"),
                                       QStringLiteral("点名")));
        addPath(paths, QStringLiteral("/api/v1/tags/{name}/value"), op);
    }

    // --- POST /api/v1/auth/token ---
    {
        QJsonObject bodyProps;
        bodyProps.insert(QStringLiteral("username"), strProp(QStringLiteral("用户名")));
        bodyProps.insert(QStringLiteral("password"), strProp(QStringLiteral("密码")));
        bodyProps.insert(QStringLiteral("expires_in_seconds"),
                         intProp(QStringLiteral("有效期秒数;不给 = 永不过期,上限 365 天")));

        QJsonObject issuedProps;
        issuedProps.insert(QStringLiteral("token"), strProp(QStringLiteral("明文 token,只在这里出现")));
        issuedProps.insert(QStringLiteral("token_id"), strProp(QStringLiteral("token id")));
        issuedProps.insert(QStringLiteral("user"), strProp(QStringLiteral("用户名")));
        issuedProps.insert(QStringLiteral("role"), strProp(QStringLiteral("角色")));
        issuedProps.insert(QStringLiteral("expires_at"),
                           anyProp(QStringLiteral("ISO8601;永不过期时为 null")));

        Op op;
        op.method = QStringLiteral("post");
        op.summary = QStringLiteral("申请 token");
        op.tags = QStringList{QStringLiteral("auth")};
        op.requestBody = jsonBody(
            objSchema(QStringList{QStringLiteral("username"), QStringLiteral("password")},
                      bodyProps),
            QStringLiteral("用户名 + 密码"));
        op.responses.insert(QStringLiteral("201"),
                            respEntry(QStringLiteral("签发成功"),
                                      objSchema(QStringList(), issuedProps)));
        op.responses.insert(QStringLiteral("400"),
                            respEntry(QStringLiteral("请求体不合法"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("401"),
                            respEntry(QStringLiteral("用户名或密码不对"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("503"),
                            respEntry(QStringLiteral("本实例没有用户管理器"),
                                      refTo(QStringLiteral("Error"))));
        addPath(paths, QStringLiteral("/api/v1/auth/token"), op);
    }

    // --- GET /api/v1/auth/tokens ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("我自己的 token");
        op.tags = QStringList{QStringLiteral("auth")};
        op.secure = true;
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("token 列表"),
                                      refTo(QStringLiteral("TokenInfoList"))));
        op.responses.insert(QStringLiteral("401"),
                            respEntry(QStringLiteral("没带 token 或 token 不可用"),
                                      refTo(QStringLiteral("Error"))));
        addPath(paths, QStringLiteral("/api/v1/auth/tokens"), op);
    }

    // --- POST /api/v1/auth/token/revoke ---
    {
        QJsonObject bodyProps;
        bodyProps.insert(QStringLiteral("token_id"), strProp(QStringLiteral("要吊销的 token id")));

        QJsonObject okProps;
        okProps.insert(QStringLiteral("ok"), boolProp(QStringLiteral("恒为 true")));
        okProps.insert(QStringLiteral("token_id"), strProp(QStringLiteral("被吊销的 token id")));

        Op op;
        op.method = QStringLiteral("post");
        op.summary = QStringLiteral("吊销一把 token");
        op.tags = QStringList{QStringLiteral("auth")};
        op.secure = true;
        op.requestBody = jsonBody(
            objSchema(QStringList{QStringLiteral("token_id")}, bodyProps),
            QStringLiteral("要吊销的 token"));
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("吊销成功"),
                                      objSchema(QStringList(), okProps)));
        op.responses.insert(QStringLiteral("400"),
                            respEntry(QStringLiteral("请求体不合法"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("401"),
                            respEntry(QStringLiteral("没带 token 或 token 不可用"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("403"),
                            respEntry(QStringLiteral("不能吊销别人的 token"),
                                      refTo(QStringLiteral("Error"))));
        op.responses.insert(QStringLiteral("404"),
                            respEntry(QStringLiteral("没有这个 token"),
                                      refTo(QStringLiteral("Error"))));
        addPath(paths, QStringLiteral("/api/v1/auth/token/revoke"), op);
    }

    // --- GET /api/v1/openapi.json / GET /api/v1/docs ---
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("OpenAPI 3.0 文档(本文件)");
        op.tags = QStringList{QStringLiteral("system")};
        QJsonObject docSchema;
        docSchema.insert(QStringLiteral("type"), QStringLiteral("object"));
        docSchema.insert(QStringLiteral("description"),
                         QStringLiteral("整份 OpenAPI 3.0 文档"));
        op.responses.insert(QStringLiteral("200"),
                            respEntry(QStringLiteral("OpenAPI 文档"), docSchema));
        addPath(paths, QStringLiteral("/api/v1/openapi.json"), op);
    }
    {
        Op op;
        op.method = QStringLiteral("get");
        op.summary = QStringLiteral("文档页(自带端点清单,能联网时挂 Swagger UI)");
        op.tags = QStringList{QStringLiteral("system")};
        // ★ 这个端点回的是【HTML】,不是 JSON ——
        //   文档写成 application/json 的话,按文档写出来的客户端
        //   会拿着一段 HTML 去 JSON.parse ⇒ 直接炸。
        //   而且它只在这个端点上炸 —— 别的端点全对,更难查。
        //   G-41(2026-11-17)抓到的就是它。
        op.responses.insert(QStringLiteral("200"),
                            respEntryMedia(QStringLiteral("text/html"),
                                           QStringLiteral("HTML 文档页"),
                                           strProp(QStringLiteral("文档页的 HTML 源码"))));
        addPath(paths, QStringLiteral("/api/v1/docs"), op);
    }

    // ===== 顶层 =====

    QJsonObject info;
    info.insert(QStringLiteral("title"), QStringLiteral("QianWei HMI REST API"));
    info.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
    info.insert(QStringLiteral("description"),
                QStringLiteral("阶段 G · G2/G3/G4。默认只监听 127.0.0.1。"
                               "写接口需要 Bearer token。"));

    QJsonObject server;
    server.insert(QStringLiteral("url"), QStringLiteral("http://127.0.0.1:8080"));
    server.insert(QStringLiteral("description"), QStringLiteral("本机回环"));

    QJsonArray servers;
    servers.append(server);

    QJsonObject doc;
    doc.insert(QStringLiteral("openapi"), QStringLiteral("3.0.3"));
    doc.insert(QStringLiteral("info"), info);
    doc.insert(QStringLiteral("servers"), servers);
    doc.insert(QStringLiteral("paths"), paths);
    doc.insert(QStringLiteral("components"), components);
    return doc;
}

QByteArray openApiHtmlPage() {
    // ★ 纯静态 HTML:不依赖任何外部资源就能显示端点清单。
    //   Swagger UI 用 CDN 引入 —— 车间网常常没外网,加载不出来时
    //   页面仍然有清单可用(见文件头那段说明)。
    const QString html = QStringLiteral(R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<title>QianWei HMI REST API</title>
<style>
 body { font-family: "Microsoft YaHei", system-ui, sans-serif; margin: 2em; color: #222; }
 h1 { font-size: 1.4em; }
 table { border-collapse: collapse; width: 100%; margin-bottom: 2em; }
 th, td { border: 1px solid #ccc; padding: 6px 10px; text-align: left; vertical-align: top; }
 th { background: #f2f2f2; }
 code { background: #f6f6f6; padding: 1px 4px; }
 .m { font-weight: bold; }
 .GET { color: #0a7d28; } .POST { color: #b06000; }
 .note { background: #fff8e1; border-left: 4px solid #f0ad00; padding: 8px 12px; margin-bottom: 1.5em; }
 #swagger-ui { margin-bottom: 2em; }
</style>
</head>
<body>
<h1>QianWei HMI REST API</h1>
<div class="note">
  写接口(POST /api/v1/tags/{name}/value)需要 <code>Authorization: Bearer &lt;token&gt;</code>。
  先用 <code>POST /api/v1/auth/token</code>(用户名 + 密码)换一把。
  OpenAPI 3.0 文档: <a href="/api/v1/openapi.json">/api/v1/openapi.json</a>
</div>

<div id="swagger-ui"></div>

<h2>端点一览</h2>
<table>
<tr><th>方法</th><th>路径</th><th>说明</th><th>要 token</th></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/health</code></td><td>健康检查</td><td>否</td></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/tags</code></td><td>全部点位</td><td>否</td></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/tags/{name}</code></td><td>单个点位</td><td>否</td></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/alarms</code></td><td>报警历史(from/to/limit/level/area)</td><td>否</td></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/alarms/active</code></td><td>当前活动报警</td><td>否</td></tr>
<tr><td class="m POST">POST</td><td><code>/api/v1/tags/{name}/value</code></td><td>写点位值</td><td>是</td></tr>
<tr><td class="m POST">POST</td><td><code>/api/v1/auth/token</code></td><td>申请 token</td><td>否</td></tr>
<tr><td class="m GET">GET</td><td><code>/api/v1/auth/tokens</code></td><td>我自己的 token</td><td>是</td></tr>
<tr><td class="m POST">POST</td><td><code>/api/v1/auth/token/revoke</code></td><td>吊销一把 token</td><td>是</td></tr>
</table>

<h2>例子</h2>
<pre><code># 1. 换 token
curl -X POST http://127.0.0.1:8080/api/v1/auth/token \
     -H "Content-Type: application/json" \
     -d '{"username":"admin","password":"你的密码"}'

# 2. 看点位
curl http://127.0.0.1:8080/api/v1/tags

# 3. 写点位
curl -X POST http://127.0.0.1:8080/api/v1/tags/Speed/value \
     -H "Authorization: Bearer 上一步拿到的 token" \
     -H "Content-Type: application/json" \
     -d '{"value":100}'</code></pre>

<script src="https://unpkg.com/swagger-ui-dist@5/swagger-ui-bundle.js"></script>
<script src="https://unpkg.com/swagger-ui-dist@5/swagger-ui.css"></script>
<script>
  // 联网时挂 Swagger UI;加载不到就只剩上面那份清单(页面照样有用)
  if (typeof SwaggerUIBundle !== 'undefined') {
    window.ui = SwaggerUIBundle({
      url: '/api/v1/openapi.json',
      dom_id: '#swagger-ui',
      deepLinking: true
    });
  }
</script>
</body>
</html>
)HTML");
    return html.toUtf8();
}

} // namespace qwhmi::rest

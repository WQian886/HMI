// ============================================================================
// 阶段 G · G4 · OpenAPI 3.0 文档(公共层)
//
// 文件职责:生成一份 OpenAPI 3.0 文档 + 一个能看它的 HTML 页。
//
// ★ 为什么要自己生成,而不是手写一份 json 文件 =====
//
//   手写的 .json 跟代码【一定会漂】:加了一个端点忘了改文档,
//   文档里就还写着老接口 —— 而客户端是照着文档写的。
//   ⇒ 文档从代码里的【同一批常量】生成,端点名字只有一处。
//     (漂了的代价:现场拿着过期文档调接口,报 404,而"文档说有" ——
//      这种"文档骗人"比没有文档更坏。)
//
// ★ HTML 页为什么自带一份端点清单(不只依赖 Swagger UI) =====
//
//   Swagger UI 要一整套 JS 资源。车间网常常【没有外网】,
//   CDN 引不进来 ⇒ 页面就白屏。
//   ⇒ 页面里有一份【纯 HTML】的端点清单(不依赖任何外部资源),
//     Swagger UI 只是"锦上添花":能加载就显示交互界面,加载不了就只剩清单。
//     两种情况下页面都有用 —— 这比"要么全有要么全无"稳。
//
// 关联:src/rest/RestServer.cpp(路由),src/rest/RestApi.h(判断)
// ============================================================================

#pragma once

#include <QByteArray>
#include <QJsonObject>

namespace qwhmi::rest {

// OpenAPI 3.0 文档
QJsonObject openApiDocument();

// 文档页(HTML,自带端点清单;能联网时额外挂 Swagger UI)
QByteArray openApiHtmlPage();

} // namespace qwhmi::rest

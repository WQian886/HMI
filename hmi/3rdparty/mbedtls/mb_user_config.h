#ifndef MB_USER_CONFIG_H
#define MB_USER_CONFIG_H
/* 可行性验证用:mbedTLS 配置裁剪
 *
 * ① 关掉 PSA —— 3.6.7 的 PSA 内置驱动已经不在库里了(只剩 no_static 包装),
 *    而 open62541 默认走的是 legacy API(MBEDTLS_USE_PSA_CRYPTO 没定义),
 *    那条路径【不需要】PSA。
 * ② 关掉 TLS/Net —— open62541 的安全通道用的是自己的实现(ua_securechannel_crypto.c),
 *    不经过 mbedTLS 的 TLS 栈;开着只会多编一堆用不上的文件,
 *    而且 TLS 1.3 依赖 PSA,关了 PSA 就必须一起关。
 */
#include "mbedtls/mbedtls_config.h"

#undef MBEDTLS_PSA_CRYPTO_C
#undef MBEDTLS_PSA_CRYPTO_STORAGE_C
#undef MBEDTLS_PSA_ITS_FILE_C
#undef MBEDTLS_PSA_KEY_STORE_DYNAMIC
/* 这两个是默认开着的,而且【强制】要求 PSA(见 check_config.h:418)
 *   —— PSA 关了,它们就必须一起关,否则连 include 阶段都过不去。 */
#undef MBEDTLS_LMS_C
#undef MBEDTLS_LMOTS_C

#undef MBEDTLS_SSL_TLS_C
#undef MBEDTLS_SSL_CLI_C
#undef MBEDTLS_SSL_SRV_C
#undef MBEDTLS_SSL_CACHE_C
#undef MBEDTLS_SSL_COOKIE_C
#undef MBEDTLS_SSL_TICKET_C
#undef MBEDTLS_SSL_SESSION_TICKETS
#undef MBEDTLS_NET_C

#endif /* MB_USER_CONFIG_H */

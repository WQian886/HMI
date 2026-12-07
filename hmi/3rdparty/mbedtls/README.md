# mbedTLS 3.6.7 —— open62541 的加密后端

> 阶段 G · G1(2026-11-13)
> 维护人:Wqian + AI 助手

## 这是什么

mbedTLS 的**源码子集**:`include/`(99 个文件)+ `library/`(109 个 `.c`)。
不含 tests / programs / docs / framework —— 那些本项目用不上。

为什么需要它:open62541 的 `UA_ENABLE_ENCRYPTION_MBEDTLS`(Sign / SignAndEncrypt
安全策略)依赖 mbedTLS;open62541 的合并版**不含** mbedTLS 本身。
它的构建脚本是 `find_package(MbedTLS REQUIRED)` —— 我们不用它的构建脚本,
所以 mbedTLS 也得自己带一份。

## 来源与校验

| 项 | 值 |
|---|---|
| 版本 | 3.6.7 |
| 来源 | https://github.com/Mbed-TLS/mbedtls/releases/download/v3.6.7/mbedtls-3.6.7.tar.bz2 |
| 压缩包大小 | 5,473,689 字节 |
| SHA256 | `A7E8BCBEC0E6F761B4AF24F25677626B35F762F68EEF79C08677A363212D11F6`(与官方 `mbedtls-3.6.7-sha256sum.txt` 一致) |
| 许可证 | Apache-2.0(见同目录 `LICENSE`) |

★ **版本必须是 3.6.7,不能用 2.28**:open62541 1.5 用的是 mbedTLS 3.x 才有的
字段名(`cert->MBEDTLS_PRIVATE(sig_md)`),2.28 编不过。

## ★ 唯一的改动:配置裁剪(`mb_user_config.h`)

mbedTLS 用 `MBEDTLS_USER_CONFIG_FILE` 机制让我们在**官方配置之后**覆盖开关。
本仓库的 `mb_user_config.h` 关掉这些:

| 关掉 | 为什么 |
|---|---|
| `MBEDTLS_PSA_CRYPTO_C` 及其存储/ITS/动态密钥库 | 3.6.7 的 PSA 内置驱动已经不在库里了(只剩 `no_static` 包装);open62541 默认走 legacy API(`MBEDTLS_USE_PSA_CRYPTO` 没定义),那条路径**不需要** PSA |
| `MBEDTLS_LMS_C` / `MBEDTLS_LMOTS_C` | 这两个默认开着,而且**强制**要求 PSA(`check_config.h:418`)⇒ PSA 关了它们必须一起关,否则连 include 阶段都过不去 |
| `MBEDTLS_SSL_*`(TLS 栈) | open62541 的安全通道用的是它自己的实现(`ua_securechannel_crypto.c`),不经过 mbedTLS 的 TLS 栈;开着只是白编一堆文件,而且 TLS 1.3 依赖 PSA,关了 PSA 就必须一起关 |
| `MBEDTLS_NET_C` | 同上 |

**没有改任何一行 mbedTLS 的源码** —— 只加了一个我们自己的头文件,
通过 `MBEDTLS_USER_CONFIG_FILE` 挂进去。原始源码与官方 tarball 逐字节一致。

## 编译期注意

★ `MBEDTLS_USER_CONFIG_FILE` 必须**同时**作用在 mbedTLS 和 open62541 两个目标上:
open62541 的头也 include 了 mbedTLS 的头,两边配置不一致 ⇒ 结构体布局不一样
⇒ 玄学崩溃(编译不报错,运行时炸)。

## 用法

```cmake
add_library(hmi_mbedtls STATIC 3rdparty/mbedtls/library/*.c)
target_include_directories(hmi_mbedtls PUBLIC 3rdparty/mbedtls/include 3rdparty/mbedtls)
target_compile_definitions(hmi_mbedtls PUBLIC MBEDTLS_USER_CONFIG_FILE="mb_user_config.h")
```

## 历史

- 2026-11-13:入库(裁剪 PSA/TLS/Net);可行性验证见 `docs/阶段G_回顾.md`

# open62541 v1.5.10 —— OPC UA Server 后端(合并版)

> 阶段 G · G1(2026-11-13)
> 维护人:Wqian + AI 助手

## 这是什么

open62541 官方发布的**合并版(amalgamation)**源码:`open62541.c` + `open62541.h`
两个文件就是全部(头文件 2.8 MB、源文件 20 MB),不需要 CMake、不需要 Python、
不需要联网 —— 构建时零外部依赖。

选合并版而不是"用 upstream 的 CMake 自己编"的理由:
upstream 的构建脚本会去找 mbedTLS、生成节点集、跑 Python 脚本;在 Windows +
MSVC + CI 三方环境下,这几样都要额外伺候。合并版把生成期的东西全部烤进了源码。

## 来源与校验

| 项 | 值 |
|---|---|
| 版本 | v1.5.10 |
| 来源 | https://api.github.com/repos/open62541/open62541/releases/assets/<id>(官方 release 资产) |
| `open62541.c` | 19,935,653 字节,SHA256 `C3262FAA5A847916BBF446A84A92026617DAB0FDCA6DBF740E5D5C46F3C14993` |
| `open62541.h`(原始) | 2,838,161 字节,SHA256 `88C27CA4D5A620F70CE41CEBA89A1022A860460DEFA98F7C961A5130B4C7EBA8` |
| `open62541.h`(打了补丁,入库版) | SHA256 `0A66CA92252A47E09DA9B6DAD064CF9D53A00FBDBA50C7F60A788DD7BE784240` |
| 许可证 | MPL-2.0(见同目录 `LICENSE`) |

## ★ 唯一的改动:Windows 架构补丁

官方 release 资产是**按 POSIX 编的**,头文件第 50 行是:

```c
#define UA_ARCHITECTURE_POSIX
```

本仓库改成:

```c
#define UA_ARCHITECTURE_WIN32
```

**就这一行,别的没动。**

为什么一行就够(2026-11-13 实测,不是猜):
合并版里 Windows 分支本来就在 —— 锁(CRITICAL_SECTION,头文件 450-485 行)、
时钟(合并版 314216-314273 行的 Windows 版内联实现)、事件循环
(`#if defined(UA_ARCHITECTURE_POSIX) || defined(UA_ARCHITECTURE_WIN32)` 守卫)
全都带着。唯独"选哪个架构"这个宏被烤成了 POSIX,于是它去 include `pthread.h`。
改掉它,整个库就落到它本来就写好的 Windows 分支上。

补丁可用 `scripts/patch_open62541_win32.py` 复现(幂等):
它会校验"原始哈希 → 打补丁 → 补丁后哈希",任何一步对不上就报错。

```powershell
python -X utf8 -I scripts/patch_open62541_win32.py --verify
```

## 编译期配置(烤在头文件里,改不了)

| 宏 | 值 | 说明 |
|---|---|---|
| `UA_ENABLE_ENCRYPTION_MBEDTLS` | 开 | ⇒ `UA_ENABLE_ENCRYPTION` ⇒ 有 Sign / SignAndEncrypt |
| `UA_ENABLE_METHODCALLS` | 开 | 方法(阶段 G 的 `GetActiveAlarms` 要用) |
| `UA_ENABLE_SUBSCRIPTIONS` | 开 | 订阅 |
| `UA_ENABLE_DA` / `UA_ENABLE_HISTORIZING` | 开 | 数据访问 / 历史 |
| `UA_ENABLE_JSON_ENCODING` / `UA_ENABLE_XML_ENCODING` | 开 | 编码 |
| `UA_ENABLE_PUBSUB` | 开 | 发布订阅(本项目暂不用) |
| `UA_MULTITHREADING` | 100 | 线程模型 |

## 依赖:mbedTLS

`UA_ENABLE_ENCRYPTION_MBEDTLS` 需要 mbedTLS —— 合并版**不含** mbedTLS
(只含 open62541 自己的 `plugins/crypto/mbedtls/*` 适配层)。
mbedTLS 3.6.7 vendored 在 `../mbedtls/`(Apache-2.0)。

## 用法

```cmake
add_library(hmi_opcua STATIC 3rdparty/open62541/open62541.c)
target_link_libraries(hmi_opcua PUBLIC hmi_mbedtls ws2_32 crypt32 bcrypt advapi32 iphlpapi)
```

★ `ws2_32` 之外的 `iphlpapi` 是**必需的**:合并版里的 UDP 组播连接管理器
调 `GetAdaptersAddresses`(在 `iphlpapi.lib`),漏了它链接期报 LNK2019。

## 历史

- 2026-11-13:入库(打 Windows 架构补丁);可行性验证见 `docs/阶段G_回顾.md`

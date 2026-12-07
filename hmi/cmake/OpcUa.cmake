# ============================================================================
# hmi/cmake/OpcUa.cmake —— 阶段 G · G1 · OPC UA 后端的构建片段
#
# 文件职责:定义两个静态库目标 —— hmi_mbedtls / hmi_opcua。
#   ★【主工程和测试工程共用这一份】
#     hmi/CMakeLists.txt 与 hmi/tests/CMakeLists.txt 是两份独立的 CMake 工程,
#     各自 include 这一份 —— 否则两边编出来的 open62541 配置会漂
#     (最典型的漂:mbedTLS 的 MBEDTLS_USER_CONFIG_FILE 只在一边生效 ⇒
#      两边结构体布局不一样 ⇒ 玄学崩溃,而且【编译期完全无感】)。
#
# 【为什么这两个库不进 hmi_core】
#   hmi_core 是被【每一个】测试目标链接的静态库。
#   open62541 合并版编出来的 .obj 有 20 MB —— 塞进 hmi_core 意味着
#   每个测试目标都要为它付链接代价。
#   ⇒ 单独两个库:链接静态库是【惰性】的 —— 用不到它的目标不会拖进任何
#     open62541 的目标文件,只有真用到 OPC UA 的测试才会付这份代价。
#
# 依赖(为什么这些 .lib 一个都不能少):
#   ws2_32    —— winsock2(open62541 的 TCP 连接管理器)
#   iphlpapi  —— GetAdaptersAddresses(UDP 组播连接管理器)★ 漏了会 LNK2019
#   crypt32   —— 证书(X509)
#   bcrypt    —— 随机数(生成密钥/随机数种子)
#   advapi32  —— 注册表/加密 API
# ============================================================================

set(HMI_OPCUA_3RDPARTY "${CMAKE_CURRENT_LIST_DIR}/../3rdparty")

# ---------------------------------------------------------------- mbedTLS --
file(GLOB HMI_MBEDTLS_SOURCES CONFIGURE_DEPENDS
    "${HMI_OPCUA_3RDPARTY}/mbedtls/library/*.c"
)
if(NOT HMI_MBEDTLS_SOURCES)
    message(FATAL_ERROR
        "找不到 mbedTLS 源码:${HMI_OPCUA_3RDPARTY}/mbedtls/library/*.c —— "
        "3rdparty/mbedtls 没入库?见 hmi/3rdparty/mbedtls/README.md")
endif()

add_library(hmi_mbedtls STATIC ${HMI_MBEDTLS_SOURCES})
# ★ AUTOMOC 关掉:这两个库是纯 C 的第三方代码,没有 Q_OBJECT。
#   开着的话 CMake 会生成一个空的 mocs_compilation.cpp(C++),
#   于是这个"纯 C 库"的链接器语言变成 C++ —— 没必要,
#   而且在只装了 C 编译器的机器上会直接失败。
set_target_properties(hmi_mbedtls PROPERTIES AUTOMOC OFF)
target_include_directories(hmi_mbedtls PUBLIC
    "${HMI_OPCUA_3RDPARTY}/mbedtls/include"
    "${HMI_OPCUA_3RDPARTY}/mbedtls"
)
# ★ 这个宏必须同时作用在 mbedTLS 和 open62541 上:
#   open62541 的头也 include 了 mbedTLS 的头,两边配置不一致 ⇒
#   结构体布局不一样 ⇒ 玄学崩溃(编译不报错,运行时炸)。
# ★ WIN32_LEAN_AND_MEAN:windows.h 会把 winsock.h(v1)拉进来,
#   而 open62541 要的是 winsock2.h —— 两者同时存在会冲突(C2018)。
target_compile_definitions(hmi_mbedtls PUBLIC
    MBEDTLS_USER_CONFIG_FILE="mb_user_config.h"
    WIN32_LEAN_AND_MEAN
    _CRT_SECURE_NO_WARNINGS
)
# 第三方代码的警告不归我们管(W0 = 一律不报);开了 /W4 的话
# 上游几千行代码能刷出几百条警告,把真正的警告埋掉。
target_compile_options(hmi_mbedtls PRIVATE /W0)
set_target_properties(hmi_mbedtls PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)

# ------------------------------------------------------------- open62541 --
add_library(hmi_opcua STATIC
    "${HMI_OPCUA_3RDPARTY}/open62541/open62541.c"
)
set_target_properties(hmi_opcua PROPERTIES AUTOMOC OFF)
target_include_directories(hmi_opcua PUBLIC
    "${HMI_OPCUA_3RDPARTY}/open62541"
)
target_link_libraries(hmi_opcua PUBLIC hmi_mbedtls)
target_compile_definitions(hmi_opcua PUBLIC
    WIN32_LEAN_AND_MEAN
    _CRT_SECURE_NO_WARNINGS
)
target_compile_options(hmi_opcua PRIVATE /W0)
set_target_properties(hmi_opcua PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)

# 系统库:静态库不会自动带上它们,必须显式写出来
target_link_libraries(hmi_opcua PUBLIC
    ws2_32
    iphlpapi
    crypt32
    bcrypt
    advapi32
)

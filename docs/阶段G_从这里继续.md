# 阶段 G · 从这里继续(2026-11-17 收口)

> ★ 本文件的用途:**新会话从这儿接手**,不用先读完整份 `docs/现状.md`(那份 440 KB)。
> 权威细节在 `docs/现状.md` 第七节【G-37】;本文件只给"现在在哪、下一步动什么、怎么自己验"。

## 0. 一句话

阶段 G(**G1** OPC UA Server / **G2-G3** REST API / **G4** OpenAPI 3.0)**代码侧已全部做完**,
两条构建路径(CMake + MSBuild)**第一次同时绿**;
**唯独 UaExpert 的手动验证没做**(这台机器上没装 UaExpert)。

> ★ **2026-11-16 补记(G-39)**:上面"UaExpert 没验"这一条已经不再是"整个协议层没人从外面看过"。
> 收口之后补了一条**独立实现**的交叉验证(`scripts/opcua_indep_check.py`,
> asyncua 当客户端打真的 `hmi.exe`)——
> **它当场抓出一个真 bug**:真实客户端写的报文带源时间戳 ⇒ 我们的服务器把
> **每一次**远程写都拒了(`BadWriteNotSupported`)。
> ⇒ 已修(`accessLevel` 补 `TIMESTAMPWRITE` 位)+ 已补两条判据 + 已做负向对照。
> ⇒ 详见 `docs/现状.md` 第七节【G-39】。

> ★ **2026-11-17 补记(G-41)**:现在**文档**这一侧也有独立裁判了。
> 又补了一条**独立裁判**(`scripts/openapi_contract_check.py`:
> 用 `openapi-spec-validator` 校验整份 OpenAPI 文档,
> 再用 `jsonschema` 把**真程序**的每个响应当场按文档里的 schema 验一遍)——
> **它当场抓出一个真 bug**:我们对外发布的 OpenAPI 文档
> **整份不是合法的 OpenAPI 3.0**(每个响应都把 Schema Object 直接塞在
> 媒体类型那一层)+ `GET /api/v1/docs` 的媒体类型跟真程序对不上。
> ⇒ 已修 + 已补四条判据 + 已加两组负向对照。
> ⇒ 详见 `docs/现状.md` 第七节【G-41】。
> ★ **2026-11-17 补记(G-42)**:现在**独立裁判不会腐烂**了。
> 补了一条命令 `scripts/run_independent_judges.ps1`(一条命令跑完两个裁判)
> + 一条判据 `scripts/check_judge_registry.py`(守"裁判被调用、runner 在 CI 里、
> 退出码 1 当红 2 当黄"),并把 runner 接进了 `.github/workflows/build.yml`。
> ⇒ 顺带统一了两个裁判的退出码语义:**"程序没起来"从 1(缺陷)改成 2(环境没准备好)**。
> ⇒ 详见 `docs/现状.md` 第七节【G-42】。

⚠️ **本轮未 commit、未 push** —— 用户明确要求"先不提交,直接做 G"。
工作区是脏的,分支 `codex/verify-20261029`。

## 1. 现在的状态

| 项 | 值 |
|---|---|
| 分支 | `codex/verify-20261029`(工作区脏,**未提交**) |
| 全套判据 | `ctest` **132 个目标 132 通过**(G-37 收口时 2026-11-16 / 89.59 秒;G-41 修完后 2026-11-17 / 92.51 秒;G-42 修完后 **92~95 秒**,三次实测 94.70 / 92.00 / 92.59) |
| CMake 路径 | ✅ 绿(CI 用的就是它) |
| MSBuild 路径 | ✅ 绿,**Debug / Release 两个配置都 exit=0**(`hmi\x64\Debug\hmi.exe` 26,604,544 字节 / `hmi\x64\Release\hmi.exe` 13,086,720 字节)<br>★ **2026-11-17 重测**:Debug **26,607,616** / Release **13,088,256** —— **字节数不是不变量**(同一天给过两个 Debug 值)⇒ 判据只看 exit=0 + 测试全绿;详见 `docs/现状.md` §六 |
| 阶段 G 验收 | 4 条里 3 条自动化全过 + 1 条(UaExpert)**只做了自动化等价物** |
| **G-39(真实客户端的写)** | ✅ 已修 + 已补判据:真实客户端写带源时间戳 ⇒ 我们以前**每一次写都拒**;修完 PASS,并做过负向对照(去掉那个位 ⇒ 恰好一条判据变红) |
| **独立实现交叉验证** | ✅ `scripts/opcua_indep_check.py`(asyncua 2.1.0 当客户端打真的 `hmi.exe`)⇒ **PASS 12 项** |
| **G-40(失败原因看不见)** | ✅ 已修:本机 `ctest --output-on-failure` 以前对 Qt Test 目标【一个字的失败原因都不给】(Qt 在 Windows 上把重定向后的 stdout 当成"没有控制台" ⇒ 输出走 OutputDebugString ⇒ 全丢)。现在每个 ctest 目标都钉 `QT_ASSUME_STDERR_HAS_CONSOLE=1`,`tst_CtestEnv` 守着它 |
| **G-41(OpenAPI 文档不合规)** | ✅ 已修:整份文档**不是合法的 OpenAPI 3.0**(每个响应都把 Schema Object 直接塞在媒体类型那一层)+ `GET /api/v1/docs` 的媒体类型跟真程序对不上 ⇒ 是用**独立的**校验器抓出来的;已补四条判据(`tst_OpenApiDoc`)+ 两组负向对照 |
| **独立裁判(文档侧)** | ✅ `scripts/openapi_contract_check.py`(openapi-spec-validator + jsonschema 打真的 `hmi.exe`)⇒ **PASS 23 项** |
| **G-42(独立裁判会腐烂)** | ✅ 已修:补 `scripts/run_independent_judges.ps1`(一条命令跑完两个裁判)+ `scripts/check_judge_registry.py`(守"裁判被调用、runner 在 CI 里、退出码 1 当红 2 当黄",ctest 目标 `tst_JudgeRegistry`)+ 接进 `build.yml`;顺带把"程序没起来"的退出码从 1(缺陷)改成 2(环境没准备好);负向对照 5 组收在 `scripts/negctl_judge_registry.py`(ctest 目标 `tst_JudgeRegistryNegCtl`) |
| **CI 模拟(从零)** | ✅ 照抄 CI 四行命令从零编过:主程序 29.1 秒 + 测试 104.4 秒 + `ctest` 130/130(90.9 秒)<br>★ **2026-11-17 又从零跑一遍**(带全部未提交的阶段 G 代码,132 个目标):主程序 28.8 秒 + 测试 106 秒 + `ctest` **132/132,93.24 秒** 全绿 |
| **G-38(vendor 字节)** | ✅ 已修:`.gitattributes` 标 `-text` + 判据改成行尾无关 + 判据自带自检 |
| 第三方件 | `hmi/3rdparty/open62541/`(1.5.10 合并版)+ `hmi/3rdparty/mbedtls/`(3.6.7) |

## 2. 怎么自己验一遍

```powershell
# ① 全套判据(132 个目标)
cd E:\qianwie\hmi
.\build_tests.ps1 -Run

# ② 单跑阶段 G 那几个
.\build_tests.ps1 -Test tst_OpcUaServer -Run
.\build_tests.ps1 -Test tst_RestServer -Run
.\build_tests.ps1 -Test tst_OpenApiDoc -Run
.\build_tests.ps1 -Test tst_OpcUaVendor -Run

# ③ 真程序上的 REST 全链路(起真的 hmi.exe,隔离数据目录)
python -X utf8 -I scripts/rest_smoke.py

# ③-b ★ 用【另一个 OPC UA 实现】打真的 hmi.exe(G-39 就是它抓出来的)
#      ★ 需要先装 asyncua 到一个【空目录】,不要装进全局环境 ★
#      (第三方包是不可信数据 ⇒ 放自己的空目录,脚本写在别的目录,用路径参数指进去)
python -m pip install --target E:\qianwie\hmi\.scratch\asyncua_pkgs asyncua
python -X utf8 -I scripts/opcua_indep_check.py --pkg-dir E:\qianwie\hmi\.scratch\asyncua_pkgs
#      期望:RESULT: PASS —— 12 项全过;退出码 0/1/2

# ③-c ★ 用【另一个 OpenAPI 实现】核对文档 vs 真程序(G-41 就是它抓出来的)
#      ★ 需要先装到一个【空目录】,不要装进全局环境 ★
#      (第三方包是不可信数据 ⇒ 放自己的空目录,脚本写在别的目录,用路径参数指进去)
python -m pip install --target E:\qianwie\hmi\.scratch\oaspec_pkgs openapi-spec-validator jsonschema
python -X utf8 -I scripts/openapi_contract_check.py --pkg-dir E:\qianwie\hmi\.scratch\oaspec_pkgs
#      期望:RESULT: PASS —— 23 项全过;退出码 0/1/2
# ③-d ★ 一条命令跑完两个独立裁判(G-42 就是它抓出来"裁判会腐烂"的)
#      ★ 第三方包由脚本自己装进【空目录】,不用手动 pip ★
#      (加 -SkipInstall 可以跳过安装;退出码 0=全过 / 1=有裁判没过(缺陷) / 2=环境没准备好)
powershell -ExecutionPolicy Bypass -File scripts/run_independent_judges.ps1
#      期望:RESULT: PASS —— 两个独立裁判都过了(别的实现看得懂我们)

# ④ 两条构建路径的同步判据
python -X utf8 -I scripts/sync_vcxproj.py          # 干跑,应报"无缺失 / 无残留"
python -X utf8 -I scripts/check_vcxproj_writeback.py

# ⑤ VS 那条路(hmi\hmi.vcxproj)—— ★ 两个配置都要编
#    Debug 编得过不代表 Release 编得过(2026-11-16 就栽在 C4703 上:
#    /O2 /GL 把一条 /W4 警告升级成了 error)
powershell -ExecutionPolicy Bypass -File .\build_msbuild.ps1

# ⑥ ★ 照抄 CI 从零构建一遍(本地验的是增量,CI 验的是从零 —— 这是两个命题)
#    跑完会重建 build/ 与 build-tests/,再跑一遍全套 ctest
powershell -ExecutionPolicy Bypass -File .\build_ci_sim.ps1
```

> ⚠️ **负向对照脚本是 manual 的,别跟 ctest 并行跑**:
> `scripts/negctl_stage_g_rest.py` / `scripts/negctl_stage_g_opcua.py`
> 要**临时改 C++ 源码再重编** ⇒ 在 ctest 里跑会动工作区、跟并行目标打架。
> 头两行就写着 `# NEGCTL: manual`。
> ★ **例外**:`scripts/negctl_judge_registry.py`(G-42)只改**临时副本**、
> 不碰工作区 ⇒ 它**已经登记进 ctest**(`tst_JudgeRegistryNegCtl`),可以照跑不误。

## 3. 两个服务的环境变量

**REST**(默认 `127.0.0.1:8080`)

| 变量 | 默认 | 说明 |
|---|---|---|
| `HMI_REST_ADDRESS` | `127.0.0.1` | 监听地址 |
| `HMI_REST_PORT` | `8080` | `0` = 不起服务 |

**OPC UA**(默认 `127.0.0.1:4840`)

| 变量 | 默认 | 说明 |
|---|---|---|
| `HMI_OPCUA_ENABLED` | `1` | `0` = 不起服务 |
| `HMI_OPCUA_ADDRESS` | `127.0.0.1` | 监听地址 |
| `HMI_OPCUA_PORT` | `4840` | 端口 |
| `HMI_OPCUA_SECURE` | `0` | `1` = 起 Sign / SignAndEncrypt 端点 |
| `HMI_OPCUA_CERT_DIR` | `appDataDir()/opcua` | 证书目录(跨重启不变) |

**其它隔离口**(长跑 / 冒烟脚本用,全仓库认的唯一一个):
`HMI_DATA_DIR`(数据目录)、`HMI_INSTANCE_KEY`(单实例锁的键)。

## 4. 关键文件地图

```
hmi/src/rest/        RestServer / RestApi / RestAuth / RestQuery / TagDto / AlarmDto / OpenApiDoc
hmi/src/opcua/       OpcUaServer / OpcUaTagBridge / OpcUaValueMap
hmi/src/plc/VariableWriteRequest.h   ★ 所有写通道共用的【唯一】写闸(REST 与 OPC UA 都走它)
hmi/src/auth/ApiTokenStore.{h,cpp}   token 表(哈希 / 可吊销 / 可过期)
hmi/cmake/OpcUa.cmake                ★ 主工程与测试工程【共用】的第三方构建配置
hmi/3rdparty/open62541/              vendor 的合并版(打了 Windows 补丁)
hmi/3rdparty/mbedtls/                vendor 的 mbedTLS(裁剪过的 mb_user_config.h)
scripts/check_opcua_vendor.py        tst_OpcUaVendor 的实现(第三方件静态体检)
scripts/rest_smoke.py                真程序上的 REST 端到端冒烟
scripts/opcua_indep_check.py        ★ 用【独立实现】(asyncua)打真的 hmi.exe —— G-39 就是它抓出来的
scripts/openapi_contract_check.py   ★ 用【独立实现】核对 OpenAPI 文档 vs 真程序 —— G-41 就是它抓出来的
scripts/run_independent_judges.ps1   ★ 一条命令跑完上面两个独立裁判(三档退出码)—— G-42
scripts/check_judge_registry.py      ★ 独立裁判的【登记状态】判据 —— G-42(tst_JudgeRegistry)
scripts/negctl_judge_registry.py     ★ 上面那条判据的负向对照(5 组)—— G-42(tst_JudgeRegistryNegCtl)
scripts/negctl_stage_g_rest.py       阶段 G · REST 负向对照(10 组)
scripts/negctl_stage_g_opcua.py      阶段 G · OPC UA 负向对照(8 组)
```

## 5. 已知没做的六件事(诚实清单)

1. **UaExpert 的手动验证没做** —— 这台机器上没装 UaExpert,本轮也不做 GUI 自动化。
   自动化等价物有两条:
   ① `tst_OpcUaServer`:真的 open62541 客户端连真的服务器,浏览节点树、逐个读点位、写字;
   ② ★ `scripts/opcua_indep_check.py`:**另一个实现**(asyncua)连真的服务器 —— G-39 就是它抓出来的。
   ⇒ 协议层可信(而且从**外面**看过);**UaExpert 的交互体验仍然没人验过**。
2. **`docs/阶段G_Demo.mp4`(录屏)没产出** —— 这台机器上没做屏幕录制。
   替代物是 `scripts/rest_smoke.py`(真程序 + 真 HTTP 的十项检查,退出码 0/1)。
3. **OPC UA 侧没有用户身份认证** —— 写按 Admin 放行(但每一次写都进审计日志)。
   REST 侧才有 Bearer Token。⇒ 要在生产网络上开 OPC UA,得先把身份这一层补上。
4. **OPC UA 只跟一个协议栈对过** —— `tst_OpcUaServer` 是 open62541 客户端连 open62541 服务器
   ⇒ 系统性的编解码错误在两端【一模一样地错】⇒ 那一条覆盖不到。
   已补 asyncua 交叉验证(12 项),但**不是一套完整的互操作测试**。
5. **Swagger UI 的交互没验过** —— `/api/v1/docs` 那页自带一份**端点清单**
   (离线也有用);联网时它会从 CDN 挂 Swagger UI(车间网常常没外网)。
   ⇒ 那一页的**内容**验过(`tst_RestServer` 断言它回 `text/html`;
   `scripts/openapi_contract_check.py` 断言文档本身合法、且跟真程序对得上),
   但**浏览器里的交互**(Try it out / 展开 schema)没人用鼠标点过。
6. **独立裁判在 CI 里【第一次真跑】还没发生过** —— G-42 把 runner 接进了
   `.github/workflows/build.yml`(1 → 红、2 → 黄),但**推远端需要用户许可**
   ⇒ 这一步在真流水线上的表现**还没验过**。
   ⇒ 本机等价物已验:runner 端到端 PASS 12 + PASS 23、退出码 0;
     三条"环境没准备好"路径一律退出码 2。

## 6. 下一笔该做什么

阶段 G 收口后,**下一笔该由 Wqian 定**(不是我能替用户决定的):

| 选项 | 内容 | 大概量级 |
|---|---|---|
| **H 阶段** | 配方 + 报表导出(路线图里剩下的那一格) | 2 周 |
| **回头补改善清单** | `docs/改善清单.md` 里还没销账的条目 | 见那份文件 |
| **把 OPC UA 的身份认证补上** | 阶段 G 留下的最大口子 | 1–2 天 |
| **在别的机器上验一遍** | 跟以前一样:推 `codex/verify-20261029` ⇒ CI run | 需要用户许可推远端 |

> ★ **推远端 / commit / 结束别人的进程 —— 这三件事必须先拿到用户明确许可。**
> 本轮用户只说了"先不提交,直接做 G",所以什么都没推。

## 7. 关联文档

- `docs/现状.md` 第七节【G-37】 —— 阶段 G 的完整施工记录(权威)
- `docs/现状.md` 第七节【G-39】 —— 收口后用**独立实现**交叉验证,抓出的真 bug + 修法 + 判据
- `docs/现状.md` 第七节【G-41】 —— 用**独立裁判**核对 OpenAPI 文档,抓出的真 bug + 修法 + 判据
- `docs/现状.md` 第七节【G-42】 —— 让两个独立裁判**不再腐烂**(一条命令 + 一条判据 + CI 里真跑)
- `docs/优化与改善计划.html` 第 563-581 行 —— 阶段 G 的原始计划与验收标准
- `docs/路线图.md` —— 阶段 G 两行已改成 🟢
- `hmi/CHANGELOG.md` `### ▸ 2026-11-16` —— 本轮的变更摘要
- `docs/阶段G_回顾.md` —— 这一轮的复盘与踩坑清单

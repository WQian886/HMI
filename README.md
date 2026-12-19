# HMI — Qt 工业人机界面(从零手写)

> 个人学习项目:用 Qt 6 / C++17 从零实现工业 HMI(Human-Machine Interface)。
> 不调现成控件库,**手写通信层、协议层、变量层、绑定层、业务层**,目标是理解工业 HMI 的底层原理。

> **状态(基于代码核对;2026-11-17 更新)**:
> - A 工程化基线 ✅ 通过验证(2026-09-11,后补 A2-5/A3 验证)
> - B 用户/权限/审计 ✅ 代码落地
> - C 多协议 ✅ ModbusDriver 落地,S7/EIP 仍 stub(Snap7/libplctag 未真接)
> - D 历史库/曲线/报表/Tag ✅ 代码落地
> - E 画面框架 **🟢 全部完工** — 22 控件 + WYSIWYG 编辑器 + Undo 全覆盖 + 旋转
>   + **复制/粘贴/删除** + **运行时画布**(编辑器存的画面在主画面显示)
>   + **控件自定义底图**(每个控件可配自己的图,矢量层保留在上层),
>   `ctest` 58/58 全绿(E.8 收口时的基线;全套现已 132 个目标)
> - F 🟢 **全部完工**(代码侧 F1-F7 全 ✅ + **联动模板**已做)
>   · **G 🟢 阶段 G 代码侧已做完**(OPC UA Server + REST API + OpenAPI 文档)
>   · H ⬜ 未启动 · I 🟡 打包链路已打通,只差 ISCC
> - **2026-11-16 更新**:`ctest` **130 个目标 130 通过**;本轮做完**阶段 G**:
>   **G1** OPC UA Server(open62541 1.5.10 合并版,vendor 进仓库,`127.0.0.1:4840`)、
>   **G2/G3** REST API(`QHttpServer`,`127.0.0.1:8080`,写端点要 **Bearer Token**)、
>   **G4** OpenAPI 3.0 + Swagger UI;两条构建路径**第一次同时绿**(CMake + MSBuild),
>   且 **Debug / Release 两个配置都 exit=0**(新入口 `build_msbuild.ps1`,默认两个配置都编),
>   详见 `docs/现状.md` 第七节【G-37】。
> - **2026-11-16 追加**:修掉一条【只有 CI 才暴露】的缺陷(**G-38**)——
>   vendor 的字节被 `core.autocrlf` 改了(`tst_OpcUaVendor` 的哈希判据在 CI 上必然红,
>   本机永远绿);新增 `build_ci_sim.ps1`(照抄 CI 的四行命令,在本机【从零】构建一次),
>   详见 `docs/现状.md` 第七节【G-38】。
> - **2026-11-16 再追加**:修掉一条【只有别的实现才看得见】的缺陷(**G-39**)——
>   真实 OPC UA 客户端写的报文**带源时间戳**,而我们的 accessLevel 少了
>   `TIMESTAMPWRITE` 位 ⇒ **每一次远程写都被拒**(`BadWriteNotSupported`)。
>   仓库自己的判据看不见它(`tst_OpcUaServer` 用的 open62541 客户端**不带**源时间戳);
>   是用**另一个实现**(asyncua)打真的 `hmi.exe` 才抓到的
>   ⇒ 新增 `scripts/opcua_indep_check.py`(12 项),详见 `docs/现状.md` 第七节【G-39】。
> - **2026-11-16 再追加**:修掉一条【本机专属】的盲区(**G-40**)——
>   `ctest --output-on-failure` 对 Qt Test 目标【一个字的失败原因都不给】
>   (Qt 在 Windows 上把重定向后的 stdout 当成"没有控制台" ⇒ 输出走 OutputDebugString ⇒ 全丢;
>   Linux/CI 不受影响)。现在每个 ctest 目标都钉 `QT_ASSUME_STDERR_HAS_CONSOLE=1`,
>   详见 `docs/现状.md` 第七节【G-40】。
> - **2026-11-17 再追加**:修掉一条【只有【另一个人】才看得见】的缺陷(**G-41**)——
>   我们对外发布的 OpenAPI 文档**整份不是合法的 OpenAPI 3.0**
>   (每个响应都把 Schema Object 直接塞在媒体类型那一层),加上 `/api/v1/docs`
>   的媒体类型跟真程序对不上(文档写 `application/json`,真程序回 `text/html`)。
>   仓库自己的判据看不见它(那 12 条只查“路径对不对”“有没有 responses”)⇒
>   是用**独立的** OpenAPI 校验器(`openapi-spec-validator`)才抓到的
>   ⇒ 新增 `scripts/openapi_contract_check.py`(23 项)+ `tst_OpenApiDoc` 四条判据,
>   详见 `docs/现状.md` 第七节【G-41】。
> - **2026-11-17 再追加**:让两个**独立裁判**不再腐烂(**G-42**)——
>   之前它们只存在于文档里(要第三方包,而 CI 是"构建期零网络、零 Python"
>   ⇒ 流水线里没它们的位置)⇒ 谁想得起才手动跑一次。
>   现在:一条命令 `scripts/run_independent_judges.ps1` 跑完两个裁判,
>   一条判据 `scripts/check_judge_registry.py` 守着"裁判被调用、runner 在 CI 里、
>   退出码 1 当红 2 当黄",并且 runner 已经接进 `.github/workflows/build.yml`。
>   顺带统一了退出码语义:**"程序没起来"从 1(缺陷)改成 2(环境没准备好)**,
>   免得 CI 上出现假红。现在 `ctest` **132 个目标 132 通过**。
>   详见 `docs/现状.md` 第七节【G-42】。
> - **2026-11-12 更新**:`ctest` **117 个目标 117 通过**(新登记 `tst_VcxprojWriteback`);
>   本轮把**构建入口**修通:preset 原来藏在【被 gitignore 的】`CMakeUserPresets.json` 里
>   ⇒ **新克隆必挂**;工具链路径被抄了 4 遍,现统一到 `scripts/toolchain.ps1`。
> - **2026-11-11 更新**:`ctest` **116 个目标 116 通过**;本轮修掉 **G-31** ——
>   判据跟环境【彻底脱钩】:六条"判据的结论取决于这台机器"的缺陷
>   (扫描范围看**绝对路径** / 判定看**中文** / `.ps1` 的落盘形态没人查 /
>   Q_OBJECT 判据读**工作区** / 45 处 `qputenv` 写在 `initTestCase` 里(全无效) /
>   仓库路径靠"往上爬 6 层"猜 + 端口钉死 1502)+ 一条元缺陷
>   (13 个负向对照只有 1 个进了 ctest ⇒ **既不跑也不说**),
>   详见 `docs/现状.md` 第七节【G-31】。
> - **2026-11-10 更新**:`ctest` **113 个目标 113 通过**;本轮修掉 **G-29**
>   (一条判据扫了整个工作区 ⇒ **本地红 / CI 绿**;顺带发现排除规则
>   把仓库根的 `build.ps1` 也误伤了 —— **正片脚本从来没被扫过**)
>   与 **G-30**(用户管理的「禁用」是**单向**的,而确认框还在骗人
>   "(可后续用密码恢复)";判据还只活在对话框里、拿**显示文本**比角色名),
>   详见 `docs/现状.md` 第七节【G-29 / G-30】。
> - **2026-11-09 更新**:`ctest` **111 个目标 111 通过**;本轮做完 F 阶段最后一项
>   **联动模板** —— 一条报警可配【多步】动作(写变量 / 只记日志),
>   判据搬进公共层 `src/action/ActionTemplate`,
>   详见 `docs/现状.md` 第七节【F 阶段联动模板】。
> - **2026-11-02 更新**:`ctest` **110 个目标 110 通过**;本轮修掉 **G-26**
>   (信息/警告级报警【不再抢停机】)、**G-27**(「当前支持的功能」对话框【说假话】)
>   与 **G-28**(状态迁移表搬进公共层 + 状态迁移【开始留痕】)三处,
>   详见 `docs/现状.md` 第七节【G-26 / G-27 / G-28】。
> - 详见 `docs/现状.md` / `docs/路线图.md` / `hmi/CHANGELOG.md`

已实现:Modbus TCP 通信 · PLC 寄存器轮询 · 变量订阅发布 · 控件双向绑定 ·
阈值报警(4 档 + 确认/恢复)· 报警联动动作 · 工程配置 JSON 存读 ·
**用户权限 + 操作审计)** · **历史曲线 + CSV 导出)** ·
**WYSIWYG 编辑器(多选/对齐/缩放/复制粘贴删除)** · **控件自定义底图** ·
**OPC UA Server** · **REST API(读 + Bearer Token 写)** · **OpenAPI 3.0 文档** ·
**现场只读模式(`--field-mode`)** · **点表 CSV 导入**

---

## 📍 我想…… 就看……

> **这张表是全部文档的唯一入口。找不到东西时回到这里。**

| 我想…… | 看这个 |
|---|---|
| 知道**项目现在做到哪了** | **[`docs/现状.md`](docs/现状.md)** ← 唯一权威(2026-11-17 已对齐到 G-42 收口) |
| 知道**接下来要做什么** | **[`docs/路线图.md`](docs/路线图.md)** ← 唯一权威(v0.2.0 A-I,A/B/D/E/F/G 已完工 → 下一笔该由 Wqian 定:H 阶段做不做) |
| 知道**有哪些代码待修** | [`docs/改善清单.md`](docs/改善清单.md)(30 条逐条复核:真待办剩 3 条) |
| 知道**最近这些 commit 干了啥** | [`hmi/CHANGELOG.md`](hmi/CHANGELOG.md)(含 v0.2.0-rc1) |
| **编译不过 / 环境配置** | [`docs/现状.md` 第六节](docs/现状.md)(环境版本 / 四条构建入口 / **已作废的 ucrt 坑**,2026-11-17 实测) |
| **接着上次的 AI 学习 / 知道我的学习目标** | **[`学习目标与进度.md`](学习目标与进度.md)** ← 给下一个 AI 和未来的我 |
| **AI 说"完成"时该怎么验收** | [`验收经验.md`](验收经验.md)(随身清单 + 缺陷档案) |
| **把程序装到现场只读跑起来** | [`docs/现场部署/部署手册.md`](docs/现场部署/部署手册.md)(`--field-mode` / 点表导入 / 验收清单 / 备份) |
| 搞懂**某个模块怎么运作的** | [`docs/专题/`](docs/专题/) |
| 查**某个 Qt 类怎么用** | [`docs/HMI工程档案.md`](docs/HMI工程档案.md) 的知识卡片索引 |
| 查**换项目也能用的通用知识** | [`docs/通用知识/`](docs/通用知识/) |
| 回顾**当时是怎么想的 / 踩了什么坑** | [`docs/日记/`](docs/日记/) |
| 找**已经过期的旧文档** | [`docs/归档/`](docs/归档/)(只读) |
| 看**最近的 bug 现场** | [`docs/bug图/`](docs/bug图/)(10 张 E.4d bug 截图 + README 索引:现象↔根因↔commit↔回归测试) |

**三份权威文档的分工**:`现状.md` = 现在什么样 ｜ `路线图.md` = 接下来做什么 ｜ `改善清单.md` = 哪里要修

---

## 🎯 项目目标

- 掌握 Qt 核心机制(信号槽、元对象系统、事件循环、控件与布局)
- 手写工业协议栈,理解帧结构而非调库
- 打通「上位机 ↔ PLC」完整链路
- 沉淀一套可复用的自研 HMI 框架

**档位**:能干活(单一项目能跑)｜ **周期**:2.5-3.5 个月,2026-06-11 起

---

## 📚 学习路线(历史快照)

> ⚠ **本表是 2026-08-27 统一编号后的学习路线快照,仅作历史**。
> 2026-09-08 锁定 v0.2.0 商业化路线后,**阶段编号已改为 A–I**,权威路线见
> [`docs/路线图.md`](docs/路线图.md)("接下来做什么"的唯一答案)。
>
> 怎么对得上:
> - 阶段 0–5 = 完成态(本表 ✅)
> - 阶段 6 = 已并入 v0.2.0 的"阶段 A 工程化基线",见 [`hmi/docs/阶段A_工程化基线.md`](hmi/docs/阶段A_工程化基线.md)
> - 阶段 7 / 8+ = 已全部拆解进 v0.2.0 的 A–I 9 阶段(用户权限/多协议/历史库/画面/报警/OPC UA/配方/安装包)

| 阶段 | 内容 | 状态(历史) |
|---|---|---|
| 0 | Qt 热身(窗口、信号槽、元对象系统) | ✅ |
| 1 | 传输层 TCP(超时 + 指数退避重连 + 心跳) | ✅ |
| 2 | 协议层 Modbus RTU/TCP(0x01~0x10 + 异常响应) | ✅ |
| 3 | 变量模型(订阅发布 + 轮询 + 死区) | ✅ |
| 4 | 控件绑定(变量 ↔ UI 双向) | ✅ |
| 5 | 业务层(状态机 + 报警 + 报警联动) | ✅ |
| 6 | 工程文件(JSON 存读) | 🟡 6.5 端到端验收 ⏳ → 转入 v0.2.0 阶段 A |
| 7 | 整合 demo(真 PLC + 24h 长跑 + 截图视频) | ↪️ 见 v0.2.0 阶段 A |
| 8+ | 可选扩展(S7 / 曲线 / 串口 / 多 PLC / 权限) | ↪️ 见 v0.2.0 阶段 B–I |

**下一步该做什么**(2026-11-16 现状):
- ✅ **E 阶段已全部完工** —— 22 控件 + WYSIWYG 编辑器 + 写回 PLC + Undo 全覆盖 + 旋转
  + 复制/粘贴/删除 + 运行时画布 + 控件自定义底图,`ctest` **132 个目标 132 通过**(全绿)。
  **F3"改 JSON 加变量"已实测通过**,顺带修掉 3 个加载诊断缺陷(详见 `docs/现状.md` 第七节)。
  主题 / Lua 已拍板推 v0.3.0。
- **F 阶段已全部做完**(代码侧 F1-F7 + 联动模板);**G 阶段代码侧也已做完**
  (OPC UA Server + REST API + OpenAPI 文档);**下一笔该由 Wqian 定的是 H 阶段(配方 + 报表导出)
  做不做,还是回头补改善清单**。
- 详见 [`docs/现状.md`](docs/现状.md)(唯一权威)/ [`docs/路线图.md`](docs/路线图.md) 和 [`hmi/CHANGELOG.md`](hmi/CHANGELOG.md)。

---

## 🧱 架构(7 层,全部主线程)

```
UI(hmi)                          3 个状态机,唯一出口 updateUi()
业务协调(AlarmManager/ActionManager)
业务执行(ThresholdAlarmChecker/WriteFailChecker)
调度(PollScheduler/WriteScheduler)   100ms tick,唯一的"主动推"
协议(ModbusMaster)                手写,接口对齐 Qt 官方 QModbusClient
传输(TcpClient)                   连接/重连/心跳
数据(Variable/VariableManager)     tag/value/quality/deadband/dirty
配置(Project/JsonSerializer)       JSON 存读
```

Qt signal/slot 是层间唯一的调度机制。详见 [`docs/专题/2026-08-09_调度机制.md`](docs/专题/2026-08-09_调度机制.md)。

---

## 🛠️ 编译与运行

**环境**(2026-11-17 实测):VS 2026 **18.9.12120.119** ｜ Qt 6.8.3 `msvc2022_64` ｜ MSVC v145(`cl` 19.51.36256)｜ Win SDK **10.0.26100.0**(装在 `D:\Windows Kits\10`)

**主路径**:VS 打开 `hmi/hmi.slnx` → 选 `x64 / Debug` → F5

> ⚠ **2026-11-17 实测更正**:原来那条「VS 2026 的 `vcvars64.bat` 漏了 `ucrt`,会报
> `C1083: 无法打开包括文件 "stddef.h"`」**已经复现不了** —— `vcvars64.bat` 跑完后的
> `INCLUDE`/`LIB` **已经含 ucrt**(SDK 在 `D:\Windows Kits\10`)。
> ⇒ **别再去改 `hmi.vcxproj.user`**(它被 gitignore,改了也进不了仓库);
> 真要查就 `echo %WindowsSdkDir%` / `echo %INCLUDE%`,
> 详见 [`docs/现状.md` 第六节](docs/现状.md)。

> ✅ **2026-11-12**:CMake 的 `Qt-Debug` / `Qt-Debug-Alt` / `Qt-Release` 三个 preset
> **在受版本控制的 `hmi/CMakePresets.json` 里**了(原先只在本机那份被 gitignore 的
> `CMakeUserPresets.json` 里 ⇒ 新克隆跑 `build.ps1` 必挂)。
> cmake / ninja / vcvars / Qt 四个路径统一由 **`scripts/toolchain.ps1`** 解析
> (显式覆盖环境变量 → PATH → vswhere → 本机兜底),不再逐字抄在每个脚本里。

> ✅ **2026-10-13 实测更正**:这条「CMakeLists 已过期、以 vcxproj 为准」的旧结论**已经过期了**。
> `CMakeLists.txt` 里 `Binding.cpp` / `WriteScheduler.cpp` **都早已补齐**(第 43/44 行),
> 且 `src/` 下的新文件有 `file(GLOB ... CONFIGURE_DEPENDS)` 兜底捡入;
> `build.ps1`(cmake + Ninja)实测构建出 `hmi.exe` 6.67 MB,`ctest` **67/67 通过**。
> 两条构建路径(vcxproj / cmake)现在都能用 —— **这行是历史记录,不是当前状态**。

**测试**:用 Modbus Slave 模拟器(Windows 桌面软件)验证。

---

## 📁 目录结构

```
HMI/                              ← 仓库根(2026-09-08 从更上层下移至此)
├── README.md                       本文件(唯一入口)
├── LICENSE                         MIT
├── scripts/                        自维护脚本(sync_vcxproj.py + build.cmd + toolchain.ps1)
├── docs/                         ← 所有文档
│   ├── 现状.md                     进度 + 架构 + 约定 + 环境(唯一权威,2026-11-17 对齐)
│   ├── 路线图.md                   接下来做什么(唯一权威,v0.2.0 A–I)
│   ├── 改善清单.md                 代码待修 30 条(已修 22 / 有意否决 3 / 部分修 2 / 真待办 3)
│   ├── 阶段X_从这里继续.md         每个阶段的开干说明
│   ├── 优化与改善计划.html         v0.2.0 完整方案
│   ├── HMI工程档案.md              Qt 知识卡片库
│   ├── 专题/                       模块深挖(调度机制/报警联动/Modbus/schema)
│   ├── 通用知识/                   跨项目可复用
│   ├── bug图/                      10 张 E.4d bug 现场截图 + README 索引
│   ├── 日记/                       按天流水
│   └── 归档/                       过期文档(只读)
└── hmi/                         ← Qt VS 工程根(单层)
    ├── hmi.slnx / hmi.vcxproj / hmi.vcxproj.filters
    ├── hmi.vcxproj.user            VS 本地生成,被 gitignore(不在仓库里)
    ├── main.cpp / hmi.cpp / hmi.h / hmi.ui
    ├── TcpClient · ModbusMaster                传输 + 协议(7 层架构:传输 / 协议)
    ├── Variable · VariableManager              数据(7 层架构:数据)
    ├── PollScheduler · WriteScheduler · Binding 调度 + 绑定
    ├── Alarm · AlarmManager · ThresholdAlarmChecker · WriteFailChecker
    ├── ActionManager                           报警联动
    ├── Project · JsonSerializer                工程文件(7 层架构:配置)
    ├── src/                                  ← 阶段 A–E 代码落地
    │   ├── logging/  crash/  instance/  tray/   A 阶段工程化基线
    │   ├── auth/                                 B 阶段:用户/权限/审计(8 模块 + 8 测试)
    │   ├── drivers/                              C 阶段:ModbusDriver + S7/EIP stub
    │   ├── history/  export/  tag/               D 阶段:历史库 + CSV + 表达式 + Tag
    │   ├── widgets/                              E 阶段控件库(22 控件)
    │   │   ├── base/ControlBase                  E.4d 基类
    │   │   └── 22 控件(Label/Number/Bar/Gauge/Led/Button/Pipe/Valve/Pump/Motor/Tank/...)
    │   └── editor/                               E 阶段编辑器(✅ 完工)
    │       ├── PropertySheet · PropertyChangeCommand  E.2 反射驱动 + undo
    │       ├── GeometryChangeCommand                   对齐/等尺寸的 undo(9 动作)
    │       ├── ControlListCommand                      复制/粘贴/删除的 undo(存 JSON 快照)
    │       ├── RuntimeCanvas                           运行时画布(主画面显示工程里的控件)
    │       ├── SizeEditor · PositionEditor             E.4c 复合编辑器
    │       ├── PaletteWidget                          E.4a 调色板
    │       ├── ResizeHandleItem · GroupHandleItem     E.4b 多选 handle
    │       ├── SelectionFrameItem                    E.4d 选中框
    │       └── EditorMainWindow                      E.2/E.4d 主窗口
    ├── installer/hmi.iss                       A/I 阶段:Inno Setup 安装包
    ├── tests/                                  A–I 阶段:单元测试(132 个 ctest target + 自带 CMakeLists)
    ├── docs/阶段A_工程化基线.md                A 阶段:验证步骤
    ├── .clang-tidy / .clang-format             A 阶段:静态分析
    ├── .github/workflows/build.yml             A 阶段:CI
    └── CHANGELOG.md                            v0.1.0 + v0.2.0-rc1 变更日志
```

**VS 主打开路径**:仓库根 → `hmi/hmi.slnx`(单层,不是嵌套)
**cmake 构建路径**:`.\build.ps1`(preset `Qt-Debug`)→ `hmi/out/build/debug`;
CI 那条是仓库根 `cmake -S hmi -B build`(CMakeLists.txt 2026-09-08 已升级为 GLOB_RECURSE)
**单测路径**:`.\build_tests.ps1 -Run` → `hmi/tests/build_ninja`

---

## 📄 License

MIT — 随便用、改、卖,保留原作者声明即可。

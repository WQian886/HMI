# CHANGELOG

> ★ 2026-11-12:原先 19 段同名 `## [Unreleased]` 已合并成【一个】`## [Unreleased]`,
> 段落之间用 `### ▸ <日期>` 分隔 —— 正文一字未删、未移、未改,只动了标题层级。
>
> 最后核对：**2026-11-17**（本轮：**G-42** —— 让两个**独立裁判**不再腐烂：
> 它们要第三方包，而 CI 的"构建期零网络、零 Python"里本来没有它们的位置
> ⇒ 它们只存在于文档里 ⇒ 裁判自己坏了（依赖升级、接口变了）没人知道；
> ⇒ 补一条命令 `scripts/run_independent_judges.ps1`（一条命令跑完两个裁判）
> + 一条判据 `scripts/check_judge_registry.py`（守"裁判被调用、runner 在 CI 里、
> 退出码 1 当红 2 当黄"，ctest 目标 `tst_JudgeRegistry`；
> 它的负向对照 5 组收在 `scripts/negctl_judge_registry.py`，
> 登记成 `tst_JudgeRegistryNegCtl` —— 它只改临时副本，不碰工作区）
> + 把 runner 接进 `.github/workflows/build.yml`；
> 顺带统一退出码语义（"程序没起来"从 1=缺陷 改成 2=环境没准备好）——
> 不然 CI 上"Qt DLL 没找到"就是一条**假红**；
> 全套重跑：**132/132**（92~95 秒 —— 三次实测 94.70 / 92.00 / 92.59）；
> runner 端到端 **PASS 12 + PASS 23**（退出码 0）；
> 负向对照 **5 组**全部按预期变红；
> ⚠️ 本轮**未 commit、未 push**（用户明确要求"先不提交，直接做 G"）；
> ★ 同日上一轮：**2026-11-17**（**G-41** —— 我们对外发布的 OpenAPI 文档
> **整份不是合法的 OpenAPI 3.0**（每个响应都把 Schema Object 直接塞在
> 媒体类型那一层）+ 一个端点的媒体类型对不上（`/api/v1/docs` 回的是 HTML）；
> 是用**独立的** OpenAPI 校验器（`openapi-spec-validator`）当场抓出来的 ⇒
> 已修 + 已补四条判据 + 已加两组负向对照；
> 全套重跑：**130/130**（92.51 秒）；`scripts/openapi_contract_check.py` **PASS 23 项**；
> ⚠️ 本轮**未 commit、未 push**（用户明确要求“先不提交，直接做 G”）；
> ★ 上一轮：**2026-11-16**（**G-37** —— 阶段 G 收口：**G1 OPC UA Server**
> （open62541 1.5.10 合并版 vendor 进仓库）+ **G2/G3 REST API**（读 + Bearer Token 写）
> + **G4 OpenAPI 3.0 / Swagger UI**；★ **两条构建路径第一次同时绿**
> —— CMake `ctest` **130/130**（89.59 秒）+ MSBuild `hmi.vcxproj`
> **Debug / Release 两个配置都 exit=0**；
> 负向对照：阶段 G **16 组**（REST 8 + OPC UA 8），全部按预期变红；
> 还原后源文件【逐字节一致】（SHA256 对得上）；
> ⚠️ 本轮**未 commit、未 push**（用户明确要求“先不提交，直接做 G”）；
> ★ 上一轮：**2026-11-11**（**G-31** —— 判据跟环境【彻底脱钩】：
> 六条"判据的结论取决于这台机器"的缺陷 —— 扫描范围看**绝对路径**（仓库住在
> `build*` 祖先目录下 ⇒ 整仓扫不到、还报绿）/ 判定看**中文**（控制台代码页
> 一变、同一份仓库结论相反）/ `.ps1` 的**落盘形态**从来没有任何东西执行过 /
> Q_OBJECT 判据读**工作区**（结论取决于本地状态）/ 45 处 `qputenv` 写在
> `initTestCase` 里 ⇒ **全是无效的**（平台早就选好了）/ 仓库路径靠"往上爬
> 6 层"猜 + 端口钉死 1502；**元缺陷**：13 个负向对照只有 1 个进了 ctest，
> CI 里 "negctl" 出现 **0 次** ⇒ **既不跑也不说**）；
> 全套重跑：**116/116**（76.59 秒）—— 113 个 + 新增 3 个脚本类目标
> （`tst_Ps1Encoding` / `tst_NegctlRegistry` / `tst_CtestEnv`）；
> 负向对照：G-29 **5 组** + G-31 **4 组**，全部按预期变红；
> 还原后源文件【逐字节一致】（SHA256 对得上）；
> ★ 上一轮：**2026-11-10**（**G-29** —— 一条判据扫了整个工作区 ⇒ **本地红 / CI 绿**；
> **G-30** —— 用户管理的「禁用」是**单向**的，而确认框还在骗人"(可后续用密码恢复)"；
> 判据还只活在对话框里、拿**显示文本**比角色名）；
> 全套重跑：**113/113**（85.74 秒）—— 112 个 + 新增 `tst_UserManagementDialog`；
> 负向对照：G-29 **3 组** + G-30 **5 组**，全部按预期变红；
> 还原后源文件【逐字节一致】（SHA256 对得上）；
> ★ **CI run #24 113/113 全绿**（`codex/verify-20261029` @ `6e4d611`，**带本轮 G-29 + G-30 全部修复**，2026-11-10，145.86 秒）
> ⇒ 这一版在**别的机器**上验过一遍；
> ★ 上一轮：**2026-11-09**（**F 阶段收尾 —— 联动模板** —— 一条报警可配【多步】动作，
> 判据搬进公共层 `src/action/ActionTemplate`）；
> 全套重跑：**111/111**（73.30 秒）—— 110 个 + 新增 `tst_ActionTemplate`（24 条）；
> 负向对照：**6 组**全部按预期变红（基线绿 / 六组全红 / 还原后绿 / 三个源文件 SHA256 逐字节一致）；
> ★ 本轮**逐个提交**也验过：`047a3de`（F 联动模板）单独 checkout → 全套 **111/111**（70.27 秒）
> —— 目标数阶梯 110→111 跟新增的测试目标对得上；
> ★ **CI run #22 111/111 全绿**（`codex/verify-20261029` @ `fdd6bb7`，2026-11-10，120.26 秒）
> ⇒ 这一版在**别的机器**上验过一遍；
> ★ **CI run #23 111/111 全绿**（`codex/verify-20261029` @ `dbdd3e9`，**纯文档**、与 run #22 同一份代码，2026-11-10，117.15 秒）；
> ★ 上一轮：**2026-11-02**（**G-26 + G-27 + G-28** 三条已修 —— 同一个形状：**主画面逻辑零覆盖**；
> 全套重跑：**110/110**（70.04 秒）—— 106 个 + 新增 4 个目标：
> `tst_AlarmTriggerPolicy`（8 条）/ `tst_CapabilityReport`（6 条）/ `tst_StateMachinePolicy`（11 条）/ `tst_ValueCoercion`（13 条 —— 补 `util/ValueCoercion` 一直缺的通用规则矩阵）；
> 负向对照：G-26 **2 组** + G-27 **3 组** + G-28 **5 组**，**全部按预期变红**；
> ★ 本轮**逐个提交**也各验过一遍：`79d5b23`（G-26）单独 checkout → 全套 **107/107**（80.64 秒）、
> `0d3ca02`（G-27）→ **108/108**（78.99 秒）、`6820b17`（G-28）→ **109/109**（70.20 秒）、
> `311baa7`（ValueCoercion 覆盖补齐）→ **110/110**（70.04 秒）
> —— 目标数阶梯 107→108→109→110 跟每步新增的测试目标对得上；
> 进程级 E2E **两轮** 4 分钟（真 socket）：Critical ⇒ 抢停机 74 行 / 不抢停机 0 行 /
> **进 Fault 的状态迁移 1 条**；Warning ⇒ 抢停机 **0** 行 / 不抢停机 73 行 /
> **进 Fault 的状态迁移 0 条** —— 两轮联动与写出去的值**全对**；
> ★ 本轮还挖出一条**判据自己骗自己**的假绿（"0 条进 Fault"在通路坏掉时恒真）
> ⇒ 补了阳性对照判据 **J13a**；
> ⚠️ 本轮**还没在 CI 上验过**（未推远端）；
> ★ 上一轮：**2026-10-30**（全仓体检 ⇒ **G-19 ~ G-25** 七条已修；
> ⚠️ 其中 **G-19 推翻了我自己的一个 P0 结论** —— 探针 `tst_QtReentryProbe` 实测
> **Qt 6.8.3 不会重入自定义消息处理器** ⇒ "日志打不开就死锁"那条链**不成立**，G-19 降为 **P2**）
> 全套重跑：**106/106**（78.57 秒）—— 99 个 + 新增 7 个目标：
> `tst_DerivedVariable`（13 条）/ `tst_ModbusRequestParser` / `tst_ControlWriteRejection` /
> `tst_LoggingFileUnavailable` / `tst_QtReentryProbe` / `tst_ExpressionParserLimits`（14 条）/
> `tst_SingleInstanceMessage`（5 条）；
> 负向对照：G-19 / G-20 / G-21 / G-22 各 1 个 + G-23 5 个 + G-24 7 组 + G-25 1 个变异，
> **全部按预期变红**（G-24 那 7 组里有 **2 组是进程直接爆栈死掉**，不是断言失败）；
> **CI run #21**（`codex/verify-20261029` @ `bbef7db`，**带全部修复**）：
> **104/104 全绿、115.04 秒**（`build-windows: success`）
> ⇒ 修复版第一次在**别的机器**上验过一遍；
> ★ 本地也是**逐个提交**验的：6 个提交每个单独 checkout → `ninja -j 2` → 全套 ctest，
> **6/6 全绿**（101 / 102 / 103 / 103 / 104 / 104 个目标，用例数阶梯跟每步新增的测试目标对得上）；
> ★ 本轮 G-24 / G-25 也**逐个提交**验过：`67e9688`（G-24）单独 checkout → 全套 **105/105**
> （79.31 秒）、`03de269`（G-25）单独 checkout → 全套 **106/106**（77.05 秒）
> —— 目标数阶梯 105→106 跟新增的测试目标对得上；
> ★ 顺带挖出 `tst_PollSchedulerDerived` 一条**假绿**用例
> （`speed->setValue(3)` 传 `int` 给 `Int16` 变量，被 `setValue` 的类型校验**拒收**
> ⇒ 源变量从头到尾没值 ⇒ `QCOMPARE(after, before)` **恒真**
> ⇒ 那条"盯值不被寄存器顶掉"的用例**从写下来那天起就没在测它声称在测的东西**）
> 上一轮：**99/99**（`tst_Trend` 里多了一条断言函数
> `realtimePoint_isNeverDroppedAtWindowEdge`，**ctest 目标数仍是 99**）；
> 该用例单跑 **100 次 0 红**；负向对照（把带 bug 的生产代码装回去）**20/20 红**、
> 且掉点位置随机（第 1、2、6…189 次不等）⇒ 竞态坐实；
> CI run #20（`codex/verify-20261029` @ `0655e4b`，**带修复**）：**99/99 全绿、119.17 秒**
> ⇒ 修复版第一次在别的机器上、且是在"机器正忙"（最容易红）的条件下验过；
> 上一轮 **99/99、71.43 秒**（SOAK-W 写侧闸整体重做 + BUGFIX-E3 修完
> ——98 个 + 新增 `tst_WriteStatsFormat`（9 条断言,两方契约 + 负向对照）；
> 上一轮 **98/98、70.72 秒**（BUGFIX-E1/E2 修完【写被读饿死】+【断线时在途请求被静默丢弃】后）；
> ——97 个 + 新增 `tst_ModbusWriteQueue`（11 条用例）；
> 上一轮 97/97、64.78 秒（G-16 修完轮询回包覆盖联动值的洞之后）；
> 同日晚些时候补完【现场级验证】(短跑判据升级 + 现场级反例)后再跑一次：**97/97、64.78 秒**；
> 基于代码核对：`ctest` **97 个目标 97 通过**
> ——96 个 + 新增 `tst_ActionWrite`，本次重跑 97/97、70.22 秒；
> ⚠️ 同日另一次全套跑时 `tst_Trend` 偶发红过 1 次（单独 30 连跑 0 失败），
> 当年记的是"既有的时序偶发"—— **2026-10-30 结案:是 `TrendWidget` 的 1 毫秒竞态(G-18)**，
> 详见 `docs/现状.md` 第七节【G-18】；
> 上一轮 96 个是 65.96 秒
> ——95 个 + 新增 `tst_AlarmTablePresenter`（19 条用例）；
> 再上一轮 95 个是 72.39 秒
> ——原 93 个 + 新增 `tst_QObjectDetection` / `tst_QObjectNegCtl` 两条；
> 10-21 那次记的 91 是旧数,10-23 上午 92/92,加了
> `tst_ThrottleNotAnError` 后为 93/93；
> 原先唯一红的 `tst_ProjectMultiPlc` 已修；`hmi.exe` 编于
> `out/build/debug2`；**MSBuild 那条路也真编过一次**（`x64\Debug\hmi.exe`,
> moc 产物 76→71,0 字节空文件清零））

## [Unreleased]

### ▸ 2026-12-16
### feat(field): 现场只读模式 `--field-mode` + 点表导入入口 + 现场部署文档

★ 背景:准备把程序以【只读监控】的方式装到自家现场(不写 PLC、不承担安全功能)。
  查代码发现两条"能往 PLC 写"的路在只读部署下仍然活着,这次把它们关掉:
  ① 调试面板的【手工发送 / Modbus 写】绕过变量的只读保护 ——
     它走自己的 TCP 通道和 ModbusMaster,根本不经过变量的 access 判据;
  ② 写调度器对 ReadWrite 变量照发不误 —— 控件写回 / 报警联动 / REST / OPC UA
     最终都只是"标脏",真正发帧的只有 `WriteScheduler::onTick`。

★ 改了什么
  · `WriteScheduler`:新增 `setWritesEnabled(bool)`,关掉后一帧写都不发
    (所有写入口的总闸;dirty 标记不清)。
  · `ModbusRequestParser::parseRequestSpec`:新增 `allowWrite` 参数,
    false 时写请求一律拒(读照常),拒绝理由写明是【现场只读模式】。
  · `hmi`:构造函数第二个参数 `fieldMode`;为 true 时调试区整个隐藏、
    手工连接 / 发送 / Modbus 写各再拒一次、标题栏加【现场只读】。
  · `main.cpp`:新增 `--field-mode`;`--install-autostart` 注册时带上它
    (否则重启后自启的是可写版本,而现场没人会去看标题栏)。
  · `MenuBuilder`:"数据"菜单新增【导入点表...】→ `hmi::onImportTagsClicked()`
    (TagImporter 从 D.7 起就有实现和测试,一直只有实现没有入口)。

★ 判据
  · `tst_ModbusRequestParser::write_isRejected_whenWritesAreNotAllowed`
  · `tst_WriteSchedulerMultiPlc::writesDisabled_sendsNothing_thenReenableSends`
  · `tst_MenuBar`:菜单项 / 槽 / 权限 / 计数同步更新(18 项)
  · 实机冒烟:`hmi.exe --field-mode --project <模板>` 起 10 秒不崩,
    日志有"现场只读模式",工程加载成功。

★ 文档与脚本
  · `docs/现场部署/`:部署手册、点表模板、工程模板、验收清单
  · `scripts/backup_field_data.ps1`:现场数据备份(工程文件 + 数据目录)

★ 本轮实测(2026-12-16,本机)
  全套 `ctest` **132/132**(102.40 秒)。
  ⚠️ 构建要用 `--parallel 2`:`build_tests.ps1` 的不限并行在本机会 `C1060 堆空间不足`。
  ⚠️ 6 个脚本类判据要在 `PYTHONUTF8=1` 下跑,否则往 GBK 管道里打 `⇒` 会崩
     (环境问题,不是判据红)。
  ⚠️ 本轮**未在 CI 上验过**。

### ▸ 2026-11-17
### fix(rest): G-41 —— 我们对外发布的 OpenAPI 文档【整份不是合法的 OpenAPI 3.0】+ 一个端点的媒体类型对不上

> ★ 详见 `docs/现状.md` 第七节【G-41】。

★ 现象:拿**独立的** OpenAPI 3.0 校验器(`openapi-spec-validator`)看我们自己的文档
  ⇒ 当场抓出两处:
  ① **整份文档不合法** —— 每个响应都把 **Schema Object 直接塞在媒体类型那一层**:
     `{'content': {'application/json': {'$ref': '#/components/schemas/AlarmRecordList'}}, ...}
      is not valid under any of the given schemas`
     根因:OpenAPI 3.0 里 `content` 的结构是
     `"content": { "application/json": { "schema": { ... } } }`
     —— 媒体类型那一层是 **Media Type Object**(只有 schema / example / examples / encoding),
     body 的形状要写在它的 `schema` 字段里。我们原来写的是
     `content.insert("application/json", schema)` ⇒ 把 Schema Object 当成了 Media Type Object。
     ⇒ 后果:独立的校验器判它**不合法**;而且**按它生成出来的客户端拿不到响应体的类型**。
  ② `GET /api/v1/docs` 文档写的是 `application/json`,**真程序回的是 `text/html; charset=utf-8`**
     ⇒ 按文档写出来的客户端会在**那个端点上**直接 `JSON.parse` 一段 HTML ⇒ 炸;
     而**别的端点全对** ⇒ 极难排查。

★ 修法
  `hmi/src/rest/OpenApiDoc.cpp`:新增 `respEntryMedia(media, desc, schema)`,
  统一产出 `{"schema": schema}`;`respEntry()` 改调它;
  `/api/v1/docs` 改用 `respEntryMedia("text/html", ...)`。

★ 判据(两层)
  ① **仓库内、不依赖第三方**(所以每次 CI 都能跑):
     `RestServer` 新增 `registeredMediaTypes()`(每条路由**实际**会回的媒体类型);
     `tst_OpenApiDoc` 加四条判据:`doc_paths_matchTheServerRoutes` /
     `doc_mediaTypes_matchTheServerRoutes` /
     `doc_responseMediaTypeObjectsHaveSchema`(每个 `content[media]` 都得有 `schema`,
     且不许出现 `type/properties/required/items/$ref`)/
     `doc_everyResponseHasDescription`。
  ② **独立裁判**(依赖第三方,留成脚本):
     `scripts/openapi_contract_check.py` —— `openapi-spec-validator` 校验整份文档
     + `jsonschema` 把**真程序**(`hmi.exe`)每个响应的 body
     按文档里的 schema 验一遍(12 条端点 + 无 token 变体 + 非法/合法查询参数)
     ⇒ **PASS 23 项**。

★ 负向对照
  `scripts/negctl_stage_g_rest.py` 加两组变异:
  M9 = 把 schema 直接塞在媒体类型那一层(= G-41 的错法);
  M10 = 把 `/api/v1/docs` 的媒体类型写成 `application/json`。
  ⇒ **十组全红**,还原后源文件**逐字节一致**(SHA256 对得上)。
  ★ 另跑了一次**定点**对照:直接跑 `tst_OpenApiDoc.exe` 看**哪几条**判据红了
    ⇒ M9 **恰好**只让 `doc_responseMediaTypeObjectsHaveSchema` 变红,
      M10 **恰好**只让 `doc_mediaTypes_matchTheServerRoutes` 变红,其余全绿。

★ 本轮实测(2026-11-17,本机)
  全套 `ctest` **130/130**(92.51 秒);
  `scripts/openapi_contract_check.py` **PASS 23 项**;
  `scripts/opcua_indep_check.py` **PASS 12 项**(G-39 那条没被这次改动碰坏)。
  ⚠️ 本轮**未 commit、未 push**(用户明确要求“先不提交，直接做 G”)。

### fix(ci): G-42 —— 独立裁判会【腐烂】:一条命令 + 一条判据 + CI 里真跑

> ★ 详见 `docs/现状.md` 第七节【G-42】。

★ 现象:G-39 / G-41 各补了一个**独立裁判**(asyncua 打真程序 /
  `openapi-spec-validator` 核对文档),两个都抓到过真 bug ⇒ 它们**确实灵**。
  ★ 但"灵"和"一直在跑"是两件事 ★
  它们要第三方包,装在**空目录**里用 `--pkg-dir` 指进去 ——
  而本仓库的 CI 是"构建期零网络、零 Python、零构建依赖"
  ⇒ **流水线里本来没有它们的位置** ⇒ 它们只存在于文档里 ⇒ 会腐烂
  (裁判自己坏了没人知道,直到下一次真出事才发现它早就不灵了)。

★ 处置(三件凑齐)
  ① **一条命令** `scripts/run_independent_judges.ps1`:
     自动找 `hmi.exe`、自动找 Qt 的 bin(`Qt6Core.dll` 找不到就**提前**退 2)、
     把 `asyncua` / `openapi-spec-validator` / `jsonschema` 装进
     **空目录** `.scratch\judge_pkgs`(`--target` + `--upgrade`)、跑两个裁判。
  ② **退出码三档**:
     `0` = 全过 / `1` = 【有判据没过】= **缺陷** / `2` = 【环境没准备好】= **不是**缺陷。
     ⇒ CI 里 1 一定红,2 只发 `::warning::` —— "这台机器没装包"不等于"代码坏了"。
  ③ **CI 里真跑**:`.github/workflows/build.yml` 加
     `actions/setup-python@v5`(3.12)+ 跑 runner,1 → `::error::`,2 → `::warning::`。

★ 顺带修的一处【退出码语义不一致】
  两个裁判原来把"程序没起来(端口一直没开)"退成 **1** ⇒ 流水线会把它当成缺陷。
  程序没起来是**环境**问题,不是**契约**问题 ⇒ 改成退 **2** + 机器可读标记 `[NO-PORT]`。

★ 判据 `scripts/check_judge_registry.py`(ctest 目标 `tst_JudgeRegistry`)
  定的规矩跟 `check_negctl_registry.py` 同族(**不许【既不跑也不说】**):
  裁判要写机器可读的声明(`# JUDGE:` / `# JUDGE-CLI:` / `# JUDGE-EXIT:`)→
  必须被 runner 调用 → runner 必须在 `build.yml` 里 →
  `build.yml` 必须区分红(1)与黄(2)→ **这条判据自己**也必须登记进 ctest。
  另:文件名长得像裁判却没声明的脚本 ⇒ 红;一个裁判都没找到 ⇒ 红。

★ 负向对照(五组,实测 —— 判据自带 `--root`,拿一份**临时副本**做,不动工作区)
  M1 去掉 runner 对一个裁判的引用 / M2 去掉 workflow 对 runner 的引用 /
  M3 去掉 `# JUDGE-CI` 声明 / M4 新加一个没声明的裁判状脚本 /
  M5 去掉本判据自己的 ctest 登记
  ⇒ **五组全部按预期变红,且恰好红在预期的那一条上**。

★ 本轮实测(2026-11-17,本机)
  全套 `ctest` **132/132**(92~95 秒 —— 三次实测 94.70 / 92.00 / 92.59);
  runner 端到端 **PASS 12 + PASS 23**,退出码 **0**;
  runner 的三条"环境没准备好"路径一律退出码 **2**。
  ⚠️ 本轮**未 commit、未 push**(用户明确要求"先不提交,直接做 G")。
  ⚠️ CI 里那一步**还没在真机上跑过**(推远端需要用户许可)——
     这是本轮留下的唯一新口子,已写进 `docs/阶段G_从这里继续.md` 第 5 节。

### docs: `docs/现状.md` 第六节「环境与构建」重写 —— 三个过期点改成实测值

★ 本轮(2026-11-17)实测:VS 安装版本 **18.9.12120.119** / MSBuild **18.9.1.35102** /
`cl` **19.51.36256** / SDK **10.0.26100.0**(装在 `D:\Windows Kits\10`)。

★ 三处过期点已改:
① **「⚠ VS 2026 的 ucrt 坑」那段现在复现不了** —— `vcvars64.bat` 跑完后的
   `INCLUDE`/`LIB` **已经含 ucrt**;原文给的 `C:\Program Files (x86)\Windows Kits\10\...`
   路径**本机不存在**;`hmi/hmi.vcxproj.user` 里**也没有**那段覆盖(而且它被 gitignore)。
   ⇒ 该段降级为「历史现象」,并写清真要再遇到 C1083 该怎么查。
② **`vcvars64.bat` 那行 `'vswhere.exe' is not recognized`** 定位到
   `VsDevCmd.bat:180-181`(裸调 vswhere + 本机 `NoDefaultCurrentDirectoryInExePath=1`)
   ⇒ **无害**(只影响打印 VS 版本那一行)。
③ **exe 字节数不是不变量**:同一天、同源码、同 vcxproj,Debug 给过 **26,604,544** 与
   **26,607,616** 两个值(增量链接 vs 干净重建)⇒ 文档里 `26,604,544 / 13,086,720`
   已改成可复现的 **26,607,616 / 13,088,256**,并写明「字节数不能当判据」。

★ 顺带补齐:四条构建入口(命令 → 产物落哪)、工具链唯一权威 `scripts/toolchain.ps1`、
两条构建路径的 Qt 模块**登记不一致**(vcxproj 有 SerialPort/WebSockets,CMake 没有)、
`ctest -N` 目标数 **132**(以实时数为准)。
⚠️ 本轮**未 commit、未 push**。

### ▸ 2026-11-16
### feat: G-37 —— 阶段 G 收口:G1 OPC UA Server + G2/G3 REST API + G4 OpenAPI 3.0

> ★ 详见 `docs/现状.md` 第七节【G-37】。

★ 本轮做了什么
  **G2/G3 · REST API**(`src/rest/`,基于 `QHttpServer`):9 条路由,默认 `127.0.0.1:8080`;
  写端点 `POST /api/v1/tags/{name}/value` 走 **Bearer Token**(哈希 + 可吊销 + 可过期)。
  **G4 · OpenAPI 3.0**:`GET /api/v1/openapi.json` + `GET /api/v1/docs`(Swagger UI);
  判据 `tst_OpenApiDoc` 拿**真实路由表**跟文档逐条比对(文档漂移就红)。
  **G1 · OPC UA Server**(`src/opcua/`,open62541 1.5.10 合并版):默认 `127.0.0.1:4840`,
  节点树 `Objects/QianWei HMI/Tags/<点位名>` + `GetTags` / `GetActiveAlarms` 两个 Method;
  写跟 REST **共用同一个写闸**(`src/plc/VariableWriteRequest.h`)=> 一条规则、两个入口,不可能漂。

★ 第三方件 vendor 进仓库(两份)
  `hmi/3rdparty/open62541/`(1.5.10 合并版,**打了 Windows 补丁**的那一份)
  + `hmi/3rdparty/mbedtls/`(3.6.7,裁剪过的 `mb_user_config.h`)。
  ⇒ 构建期**零网络、零 Python、零构建依赖**。
  ⇒ 新增 `scripts/check_opcua_vendor.py`(ctest 目标 `tst_OpcUaVendor`)守着
    "入库的是不是【能编的那一份】",并断言主工程与测试工程**共用同一份** `hmi/cmake/OpcUa.cmake`。

★ 两条构建路径第一次同时绿
  CMake:`ctest` **130 个目标 130 通过**(89.59 秒);
  MSBuild(`hmi/hmi.vcxproj`):**Debug / Release 两个配置都 exit=0**
  (`hmi.exe` 26,604,544 / 13,086,720 字节)。
  ⇒ 顺带补齐 vcxproj 里 **281 条**登记(含第三方的 **110 个 `.c`**),
    并修掉 `sync_vcxproj.py` 的一个前缀规则 bug(把 `build_info.h` 当成构建目录跳过 ⇒ 报告说有、`--apply` 却不干)。
  ⇒ 新增 **`build_msbuild.ps1`** —— VS 那条路原来**没有入口脚本**(只能靠一次性的 bat),
    现在默认 **Debug + Release 两个配置都编**;`scripts/toolchain.ps1` 里补了 `MSBuild` 的路径解析。

★ 顺带修掉一个【只有 Release 才暴露】的编译事故
  阶段 G 把第三方源码写进 vcxproj 那天,MSBuild 的 **Release 是红的**(Debug 一直是绿的):
  `error C4703`(使用了可能未初始化的本地指针变量"ctx")×6 + `LINK : fatal error LNK1257`。
  根因:Release 带 `/O2 /GL` ⇒ 跨过程数据流分析把 C4703 从 `/W4` 警告**升级成 error**;
  而这条警告是真的(open62541 的 `getNodeContext()` 在节点不存在时**不写出参**)。
  ⇒ 第三方 `.c` 统一加 `/wd4703`(**不改上游** —— 改了会破 `check_opcua_vendor.py` 的哈希门禁)。

★ 负向对照
  `scripts/negctl_stage_g_rest.py` **8 组** + `scripts/negctl_stage_g_opcua.py` **8 组**
  ⇒ **16 组全部按预期变红**;还原后源文件**逐字节一致**(SHA256 对得上)。

★ 被负向对照逼出来的真 bug
  `toUaVariant` 用 `QVariant::canConvert(QMetaType::Float)` 判"是不是数值" ——
  而 **`canConvert(QString → Float) 是真的为 true** ⇒ 字符串 `"abc"` 被静默装成 `0.0`,**不报错**。
  ⇒ 改成白名单(`isNumericSource`:只认数值 / 布尔)+ 每个整型显式范围检查(越界即拒 —— 截断就是回绕)。

★ 修掉一条【只有 CI 才暴露】的缺陷(G-38)
  `tst_OpcUaVendor` 判 `open62541.h` 的 SHA256 —— 本机永远绿,**推上去必红**。
  根因:仓库 `core.autocrlf=true`,而 vendor 文件是【纯 LF】(没有 NUL ⇒ git 认它是文本)
  ⇒ **CI 上 checkout 会把它写成 CRLF** ⇒ 按字节算的哈希必然对不上。
  实测(CI 式 checkout):2,838,161 → 2,885,950 字节,SHA256 `0A66CA92…` → `02895E03…`。
  ⇒ ① `.gitattributes` 给两个 vendor 目录标 `-text`(按字节入库,checkout 不改字节);
    ② 哈希判据改成【行尾无关】(内容一致就算过;内容改一个字节照样红);
    ③ 判据自带自检(只改行尾结论不变 / 改内容判据变红)—— 这条判据自己也能被证伪。

★ 新增 `build_ci_sim.ps1` —— 照抄 CI 的四行命令,在本机【从零】构建一次
  阶段 G 的验证一直是【增量】,而 CI 每次都是【从零】⇒
  "本地绿"证明不了"第三方那 110 个 `.c` 从零编得过"。
  实测(本机,2026-11-16):主程序 29.1 秒 + 测试 104.4 秒 + `ctest` 130/130(90.9 秒),全绿。
  ★ **2026-11-17 又从零跑了一遍**(带全部未提交的阶段 G 代码,132 个目标):
  主程序 28.8 秒 + 测试 106 秒 + `ctest` **132/132(93.24 秒)**,全绿,退出码 0。

★ 要说清楚的一条
  UaExpert 的**手动**验证本轮**没做**(这台机器上没装 UaExpert,本轮也不做 GUI 自动化)。
  自动化替代是"真 open62541 客户端连真服务器"(`tst_OpcUaServer`)+ `scripts/rest_smoke.py`。
  ⚠️ 本轮**未 commit、未 push**(用户明确要求"先不提交,直接做 G")。

### ▸ 2026-11-16
### fix(opcua): G-39 —— 真实客户端写的报文带源时间戳 ⇒ 我们把**每一次**远程写都拒了

> ★ 详见 `docs/现状.md` 第七节【G-39】。

★ 现象
  UaExpert 这台机器上没装 ⇒ 一直没人用【真的第三方客户端】连过。
  改用 **asyncua**(纯 Python、跟 open62541 毫无血缘的 OPC UA 实现)当客户端,
  连**真的 `hmi.exe`** ⇒ 写点位直接被拒:
      BadWriteNotSupported: The server does not support writing the
      combination of value, status and timestamps provided.
  ⇒ 【每一次远程写都被拒】—— 不是"某个点位写不进去",是"全部写不进去"。

★ 根因
  真实客户端(UaExpert / asyncua / .NET / Python 各家栈)写的时候都会带 `SourceTimestamp = now`;
  而 open62541 在**框架层**判"客户端带了非零 SourceTimestamp 且节点的 AccessLevel
  没有 TIMESTAMPWRITE 位 ⇒ BadWriteNotSupported"。
  我们给可写点位发的 accessLevel 只有 `READ | WRITE` ⇒ **少了 TIMESTAMPWRITE 位**
  ⇒ 框架层就把写挡掉了,连"写进去的值对不对"都轮不到谈。

★ 为什么仓库自己的判据看不见
  `tst_OpcUaServer` 用的是 **open62541 的客户端**(`UA_Client_writeValueAttribute`),
  它【不带源时间戳】⇒ 框架那一条判据根本不触发 ⇒ 测试全绿。
  ★ 这不是"测试写得不够细",是【同一套实现自己跟自己说话】——
    编码 / 解码上的系统性错误在同一个库的两端【一模一样地错】⇒ 假绿。

★ 处置
  ① 可写点位的 accessLevel 加 `UA_ACCESSLEVELMASK_TIMESTAMPWRITE`
     (`src/opcua/OpcUaServer.cpp` 的 `addTagNode`)。
     ★ 声明"可以写时间戳"却**不采用**它 —— 值的来源是 PLC / Variable,不是客户端,
       时间戳由服务器说了算;这是 OPC UA 里常见的做法。
     ★ 只读点位【不加】:它连 WRITE 都没有,框架会先回 BadNotWritable
       (顺序在时间戳那条判据之前),语义正好是"这个点位不能写"。
  ② 写闸那层不用改:写回调本来就只取 `value->value`,时间戳直接忽略。

★ 判据(三条,都要能变红)
  · `tst_OpcUaServer::writeWithSourceTimestampIsAccepted`
    —— 原始 Write 请求 + 非零 SourceTimestamp ⇒ 必须 Good
    (便利 API 附不上源时间戳 ⇒ 用它写就永远测不到这一族);
  · `tst_OpcUaServer::writeWithSourceTimestampToReadOnlyTagIsRejected`
    —— 同样带时间戳写只读点位 ⇒ 必须 **BadNotWritable**(不是 BadWriteNotSupported —— 顺序不能反);
  · ★ 新增 **`scripts/opcua_indep_check.py`** —— 用**另一个 OPC UA 实现**(asyncua)当客户端,
    打**真的 `hmi.exe`**,12 项检查(连接 / namespace / 浏览 / 读 / 写 /
    **REST 跨通道读回** / 只读被拒 / 不存在被拒 / 拒完还活着)。
    ⇒ 不需要装 UaExpert 就能拿到"别的实现看得懂我们"这份证据。

★ 负向对照(实测)
  把 TIMESTAMPWRITE 位去掉再编一遍 ⇒ **恰好一条**判据变红
  (`writeWithSourceTimestampIsAccepted`),其余 11 条全绿
  ⇒ 判据钉得住、没误伤;还原后全绿。

★ 实测(2026-11-16,本机)
  `tst_OpcUaServer` 12 条全过(11.86 秒);全量 `ctest` **130/130**(92.77 秒);
  `scripts/opcua_indep_check.py` **PASS 12 项**(asyncua 2.1.0)。

★ 一句话教训
  **"自己跟自己说话"证明不了"别人听得懂"。**
  协议类的活儿,至少要有一份**独立实现**当对端。

### ▸ 2026-11-16
### fix(test): G-40 —— 本机的 `ctest --output-on-failure` 对 Qt Test 目标【看不到失败原因】

> ★ 详见 `docs/现状.md` 第七节【G-40】。

★ 现象
  一个 Qt Test 失败时,`ctest` 只印一行 `***Failed`,**一个字的原因都没有**:
  直接跑 `tst_TagDto.exe` 控制台是空的;`cmd` 重定向到文件是 0 字节。
  ⇒ 每次失败都变成一次猜谜。
  (Linux 上没这个行为 ⇒ **CI 的日志一直有细节**,只有本机瞎。)

★ 根因(实测)
  Qt 6 在 Windows 上往 stdout 写日志前,要先确认"这是【真控制台】";
  被重定向(管道 / 文件)时它改走 `OutputDebugString` ⇒ **输出全部丢失**。
  而 `ctest` 抓测试输出抓的就是**管道** ⇒ 失败细节天然看不见。
  ⇒ 验证:设 `QT_ASSUME_STDERR_HAS_CONSOLE=1` 后,同样的重定向从 0 字节变成 1195 字节。

★ 处置
  每个 ctest 目标都钉 `QT_ASSUME_STDERR_HAS_CONSOLE=1`
  (`hmi/tests/CMakeLists.txt` 末尾那个"给所有目标钉死环境"的循环,
  和 `QT_QPA_PLATFORM=offscreen` 并列)。
  ★ Linux(CI)上这个变量【没有作用】⇒ CI 行为不变。
  ★ 判据 `scripts/check_ctest_env.py`(ctest 目标 `tst_CtestEnv`)同步加了一条:
    **每个 ctest 目标都带 `QT_ASSUME_STDERR_HAS_CONSOLE=1`**(阳性对照也一起扩了)。

★ 实测(装回去之后)
  故意改坏 `tst_TagDto` 一行再跑 `ctest --output-on-failure` ⇒ 现在能看到
  `FAIL!` 行、Actual / Expected、以及出错的【文件与行号】;
  改之前那里只有一行 `***Failed`。
  ⇒ 副产物:`scripts/negctl_*.py` 那些负向对照脚本现在也能看到失败原因了。

★ 顺带记一笔【已知的 mtime 坑】又踩了一次
  还原源文件时 `shutil.copy` + `os.utime` 把 mtime 设成了**备份的旧时间**
  ⇒ 它比刚编出来的 `.obj` 还旧 ⇒ **ninja 不重编** ⇒ 产物里留着**改坏的那版代码**
  ⇒ 还原后测试照样红。
  ⇒ **还原时的 mtime 必须是【现在】,不是备份的旧时间。**
  ⇒ 好在它是被**全套 ctest** 逮住的,不是被"我以为还原了"骗过去。

### ▸ 2026-11-11
### fix(test): G-31 —— 判据跟环境【彻底脱钩】:六条"结论取决于这台机器" + 一条元缺陷

> ★ 详见 `docs/现状.md` 第七节【G-31】。

★ 现象
  这一轮巡检的对象不是功能，是**判据本身**。挑出六条同族的缺陷：
  它们的共同形状是 —— **判据的结论取决于【环境】，而不取决于【被测的那份代码】**。

  a  `check_ps_format_leak.ps1` 排除编译产物目录时判的是**绝对路径**
     ⇒ 仓库**自己**所在的祖先目录只要叫 `build*`，整仓的 `.ps1` 一个都扫不到，
       而判据照样打印 `OK`、退出码 0
       （实测：把仓库放到 `C:\...\build674cde85\hmi` 下，真含 `{0}` 的 `.ps1`
       照样得到"扫描 0 个 .ps1" + OK + EXIT=0）
  b  checker 的标记是中文『[漏替换]』，而它的判据靠 **grep 中文**确认"红的原因对不对"
     ⇒ 实测 `[Console]::OutputEncoding = CP437` 时输出里的中文**全变成 `?`**
       ⇒ 判据判成"红了，但原因不对" ⇒ **假红**（US 机器 = 本地绿、CI 红）
  c  仓库的硬规矩是"含中文的 `.ps1` 必须 UTF-8 + BOM + CRLF"，
     但**没有一条判据检查任何 `.ps1` 的 BOM 或行尾**
     ⇒ 实测 18 个 `.ps1` 全带 BOM，而 `hmi/installer/package.ps1` 是**唯一的 LF 文件**
       ⇒ 规矩今天已经被违反，而**没有任何东西会红**
  d  `check_qobject_detection.py` 直接读**工作区** ⇒ 未提交的改动、`.gitignore`
     掉的临时区、上次 checkout 的残留，全都会进结论
  e  45 个测试各写一行 `qputenv("QT_QPA_PLATFORM","offscreen")`，全写在
     `initTestCase()` / `init()` 里 —— 而那两处是 `QTest::qExec` **内部**调的，
     也就是在 `QApplication` 构造**之后** ⇒ **全是无效的**
     （实测：`tst_BarControl` 在 bogus 平台下挂死 20 秒，offscreen 下才 EXIT=0）
  f  `tst_ModbusFailureRecovery` 的 `findRepoFile()` 写死"往上爬 6 层"，
     而本地 3 层、CI 1 层 ⇒ 换个目录层级就"找不到文件"而红；
     同一文件还把端口钉死 1502（长跑脚本自己挑的端口）

  ★ 元缺陷：仓库里 13 个 `negctl_*.py`，**只有 1 个**登记进了 ctest，
    CI 的 `build.yml` 里 "negctl" 一词出现 **0 次**
    ⇒ 其余 **12 条负向对照在流水线上一次都没跑过**，
      而文件躺在 `scripts/` 里看着像"有保障" ⇒ **既不跑也不说**

★ 改了什么
  · `scripts/check_ps_format_leak.ps1`
      · 扫描范围先算【相对仓库根】的路径，再按目录段判断
        ⇒ "仓库住在哪"不再影响判据的结论
      · 加**自检**：扫描范围为空而仓库里有受版本控制的 `.ps1` ⇒ 必须红（`[SCOPE-EMPTY]`）
      · 机器可读标记一律 **ASCII**（`[LEAK]` / `[PARSE-ERROR]` / `[SCOPE-EMPTY]`），
        中文只留给人看 ⇒ 判定不再受控制台代码页影响
  · `scripts/test_ps_format_leak_scope.ps1`（`tst_PsFormatLeakScope`）
      从 6 种现场扩到 **9 种**：新增 G（仓库住在 `build*` 祖先目录下）/
      H（扫描范围为空）/ I（CP437 代码页，且现场自带反向确认）
  · 新增 `.gitattributes`：`*.ps1 text eol=crlf`
      ⇒ 同一个提交在任何机器上落盘形态一致
  · 新增 `scripts/check_ps1_encoding.py`（`tst_Ps1Encoding`）—— 查**索引里的 blob**
      （带 BOM / 没有裸 CR / 严格 UTF-8 可解）+ 查属性在位
  · `scripts/check_qobject_detection.py` 改判**索引**（`git checkout-index` 摊出来再判）
  · `hmi/tests/CMakeLists.txt`：45 处无效 `qputenv` **全部摘掉**；
      环境与超时改钉在 CMake 的 `ENVIRONMENT` 属性上，且那个循环**必须放在文件最后**
  · 新增 `scripts/check_ctest_env.py`（`tst_CtestEnv`）—— 查**配置后的真实结果**
      （生成出来的 `CTestTestfile.cmake`），不只查源
  · 新增 `scripts/check_negctl_registry.py`（`tst_NegctlRegistry`）——
      每个 `negctl_*.py` 要么登记进 ctest，要么在文件头写
      `# NEGCTL: manual — <理由 ≥ 8 字>` ⇒ 不许**既不跑也不说**
  · `tst_ModbusFailureRecovery`：路径由 CMake 钉死（`HMI_SRC_DIR_STRING`），
      端口只查"合法 + 不能是 502（现场总线默认端口）"

★ 负向对照（`scripts/negctl_g31_env_closure.py` —— 4 组变异全部按预期变红）
  · M1 把索引里某个 `.ps1` 的 BOM 去掉  → `tst_Ps1Encoding` 红
  · M2 删掉一个 negctl 的声明行          → `tst_NegctlRegistry` 红
  · M3 删掉 CMake 里那段"钉死环境"的循环 → `tst_CtestEnv` 红
  · M4 工作区里放一个没登记的 `Q_OBJECT` 头：**工作区里看不见（绿）**、
    放进索引**看得见且会红**、还原后**绿** ⇒ 两头都要有
  · 还原后重跑绿，且源文件【逐字节一致】（SHA256 对得上）
  · G-29 那条从 3 组扩到 **5 组**（`negctl_ps_format_leak_scope.py`）

★ ★ 本轮自己的判据也现了两回丑（如实记）
  · `tst_CtestEnv` 第一次全量跑就红（**115/116**）—— 判据自己的正则带了 `re.S`，
    一路吃到文件末尾 ⇒ 116 个目标里 **115 个**被当成"没有属性行"
    ⇒ **判据自己成了假红**（而且红得还挺像那么回事）
  · 负向对照 M3 第一次跑出来是"**变异后仍然全绿**" —— 判据 grep 的是注释、
    后来又是 `message()` 里那句说明 ⇒ 真代码删光它照样绿
  ★ 这两回都不是自查发现的：第一回是**全量 ctest** 撞出来的，
    第二回是**负向对照**撞出来的 ⇒ 判据必须有人去**撞**它

★ 验证
  · 全套 ctest **116/116 全绿**（76.59 秒）
  · `tst_PsFormatLeakScope` 9 种现场全绿；两条负向对照 5 组 + 4 组全红
  · ★ 这一版**还没跑过 CI** —— CI 跑的是【提交之后】的版本，
    它的结果没法写进同一笔提交里（自己证自己）

### fix(test): G-29 —— 一条判据扫了整个工作区 ⇒ 本地红 / CI 绿

> ★ 详见 `docs/现状.md` 第七节【G-29】。

★ 现象
  开新一轮巡检，第一件事是跑基线全套 ctest：**111 个目标，110 绿 1 红**。
  红的是 `tst_PsFormatLeak`，理由是：

      扫描 40 个 .ps1
        [解析失败] _pub_cards.ps1:12 Unexpected token ')' in expression or statement.

  `_pub_cards.ps1` 在 **`.scratch/`** 里 —— 本项目自己的临时区，被 `.gitignore` 掉了。
  ⇒ 那条判据扫了 **40** 个 `.ps1`，而**受版本控制的只有 17** 个。

★ 根因
  `scripts/check_ps_format_leak.ps1` 用 `Get-ChildItem -Recurse` 扫**整个工作区**。
  两个后果方向相反，但都是"判据在骗人"：
    · **假红**：本地红、CI 绿（CI 是干净 checkout，没有 `.scratch/`）⇒ 两边结论不一致
    · **假绿**：排除正则里的 `'\\build'` 后面**没跟分隔符**
              ⇒ 仓库根的 `build.ps1` / `build_tests.ps1` 也被排掉
              ⇒ **这两个正片脚本从来没被这条判据看过**

★ 改了什么
  · `scripts/check_ps_format_leak.ps1`
      · 扫描范围改成【属于本仓库的脚本】：受版本控制的 + 未跟踪但**没被忽略**的；
        被 `.gitignore` 的不扫（作者已经声明过"这不是仓库代码"）
      · 没有 git / 不在仓库里 ⇒ 退回"扫整个目录"，并**打印一行说明**
      · 加 `-Root` 参数 ⇒ 判据自己也能被测
      · 排除规则改成按【目录段】判
        （判在目录上 ⇒ 根目录下的 `build.ps1` 照扫不误，`build/` 目录仍然排除）
  · 新增 `scripts/test_ps_format_leak_scope.ps1`（ctest 目标 `tst_PsFormatLeakScope`）
      · 临时目录里造一个假仓库（`git init` + `.gitignore`），六种现场各造一遍：
        A 正片有漏替换(红) / B 正片干净(绿) / C 被忽略的目录里有坏脚本(绿)
        / D 新写的未跟踪脚本有漏替换(红) / E 根目录的 build.ps1 有漏替换(红)
        / F build 目录里的脚本(绿)
      · 六种现场**各自复位** —— 不复位的话，前一个场景留下的坏文件会让后一个场景
        "红"的原因不对（第一次写就踩了这个：场景 F 期望绿，却因为场景 D/E 的漏替换
        还留在仓库里而红了 ⇒ 测的不是它声称在测的东西）
      · 每个场景还看**红的原因**对不对：红了还得输出里有"漏替换"三个字 ——
        否则"碰巧语法错"也能骗过这条判据
  · 新增 `scripts/negctl_ps_format_leak_scope.py`（3 组变异）
  · 登记：`hmi/tests/CMakeLists.txt`

★ 负向对照（`scripts/negctl_ps_format_leak_scope.py` —— 3 组变异全部按预期变红）
  · M1 范围层：去掉"被忽略的就不扫"     → 场景 C 红
  · M2 存活层：让判据什么都不扫          → 场景 A 红（防"判据自己死了却还是绿的"）
  · M3 排除层：排除规则还原成老的 `\build` → 场景 E 红
  · 还原后重跑绿，且源文件【逐字节一致】（SHA256 对得上）
  · ★ 跑 ctest 还要确认它**真的跑了这个目标** ——
    `ctest -R 名字` 在名字不存在时也会**返回 0** 并打印 "No tests were found" ⇒ 又一条假绿

★ 验证
  · 基线（修之前）：全套 ctest **111 个目标，110 绿 1 红**
  · 修完：全套 ctest **112/112 全绿**（73.51 秒）
  · 负向对照：3 组变异全红 + 还原后绿 + 逐字节一致

★ 本次【没有】做的
  · 没动 `.scratch/` 里那两个临时脚本的内容（只按 G-4 的规矩给它们补了 BOM）——
    它们本就不该进仓库的判据；补 BOM 只是别让它们哪天再炸一次。
  · 本轮**还没推远端**，CI 上没验过。

### fix(auth): G-30 —— 「禁用」是单向的，而确认框还在骗人"(可后续用密码恢复)"

> ★ 详见 `docs/现状.md` 第七节【G-30】。

★ 现象
  三件事，同一个根：

  1. **不可逆**：用户管理对话框只有「新增用户 / 禁用选中 / 刷新 / 关闭」——
     **没有"启用"**；`UserManager` 也没有任何 API 能把 `disabled=true` 改回 `false`
     （`addUser` 拒绝重名 ⇒ "删了重建"这条路也堵死）
     ⇒ **一个账号被禁掉，就永久报废了。**
  2. **确认框在说假话**：点「禁用选中」弹出来的确认框写着
     `确定禁用用户 'bob' 吗?\n(可后续用密码恢复)` ——
     **密码根本救不回来**：`authenticate()` 对 `disabled` 的用户一律拒绝
     （先看 `disabled`，再看密码），而且那时候连"启用"这条路都没有。
     ⇒ 一句**做不到的承诺**，写在**不可逆操作**的确认框里。
  3. **判据不在公共层**：「不能禁用最后一个 enabled Admin」「不能禁自己」只写在
     `UserManagementDialog::onDeleteUser` 里，而且是拿**显示文本**当判据
     （比的是界面上显示的"管理员" / "是"）——
     换个语言、改个显示名护栏就没了；绕过这个对话框的调用更是拦不住。

★ 而这一切发生在**零测试覆盖**的文件里
  本轮第一次做全仓体检（生产 `.cpp` 的名字有没有在某个 `tst_*.cpp` 里出现过）：
  86 个生产 `.cpp` 里有 **4 个**一个测试都没提到过 ——
  `UserManagementDialog.cpp` / `NewUserDialog.cpp` / `ChangePasswordDialog.cpp` / `SystemTray.cpp`。
  第一个正好是本条缺陷的正主。

★ 改了什么
  · `hmi/src/auth/UserManager.{h,cpp}`（**判据搬进公共层**）
      · `canDisableUser(name, actor, reason*)` —— **判据本身**，不通过时填人话原因
      · `removeUser(name, actor = QString())` —— 护栏搬进来：
        禁自己 / 已禁用 / **最后一个 enabled Admin** 三条都拒
      · `enableUser(name)` —— **禁用的逆操作**，emit `userEnabled`
      · `enabledAdminCount()`
      · ★ 护栏**不是新加的**（对话框里本来就有）⇒ **没有少任何能力**，只是换了地方
      · ★ `removeUser` 多了 `actor` 参数：`UserManager` 不依赖 `CurrentUser` 单例
  · `hmi/src/auth/UserManagementDialog.{h,cpp}`
      · 新增「启用选中」按钮 → `onEnableUser()` → 走公共层 `enableUser()`
      · 「禁用选中」改成先问 `canDisableUser()`，不通过就把 `reason` 弹出来
      · 确认框改成说真话：
        `(禁用后此账号无法登录;需要恢复请用【启用选中】)`
      · ★ 顺手拆掉了"拿显示文本比角色/禁用状态"那段
  · `hmi/main.cpp`
      · `userEnabled` 信号 → `UserStore::save` + `AuditLog("user.enable")`
        （少了这一条，启用只在内存里：重启后 `users.json` 里 `disabled` 仍是 `true`，
        用户会发现"明明启用了，重启又登不上"）
  · `hmi/tests/tst_UserManager.cpp`（既有目标，**扩 8 个用例** + **改 4 条既有用例**）
      · ★ 改的那 4 条原来都建"只有一个 Admin 的 alice"——
        现在那条路被护栏堵住了。那不是用例写错了，是**现实里就不该允许**；
        每条改过的用例上面都写了 ★ 注释说明为什么改
  · 新增 `hmi/tests/tst_UserManagementDialog.cpp`（ctest 第 **113** 个目标）
      · 行为：表填对了（行数 / 角色列 / 禁用列）、「启用选中」按钮在
      · 接线（**读源码文本**，同 `tst_UIPermission` / `tst_MenuBar`）：
        判据必须来自 `canDisableUser(`、不许再出现 `kColRole)->text()` /
        `kColDisabled)->text()` 这种显示文本比较、那句"可后续用密码恢复"不许回来、
        启用必须走 `enableUser(`
      · ★ **为什么不点按钮**：`onDeleteUser` / `onEnableUser` 里都有
        `QMessageBox::question` ⇒ 模态框会等用户点确定，测试里点不动就永远挂着
        （卡住比红更坏）⇒ 按钮的行为交给公共层测，这里只钉"接到哪个槽"
  · 登记：`hmi/tests/CMakeLists.txt`（两个对话框进 `hmi_core` + 新测试目标）
  · 新增 `scripts/negctl_user_enable_guard.py`（5 组变异）

★ 负向对照（`scripts/negctl_user_enable_guard.py` —— 5 组变异全部按预期变红）
  · M1 公共层·数据完整性：去掉"最后一个 enabled Admin"护栏 → 红
  · M2 公共层·自保护：去掉"不能禁自己"护栏 → 红
  · M3 公共层·启用：`enableUser` 不清 `disabled` → 红
        ★ 这条最要命 —— 它对应的现场症状是"点了启用，用户还是登不上"，而界面一片正常
  · M4 接线层：对话框不调 `canDisableUser` → 红
  · M5 接线层：把"可后续用密码恢复"放回去 → 红
  · 还原后重跑绿，且两个源文件【逐字节一致】（SHA256 对得上）
  · ★ 每次变异之后都要**重编**：只改源码不重编，跑的还是上轮的二进制
    （本仓库第 6 次栽在"跑的是旧二进制"上）

★ 验证
  · 基线（修之前）：全套 ctest **112/112 全绿**（73.51 秒）
  · 修完：全套 ctest **113/113 全绿**（85.74 秒）
  · 负向对照：5 组变异全红 + 还原后绿 + 逐字节一致

★ 教训
  1. **不可逆的操作，确认框不许承诺做不到的恢复方式** ——
     写确认框时要问一句：**这句话承诺的那条路，系统里真的存在吗？**
  2. **改了契约就得改既有用例，而且要写清楚为什么** ——
     "改测试迁就代码"和"契约真的变了"必须分得清。
  3. **"能不能做"这件事本身要能被测** —— 公共层的行为、接线、持久化是三件事，
     三件都要有判据（`enableUser` 存在 ≠ 它被用对了）。
  4. **零覆盖的清单要定期重算** —— 这张表比"覆盖率百分比"有用：
     它直接指出**哪块地没人管**。

### ▸ 2026-11-09

### feat(action): F 阶段收尾 —— 一条报警可以配【多步】联动，判据搬进公共层

> ★ 详见 `docs/现状.md` 第七节【F 阶段联动模板】。

这是 F 阶段最后一项（路线图.md 里"唯一剩联动模板"）。

★ 原来为什么不行
  `addMapping` 的实现是 `mappings_[alarmName] = m;`
  ⇒ 给同一条报警配第二个动作时，第一个被【悄悄顶掉】，
    界面上什么提示都没有 —— 现场只会以为"配了没生效"。
  而"动作有哪些种类"整段写死在 `onAlarmTriggered` 里，
  没有任何一条测试能看见它。

★ 改了什么
  · 新增公共层 `hmi/src/action/ActionTemplate.{h,cpp}`（进 `hmi_core`）
      · `ActionType`     —— 动作类型（现在两种：`write_variable` / `log_only`）
      · `ActionStep`     —— 一步动作
      · `ActionTemplate` —— 一条报警的一整组动作
      · `validateStep()` —— 这一步合不合法
      · `executeStep()`  —— 执行一步，并如实报结果（7 档 Outcome）
      · `ActionSink`     —— 抽象出口（"把变量写成这个值"由调用方实现）
  · `ActionManager`
      · `addMapping` 从【覆盖】改成【追加】（本次的核心修复）
      · 新增 `addTemplate`（整组替换）/ `templates()`
      · `onAlarmTriggered` 改成"按模板逐步执行"，一步失败不吞后面的步骤
      · 内部存储从 `QHash<QString,Mapping>` 换成 `QHash<QString,ActionTemplate>`
      · `mappings()` 保留 —— 现在是"写变量步骤"的展平视图（老接口名字/用法不变）
  · `JsonSerializer`
      · 新增 `toActionStepJson` / `toActionTemplateJson` / `actionTemplateFromJson`
  · `Project.cpp`
      · 加载端：先读老格式 `actions`，再读新格式 `action_templates`（整组覆盖同名）
      · 存盘端：两个数组都写（`actions` 供老版本程序前向兼容）
  · 新增测试 `hmi/tests/tst_ActionTemplate.cpp`（24 条用例）
  · 新增 `scripts/negctl_action_template.py`（6 组变异）
  · 登记：`CMakeLists`（主工程 + 测试）、`hmi.vcxproj` + `.filters`

★ 判据为什么必须搬进公共层
  写在 `ActionManager` 里的判据，测试只能【复制一份】跑 ——
  测的是副本，生产那份被改错了测试照样全绿。
  搬进 `hmi_core` 之后，`ActionManager` 与测试调的是【同一个函数】。
  手法同 `src/plc/ModbusRequestParser.h`（纯判据，不碰硬件）：
  公共层只认识 `ActionSink`，不认识 `VariableManager`，也不碰 PLC。

★ 向后兼容
  · 老工程文件（只有 `actions` 数组）照旧打得开、联动照旧在
  · `addMapping` 的名字和用法没变，只是语义从"覆盖"变成"追加"
  · 老版本程序打开新工程：`actions` 数组照写 ⇒ 联动还在
  · 类型适配仍走 `util/ValueCoercion`（G-15 那条修复没被绕过）

★ 本次【没有】做的（说清楚，免得下一个人以为漏了）
  · 联动的【配置界面】没做 —— 联动目前仍然靠手改工程 JSON 配置，
    这跟本次修改之前的现状一样，不是这次引入的缺口。
  · 没有加"执行脚本""发通知"这类动作类型 ——
    它们要么需要外部依赖，要么等于"一条报警就能在 HMI 上跑任意代码"，
    在工控上是危险动作。

★ 负向对照（`scripts/negctl_action_template.py` —— 6 组变异全部按预期变红）
  · M1 `addMapping` 退回"覆盖"          → 多动作那条用例红
  · M2 只执行第一步                     → 整组执行 / 失败不吞后一步 两条红
  · M3 不认识的类型 fallback 成合法类型 → 未知类型那条红
  · M4 加载端忽略 `action_templates`    → 新格式赢老格式那条红
  · M5 存盘端不写 `action_templates`    → 存盘那条红
  · M6 空的变量名也算合法              → 非法步骤那条红
  基线绿 / 六组全红 / 还原后绿 / 三个源文件 SHA256 与跑前逐字节一致。

★ 验证
  全套 `ctest` **111/111**（73.30 秒）—— 110 个 + 新增 `tst_ActionTemplate`。
  `047a3de` 单独 checkout → 全套 **111/111**（70.27 秒）——
  目标数阶梯 110→111 跟新增的测试目标对得上。

### ▸ 2026-11-02

### fix(alarm): G-26 —— 信息/警告级报警【也会】把机器抢停机

> ★ 详见 `docs/现状.md` 第七节【G-26】。

`hmi.cpp` 的 `onAlarmTriggered` 里,只要有报警触发就**无条件**
`tryTransition(Trigger::AlarmCritical)` —— **整段不看 `a.level`**。

⇒ 工程里配一条"警告"级报警(比如温度刚过一点点),照样把整条产线停了,
而报警表里那条明明标着"警告"。**功能说明书和现场行为对不上**。

★ 而 `hmi.h` 里 `kTransitionTable` 那条 `AlarmCritical` 的注释还写着
「报警触发 → Fault(**待接线**)」⇒ **所有人都以为它还没接上** ——
**它其实早就接上了,而且接得不分等级**。
⇒ 这条过期注释本身就是这条 bug 能活这么久的帮凶。

**修法**:判据抽到公共模块 `src/alarm/AlarmTriggerPolicy.{h,cpp}`:

```cpp
namespace qwhmi::alarm {
bool shouldTripMachine(AlarmLevel level);   // 比 Critical 重才抢停机
}
```

- ★ 判据是「**比 Critical 重**」而不是「**等于 Critical**」——
  `Emergency` 更严重,必须抢停机;写成 `== Critical` 的话危急级反而不停机(换一种错);
- ★ **不抢停机那条路也打一行日志** —— 原来只有"停了"有日志,
  ⇒ "**没停**"在日志里什么痕迹都没有,下次再查"到底停没停"又只能靠猜;
- ★ `AlarmCleared` 那条**仍然故意没有触发源**(报警恢复 ≠ 机器能自动复工),
  这次没动它,并把这一点写进了头文件。

**测试**:新增 `tst_AlarmTriggerPolicy`(8 条)——
含"hmi.cpp 真的调了共享判据""`tryTransition(AlarmCritical)` 只出现一次"
"报警恢复没有偷偷自动复位"三条**接线点**的钉子。

**负向对照**(`scripts/negctl_alarm_trip.py`):**2 组变异全红** ——
判据改成 `return true`(任何等级都停)红;`hmi.cpp` 改成 `if (true)`(无条件停)也红。
★ 第二组证明**接线点**这条链也被钉住了,不是只验了那个函数本身。

**进程级验证**(两轮 4 分钟,真 socket;为此给 `scripts/short_action_run.ps1`
加了 `-AlarmLevel` 开关与 **J12** 判据):

| 轮次 | 等级 | 抢停机行 | 不抢停机行 | 联动 / 写 |
|---|---|---|---|---|
| 第一轮 | Critical | 74 | 0 | 74 / 74(值全对) |
| 第二轮 | Warning | **0** | **73** | 73 / 73(值全对) |

⇒ 降级成警告之后,**机器不停了,但联动一件没少做**。
★ 两轮都撞上了 G-16 那个竞态(守卫命中 17 / 18 次)⇒ 这两轮的"绿"是真的绿。
★ 这两轮是**连同 G-28 一起、在最终构建上重跑**的(所以下表的 J13 系列也在这两轮里)。

### fix(ui): G-27 —— 「当前支持的功能」对话框里有【三句是假的】

> ★ 详见 `docs/现状.md` 第七节【G-27】。

那个对话框里有三句是假的:

- 「多 PLC:可以配好存进工程文件,**但目前只连第 1 台**」
- 「多台 PLC 同时在线 —— **在做**」
- 「界面上直接加/删 PLC —— **在做**」

**三句全是假的**(2026-11-02 逐条核对):
`PlcConnectionManager` 早就按工程里的 `plcs` 数组**建 N 台 driver**
(`tst_PlcConnectionManager::threePlcs_getThreeDistinctDrivers` 早就钉着);
菜单「PLC → PLC 配置」里**一直**就有添加 / 删除按钮。

⇒ 用户按说明去找"加 PLC"的入口,**找不到** ⇒
**整个多 PLC 功能被当成不存在**。危害不是"文案不准"这么轻 ——
这是**功能说明书在骗人**。

★ 为什么没人发现:那段文字**整段硬编码在 `hmi.cpp` 里**,
而 `hmi.cpp` 不在 `hmi_core` 里 ⇒ **没有任何一条测试能看见它**。
(跟 G-26 同一个形状:主画面逻辑零覆盖。)

★ 顺带核出另一句也不准:报警那条写的是
「报警:上下限、**超时**、确认、声音、导出」——
"超时"**不是一个独立的报警类型**(报警只有两类来源:阈值越限 + 写失败转报警,
**通信超时走的是后者**)⇒ 写"超时"会让人以为有个"超时报警"可以单独配,配了找不到。

**修法**:文案抽成 `src/ui/CapabilityReport.{h,cpp}`,由**事实**驱动:

```cpp
struct CapabilityFacts {
    int  plcCount  = 0;      // ★ 运行时事实:当前建了几台 driver
    bool s7Usable  = false;  // ★ DriverFactory::isUsable("s7")
    bool eipUsable = false;  // ★ DriverFactory::isUsable("eip")
};
```

- ★ 协议那句**不写死**:写死"灰的"的话,哪天真接上了 Snap7 / libplctag,
  这句话**还在骗人** —— 而这个模块存在的**全部意义**就是"不许骗人";
- ★ 「新建工程」那条**保留**:它现在**是真的**没做(`MenuBuilder.cpp:138`)。
  "只写真话"的意思是【真的没有的也要写出来】,不是【只写好消息】;
- ★ 多 PLC 那条还把**入口在哪儿**写出来了 ——
  一个用户要能验证的功能,他得知道**去哪儿找它**。

**测试**:新增 `tst_CapabilityReport`(6 条),其中最要紧的一条是
`multiPlcClaim_isActuallyTrue` —— 对话框【声称】多 PLC 能同时在线,
那就**真的造两台 PLC 出来看是不是两台 driver**。
没有这一条,"声称"就只是一句话,跟原来的谎话一样没有分量。

**负向对照**(`scripts/negctl_capability_report.py`):**3 组变异全红** ——
谎话放回去红;"当前在线 N 台"写死成 1 红;hmi.cpp 不再调共享模块红。
★ 第三组**不用重编**(hmi.cpp 不在 `hmi_core` 里,
测试是**运行时读磁盘上的源码文本**)⇒ 接线点也能被钉住。

### test: 短跑判据新增 J12 + `-AlarmLevel` 开关

`scripts/short_action_run.ps1` 新增 `[string] $AlarmLevel`(把工程副本里的报警
**全部**降级)与新判据 **J12「抢停机跟等级对得上」**。

★ 为什么要这个开关:G-26 修完之后,判据**不能只验**"严重报警会停机",
**还必须验**"警告报警【不】停机" —— 后者才是那个 bug 的形状。

### fix(state): G-28 —— 状态迁移表【从来没被任何测试看过】+ 状态迁移【不留痕】

> ★ 详见 `docs/现状.md` 第七节【G-28】。

**两件事,同一个根。**

**(1) 那张表是"设计",不是"钉子"。**

`hmi.h` 里 `static const QHash<QPair<State, Trigger>, State> kTransitionTable;`
—— 4 状态(`Stopped / Running / Resetting / Fault`)
× 6 触发源(`StartButton / StopButton / ResetButton / ResetTimerFinished /
AlarmCritical / AlarmCleared`)= **24 种组合**,每一格决定"机器现在该切到哪"。

它整张写在 `hmi.h` / `hmi.cpp` 里,而这两个文件**不在 `hmi_core` 里**
⇒ **没有任何一条单元测试能看见它**
⇒ 表里多一条、少一条、改一个目标状态,现场行为就变了,而 CI 一声不响。

**(2) "机器切到哪了"在日志里什么痕迹都没有。**

以前日志里能看见「机器抢停机」那行,**看不见**"状态真的切了" ——
迁移非法的话(已经在 Fault 态,又来一条严重报警),机器照样停在原地,
而那行日志照样在打 ⇒ 正是"**打了日志 ≠ 发生了迁移**"。

★ 跟 G-26 是**同一个形状的第二次事故**:判据写在主画面里 = 没人看得见。

**修法**:

- 判据搬进公共层 `src/state/StateMachinePolicy.{h,cpp}`
  (表的**内容逐条没变**,11 条;
  `hmi.h` 的 `State` / `Trigger` 改成指向公共层的 `using` 别名 —— 枚举跟着判据一起搬;
  `hmi.cpp` 里那张表**整块删掉**);
- **迁移留痕**:每次成功迁移打一行 `[状态机] From --(Trigger)--> To`
  —— 普通迁移走 INFO、**进 Fault 走 WARNING**;
- **状态机就绪行**:启动时打一次 `[状态机就绪] 当前状态=Stopped,迁移表 11 条`。

**测试**:新增 `tst_StateMachinePolicy`(11 条)——
核心是**24 种组合逐格钉死**的真值表,外加
"表里正好 11 条"「`AlarmCleared` 故意没有迁移」"非法迁移**不碰 out**"
"留痕那行的**格式**逐字钉住"「**留痕那行不许再被打回 DEBUG**」。

**负向对照**(`scripts/negctl_state_machine.py`):**5 组变异全红** ——
删条目红 / 改目标红 / 给 `AlarmCleared` 加条目红 /
`hmi.cpp` 不再调共享模块红(不用重编)/
**改留痕那行的格式红**(最阴:格式一改,进程级判据就数不到,
而"数不到"在报告里跟"没迁移"长得一模一样 —— 假绿)。

★ M3(给 `AlarmCleared` 加一条迁移)最要紧:真加上了,
机器会在报警反复越限时【自己爬起来、跑两秒、又自己停】—— 那比停着更危险。

**进程级验证**(两轮 4 分钟,真 socket;判据新增 **J13a / J13 / J13b / J13c**):

| 轮次 | 等级 | 抢停机行 | 不抢停机行 | 进 Fault 的迁移 | 联动 / 写 |
|---|---|---|---|---|---|
| 第一轮 | Critical | 74 | 0 | **1** | 74 / 74(值全对) |
| 第二轮 | Warning | **0** | 73 | **0** | 73 / 73(值全对) |

- **J13a**「状态机这一路的日志是通的」:就绪行 1 条(两轮都有);
- **J13**「机器真的进了 Fault」:第一轮 **1** 条 / 第二轮 **0** 条;
- **J13b**「进 Fault 的是严重报警」:AlarmCritical 触发的 1 / 进 Fault 的共 1;
- **J13c**「进 Fault 只发生了一次」:**1** 条 —— 后面再来的 73 次严重报警
  都是**非法迁移**(表里故意没有 `Fault + AlarmCritical`),状态不变、也不再打迁移行。

★ **第二轮才是这次的重点,而它一开始是个【假绿】**:
J13 说"一次都没进 Fault",但这条判据**本来是有洞的** ——
在 **0 条迁移行**面前,"一次都没进"**恒真**
⇒ **整条日志通路坏掉,判据照样绿**。
第一轮就撞上了:迁移日志打的是 `qCDebug`,而默认日志配置是
`default_level=info` ⇒ **一行都不落盘** ⇒ "迁移行 0 条"分不清是
"状态没切"还是"迁移了但证据被扔了"。
⇒ 两条修法:**①** 留痕那行改到 INFO / WARNING,并用一条用例把级别**钉住**
(免得哪天被人"顺手优化成 DEBUG"又把证据扔了);
**②** 加 **J13a** 作**阳性对照**:先有那行 `[状态机就绪]`,再谈"这一路上没有迁移"。
★ 教训:**一条判据要能说"没有",得先能说"有"。**

### test: 短跑判据新增 J13a / J13 / J13b / J13c

`scripts/short_action_run.ps1` 新增四条判据(为 G-28):

- **J13a**「状态机这一路的日志是通的」—— 阳性对照:
  启动时那行 `[状态机就绪]` 得在。**没有它,J13 就是空断言**
  (整条通路坏掉时,"0 条进 Fault"照样成立);
- **J13**「机器真的进了 Fault」—— 数**状态迁移行**,不是"机器抢停机"那行
  (后者打在 `tryTransition` **之前**,只证明分支走到了);
- **J13b**「进 Fault 的是严重报警」—— 进 Fault 的迁移**全部**由 `AlarmCritical` 造成;
- **J13c**「进 Fault 只发生了一次」—— 后面再来的严重报警都是**非法迁移**,
  状态不变、也不该再打迁移行。

★ J13c 是**多加的一条**:迁移次数对不上,说明"非法迁移"被放行了 ——
那比不停机更危险。

### ▸ 2026-10-30

### fix(instance): G-25 —— 单实例消息无限重放:窗口每 0.5 秒被抢一次焦点

> ★ 详见 `docs/现状.md` 第七节【G-25】。

共享内存里的消息**读完不记"已读"** —— 主实例每 500ms 把**同一条**消息
重新反序列化、重新 `emit messageReceived` 一次:

- `main.cpp` 那个槽每次都 `SetWindowPos(TOPMOST)` → `NOTOPMOST` → `show` → `raise`
  → `activateWindow` ⇒ **主窗口每 0.5 秒被强行拉到前台一次**
  (操作员点别的窗口会被抢回去);
- 每 tick 打 6~8 行日志 ⇒ **一天约 60 万行**。

**修法**:共享内存里加一个协议头 `magic | version | seq | payloadLen`。

- 发送方在锁内把 `seq` 加 1 再写(序号在**发送方**算 ——
  主实例算的话,主实例重启就归零,而旧内容还在,旧消息会被当成新的再处理一遍);
- 主实例记住 `lastSeq`,`seq` 没变 ⇒ **直接跳过**;
- 当上主实例的那一刻先把头部**清干净**(上一任被 `taskkill /f` 强杀时可能留着旧消息);
- 每 tick 的日志 `qCInfo` → `qCDebug`(默认级别 info ⇒ 不落盘)。

**测试**:新增 `tst_SingleInstanceMessage`(5 条)。
★ 这条以前**测不到** —— `checkIncomingMessages` 原来是 `private slot`,
只有那个 500ms 定时器会调 ⇒ 挪成 `public slot`,测试直接调它,
而且**故意不跑事件循环** ⇒ 定时器一次都不转,结果确定。

**负向对照**:撤掉"seq 相同就跳过" ⇒ **正好 3 条红**
(`noMessage_noSignal` / `primaryDoesNotSendToItself` 仍绿)。

### fix(tag): G-24 —— 表达式解析:一行文本能打爆栈,算出来的数没人拦

> ★ 详见 `docs/现状.md` 第七节【G-24】。

体检的 **P1-6** 与 **P2-1** —— 同一件事的两半。

**① 一行文本能打爆栈**:`ExpressionParser` 的 `parseFactor` / `evalNode` /
`collectVars` / `freeNode` 全是递归,全文**无深度计数、无长度上限**
⇒ 5000 层括号 = 15000 个栈帧 ⇒ Windows 主线程 1 MB 栈溢出 ⇒ **进程直接死**
(无异常、无日志、无栈回溯)。而表达式是可以由**人**给的(CSV 导入列 /
表达式框 / 手改的工程文件)。

★ 体检差点漏掉的第二条路径:`1+1+1+…` 解析期是循环【不长栈】,
但拼出的是**左倾二叉树** ⇒ 求值期与释放期照样爆栈。

**② 算出来的数没人拦**:除法用 `qFuzzyIsNull`(阈值 1e-12)把 `1/1e-13`
判成"除零"(报错指错了地方);`l/r` 溢出得 **Inf** 直接进变量还能继续传播;
`Inf - Inf` 得 **NaN** 而 `err` 是空的 ⇒ 上游连一句 warning 都不打。

**修法**:

| 改哪 | 怎么改 |
|---|---|
| `ExpressionParser.h` | 三个上限提成公开常量:长度 **1024** / 嵌套深度 **64** / AST 节点数 **256** |
| `parseExpr` | 入口先判长度 |
| `parseFactor` | 深度闸(深度计数用 **RAII 守卫**,手写 `++/--` 一定有漏的分支) |
| `track()` | 建节点时记数,超限就**把整棵子树一次性放掉**(调用方不许再 free —— 那会 double free) |
| `freeNode` | 递归 → **迭代**(显式栈)⇒ 释放期栈深度与 AST 深度无关 |
| 除法 | `qFuzzyIsNull(r)` → `r == 0.0` |
| `Parser::eval` | 结果**必须有限**:Inf/NaN ⇒ 失败 + 明确错误信息 |

**测试**:新增 `tst_ExpressionParserLimits`(14 条)。
**负向对照 7 组全红** —— 其中 **2 组是进程直接爆栈死掉**
(撤掉深度闸 + 放宽长度上限;`freeNode` 改回递归)。

★ 对照还揪出**我自己两条假绿**:

1. 手工搭的 10 万层链,**根节点记成了链头** ⇒ `freeNode(head)` 只走到第一层
   ⇒ 递归版也不崩、还泄漏一整条链。是对照让它现原形的。
2. 溢出用例最初写成 `1e308 * 10`,而这个解析器**只认纯数字、没有指数写法**
   ⇒ 报的是 `trailing chars at pos 1`,**压根没测到溢出**。
   改用 10^160 的纯数字字面量才真的走到那条路。

### fix(tag): G-23 —— 派生变量:存不住、算不出、还冒充寄存器

> ★ 详见 `docs/现状.md` 第七节【G-23】。

体检给出的第三条是"派生变量"这一组,它最后拆成**三件独立的事**:

1. **存不住**:`expression` 字段**从来没进过 JSON**
   ⇒ 派生量存盘后变回**普通变量** ⇒ `PollScheduler` 去读 **plc1 的 0 号寄存器**,
   把现场数据顶掉计算结果(**不报错、不告警** —— 静默失败)。
2. **算不出**:`VariableManager` 的注释写着"依赖的 variable setValue 时自动触发重算",
   而**代码里一行 `connect` 都没有**
   ⇒ PLC 回包 / UI 改值 / 联动写源变量,派生量一律**纹丝不动**,画面显示的是上一次的旧值。
3. **冒充寄存器**:派生量 `address=0` 那是**真的 plc1 0 号寄存器**
   ⇒ 界面改一下就 `markDirty` → `WriteScheduler` 把它**发给现场**。

**修法**:`expression` 进 JSON(普通变量写空串)+ 读回时**先解析后建对象**并恢复派生标记
与依赖;表达式不合法 / 依赖不存在 ⇒ **整个加载失败**并点名是哪个派生量缺了哪个依赖
(检查放在**所有变量加载完之后** —— 派生量可以引用排在它后面的变量);
`VariableManager` 接上 `Variable::valueChanged` ⇒ 自动重算
(**队列 + processed 集合**:派生链会连锁、环最多转一圈、不爆栈;
依赖**存在但还没值** ⇒ 静默跳过,依赖**压根不存在** ⇒ 明确警告);
`Variable::setValue` **拒收**对派生量的写。

**测试**:新增 `tst_DerivedVariable`(13 条)+ `tst_PollSchedulerDerived` 加 1 条
("从工程文件读回来的派生量**永不被轮询**")。负向对照 **5 个变异全红**。

★ **顺带挖出一条【假绿】用例**:`tst_PollSchedulerDerived::derivedValue_isNotOverwrittenByRegisterZero`
原来写的是 `speed->setValue(3)` —— `int` 给 `Int16` 变量,而 `Variable::setValue`
做类型校验**拒收** ⇒ 两个源变量从头到尾**没有值** ⇒ 派生量算不出来
⇒ `QCOMPARE(after, before)` **恒真** ⇒ 那条"盯**值不被寄存器顶掉**"的用例
**从写下来那天起就是假绿** —— 它压根没测到"被顶掉"这件事。

★ 那条用例原来还钉了一句 `QCOMPARE(after, before)`(= "派生量的值不被任何人改"),
**这个钉法本身是错的**:源变量变了,派生量是它的函数,**就该**跟着变 ——
要求它不变等于要求派生量**撒谎**。⇒ 改成钉真正的不变式:
① 派生量**永远等于**源变量的表达式算出来的值;② 派生量**永远不是**某台 PLC 的 0 号寄存器内容。

### fix(ui): G-22 —— "写被拒"这件事【没有任何人能听见】

> ★ 详见 `docs/现状.md` 第七节【G-22】。

**根因**:`writeRejected` 这个信号**只声明在 3 个子类上**
(`ValveControl` / `PumpControl` / `MotorControl`,`ToggleControl` 连声明都没有),
而且**全仓库没有任何一处 `connect`** ⇒ 信号发出去,**进了虚空**。
⇒ 运行时点完一个没接线的控件,屏幕上零反馈、日志里只有一条 `qWarning`,
现象跟"我压根没点到"**一模一样**。

**修法**(三件事,少一件都不算修好):
① 信号**上提到基类** `ControlBase`;② 生产环境里**唯一的接收方**是 `RuntimeCanvas`
—— 浮层红条 + 日志一条;③ `ControlBase::notifyWriteRejected` **审计留痕**
("点了但没写成"必须查得到)。

★ 红条是**浮层**而不是放进布局:放进布局,显示的瞬间画布整体下移 28 像素 ——
运行时看到的元件位置就跟编辑器摆的不一样,操作员点同一个元件会**点偏**。
★ 接在 `RuntimeCanvas` 而不是 `hmi.cpp`:`hmi.cpp` 不在 `hmi_core` 里 ⇒ 那里接的逻辑**测不到**。

**测试**:负向对照 —— 拆掉 `RuntimeCanvas` 那行 `connect` ⇒ **正好 1 条红**。

### fix(ui): G-21 —— 运行时画面上,没接线的控件点一下会【本地翻】

> ★ 详见 `docs/现状.md` 第七节【G-21】。

**现象**:运行时画面上摆了个没接线的阀门,操作员点它一下 ——
**画面显示"开"**,而 **PLC 纹丝不动** ⇒ 操作员据此判断管路状态
(阀门背后可能是高压管路)。

**修法**:判据放**基类** `ControlBase::mayFlipLocallyAsPreview()` ——
编辑器 = **本地翻**(预览,作者在摆件);运行时 = **绝不翻**,而且**要说出来**。
4 个控件各写一遍必然漏一个,所以判据只放基类。
编辑器那半**不许**误伤(那是把静默失败换成另一个:作者以为控件坏了)
⇒ 专门留了三条用例钉住"编辑器里点一下仍然本地翻、仍然不算被拒、不写审计"。

**测试**:负向对照 —— 判据永远返 true ⇒ **正好 6 条红**(运行时那 5 条 + 审计那 1 条)。

### fix(plc): G-20 —— 调试面板的从站号被 `ok` 覆盖 ⇒ 写请求变成【广播写】

> ★ 详见 `docs/现状.md` 第七节【G-20】。

**根因**:同一个 `ok` 被用了两次 —— 从站号栏 `toInt(&ok)` 的失败结果
被紧接着的地址栏 `toInt(&ok)` **覆盖** ⇒ 校验检查的是**第二次**的结果
⇒ 而 `toInt` 失败时**返回 0** ⇒ `slaveId = 0` ⇒ **Modbus 广播地址**
(发给总线上**每一台**设备),界面上还显示"写成功"。

★ 更狠的是第二条路:**"连不上→排队→连上→发"**里 `executePendingModbus()`
**重新读了一遍 UI 上的文本** —— 那一读**绕过了全部校验**。

**修法**:整块搬进**公共层** `src/plc/ModbusRequestParser.{h,cpp}`
—— **先解析、后动作**,返回一份**已经校验过**的 `RequestSpec`;
`pendingModbus_` 的类型从 `PendingModbusRequest` 换成 `RequestSpec`
⇒ **排队的就是刚校验过的那一份**(含从站号);`executeModbus()` 不再碰 UI。

★ 这条以前【测不到】:解析逻辑**全写在 `hmi.cpp` 里**,而 `hmi.cpp` **不在 `hmi_core` 里**
⇒ 单测**编不到**它 ⇒ 以前的测试只能"抄一份跑"(测的是副本,不是生产代码)。
搬到 `src/plc/` 之后,测试调的是**生产用的同一个函数**。

**测试**:新增 `tst_ModbusRequestParser`(纯逻辑、只依赖 QtCore):
从站号非数字 ⇒ 失败、**绝不返回 0**;从站号 **1-247**(0=广播、248-255=保留,都拒);
地址 0-65535;寄存器 读 1-125 / 写 1-123,位 读 1-2000 / 写 1-1968;
写值列表**保留 `0x` 前缀**,而从站号/地址**只认十进制整数**。

### fix(logging): G-19 —— 日志目录打不开时,每条日志都重试一次(P0 → P2)

> ★ 详见 `docs/现状.md` 第七节【G-19】。

**★ 本条首先是【推翻我自己的一个 P0 结论】★**
体检时我给的 P0-1 是"日志文件打不开 → `messageHandler` 里 `qWarning` → **重入**
`messageHandler` → 二次 `lock` 同一把非递归 `QMutex` → **同线程死锁**"。
探针 `tst_QtReentryProbe.cpp` 实测:**Qt 6.8.3 不会重入自定义消息处理器**
(handler 内部再打一条日志,Qt 交给**默认 handler**,自定义 handler 一次都没被重入,
实测 `entered=1 / reentered=0`)⇒ **那条死锁链不成立**,本条 **P0 → P2**。

**真正的缺陷(P2)**:日志目录打不开时(磁盘满 / 无写权限 / 配置路径写错),
每**一条**消息都走一遍 `QDir().mkpath()` → `QFile::open()` → 报错
⇒ **stderr 被刷爆、CPU 白烧,而日志文件一个字也没写进去**
—— 典型的"**失败路径比成功路径还吵**"。

**修法**:`State` 加 `fileBroken`(打不开一次就记下来,**不再每条重试**;
等【换日】或【换配置】才再给一次机会);
handler 内部改用 `fprintf(stderr, ...)` 不走 `qWarning`
(出来是**裸文本**,而且**不受本模块的级别过滤控制**);
抽出 `closeCurrentFile()`,`delete` 后**立刻把指针置 `nullptr`**
(原来那一瞬间是**悬垂指针**);`applyConfig()` 复位 `fileBroken`;
暴露 `Diagnostics{reentryCount, openAttempts}` 让测试能**精确**断言"没有反复重试"。

★ 留下的 `reentryCount` 在今天的 Qt 上**恒为 0** —— 它不是"修好了"的证明,是**哨兵**:
哪天 Qt 改了这条语义,它会**先红**,而不是等到现场发现程序不动了。

★ 教训:**"我以为会死锁"和"实测会死锁"是两件事** ——
凡是说"这会死锁/这会崩"的结论,**先写个探针把它跑一遍**。

### fix(trend): G-18 —— 趋势曲线会【少一个点】,根因是一个 1 毫秒的时钟竞态

> ★ 详见 `docs/现状.md` 第七节【G-18】。

**现象**:变量变了,曲线却没多一个点。
GitHub Actions 上 `tst_Trend` 红过(2026-10-22,run #18),但**日志里一行断言原文都没有**
⇒ 它以"偶发、未复现、没取到断言原文"的形式**在本仓库悬了两个月**(10-25 / 10-26 各记一次)。

**根因**:`TrendWidget::onVariableChanged` 取了**两次**时钟 ——
窗口上界 `currentDateTime()` **先**取、数据点时间戳 `currentMSecsSinceEpoch()` **后**取。
两次读之间只要跨过 1 毫秒边界,`nowMs` 就比窗口上界大 1ms
⇒ 而判的是 `nowMs > to ⇒ 不在窗内 ⇒ 丢` ⇒ **这个实时点被当成"窗外"扔了**。
实测**单点丢点率约 2%**,而且**一条日志都没有** ——
曲线上持续有缺口,用户看到"曲线偶尔少一个点",查不出原因。

**修法**:**只取一次时钟**,窗口和数据点共用同一个"现在"
(`rangeWindow()` 改成收 `now` 参数、内部不许再取时钟;`reloadFromHistory()` 同样)。

**回归钉子**:`tst_Trend` 新增 `realtimePoint_isNeverDroppedAtWindowEdge`
—— 一个用例函数里连做 200 次(单次撞上只有 2%,一次断言等于没钉)。
负向对照:带 bug 的代码 **20/20 红**(第 1…189 次随机丢点);修复版 **100/100 绿**。

**附带记一笔(比修复本身更值钱)**:
"修完还是红"查下来是**编译产物里留着旧代码** ——
用 `Copy-Item` 恢复源码会**保留旧 mtime**,若比已编译的 `.obj` 还旧,
ninja 判定"已是最新" ⇒ **不重编** ⇒ 跑的还是带 bug 的旧实现。
⇒ 规矩:恢复源码用 `git apply` / `git checkout --`;
**恢复后核对构建日志里有没有 `Building CXX object ...TrendWidget.cpp.obj` 这一行**
(只有 `Linking` 没有 `Building` ⇒ 源码根本没进编译)。

### ▸ 2026-10-28

### feat(soak): SOAK-W —— 24h 长跑的写侧闸(整体重做)+ BUGFIX-E3 修完

> ★ 详见 `docs/现状.md` 第七节【G-17 §六之六】。

**背景**:BUGFIX-E1 修之前是"读 547 次全成功、写 604 次全被拒、0 帧落地",
而长跑的活体判据(SOAK-6)**只看读** ⇒ 那种情况下**照样绿**。
⇒ 长跑里必须有一道**独立的写侧闸**。

**★ 原设计被三条实测推翻,整个换掉 ★**

| # | 实测 | 推翻了什么 |
|---|---|---|
| 1 | 拒收行是 `qCWarning` ⇒ **默认级别就看得见** | "必须开 debug 才看得见"(错) |
| 2 | 开 `hmi.comm=debug` ⇒ 893 行/分 ⇒ 24h ≈ 129 万行,而 `Get-LogSince` `limit=50000` **到顶就停止读** ⇒ 只看得到前 0.9 小时 ⇒ **所有判据被截断** | "长跑要写 `hmi.json`"(它会毁掉整轮) |
| 3 | 真断线**不产生**"Modbus 错误"(那在 UI 层,`onSocketError` 故意不发 `errorOccurred`),且断线会作废排队写 | 整套"时间窗口猜环境 vs 缺陷"的判法 ⇒ **必然误报** |

**改成:让程序自己说。** `ModbusMaster` 加一条 **INFO 级 / 60 秒一条**的写侧统计行
(累计计数 + 拒收原因分类)。"环境问题还是缺陷"由**程序在它知道原因的地方**判定
(`None`/`NotConnected`/`Invalid`/`QueueFull`/`SendFailed`),
harness 只负责取数 + 判恒等式 + 跟从站日志交叉核对。

**三条会计恒等式**:①`已发出 == 成功 + 失败 + 在途写` ②`排队 == 排队发出 + 排队作废 + 在队`
③`拒收 == 未连+非法+队列满+发送+缺陷`。任何一条残差 ≠ 0 ⇒ FAIL。

**fix(BUGFIX-E3)**:写请求收到 **Modbus 异常响应(FC|0x80)** 时,
`finalizeErrorReply` **只给读发 `readFinished`** ⇒ 写永远收不到 `writeFinished`
⇒ `WriteScheduler::pending_` 永久泄漏 ⇒ `inflightPerPlc_` 降不下来
⇒ **那台 PLC 从此再也不写任何东西,而且零日志**。

**★ 判据自己也有一个假绿(现场挖出来的)★**
`Get-WriteSideStats` 只报窗口增量 ⇒ 窗口里**只有一条**统计行时增量恒为 0,
判据报"写尝试 0 次(没写过)"—— ★ **事实相反的话** ★
(那一行明明写着 `尝试=541 拒收缺陷=541`)。
**修法**:坏路径(拒收缺陷/队列满)按**绝对值**判(坏路径是二进制的属性,不是窗口的属性),
流量按**增量**判;算不出差时明说"**验不全**",**不再说"没写过"**。
⇒ 同一行日志:修前 `UNKNOWN`(exit 4)→ 修后 **`FAIL`(exit 1)**。

**实测(2026-10-28)**:

- 现场级负向对照(基线 / 退回拒收 / 恒拒收 / 还原)⇒ **绿 / 红 / 红 / 绿**;
  ★ 变异①那一轮从站收到 **39** 个 FC6(**值全落地**),而老判据**是绿的** ⇒ 首次拿到硬证据。
- 判据对照脚本:**91 断言全绿**;把修复退回增量口径后,**用例 9b 立刻红** ⇒ 用例不空转。
- 短跑冒烟(0.25 h):应用 `成功=7` / 从站 `FC6=7` ⇒ **完全对得上**。
- ★ **「排队 > 0」在真日志上跑出来了**(原来只有手写样本):
  撞车轮(poll=50 / wave=8 / 延迟 120ms)⇒ **排队 72/76**,恒等式②残差 **0**,
  `soakw_field_check.ps1` 判 **PASS**。⇒ 恒等式②不再是一条空断言。

**★★ 但同一天实测又推翻了一条设计:「加 120ms 回包延迟就能撞上写排队」★★**

- 换到 **24h 工程的真实节奏(poll=200ms)** 再测 ⇒ 连跑 **6 轮、约 360 次写,排队全是 0**。
- **机制(从真日志时间戳量出来的)**:写**排队**的唯一条件是
  「发写那一刻在途槽被读占着」;而**下一读什么时候发由 poll 决定**、
  **写什么时候发由报警延时 m 决定** —— 两者**先后**才是杠杆,**延迟大小根本不是**。
  实测(poll=200,m=95):写滞后上一读回包 115~217ms,下一读发出滞后 312~437ms
  ⇒ 写**永远**在下一读之前 ⇒ 槽必然空着。
- ⇒ **仓库里 `soak_project.json` 用的是 m=50,远小于 poll=200 ⇒ 结构上撞不上**
  ⇒ 24 小时里那条通路一次都不会被走到 ⇒ **闸修好了但没对准它要验的那条路。**
- **修法**:`run_soak.ps1` 加 `-AlarmMinDurationMs`(默认 **190**),
  把**工程副本**的 m 抬到 190(**仓库原件一个字不改**)。
  实测:m=190 ⇒ 排队 12~19%(24h 约 458 次联动 ⇒ 期望撞 55~87 次);
  m=250 ⇒ 54%(排队变常态,反而测不到"多数时候不撞")。
- ★ **相位会不会漂走也验过了**:24h 波形 376.991s 跟 200ms 网格**不整除**
  ⇒ 每半周期漂 95.6ms ⇒ 用 wave=37.699(漂移率不变)实测 **排队 1/19** ⇒ 照样撞得上。

**★★★ 报告侧也补了一刀:排队=0 时必须说清【这条通路这轮走不走得通】★★★**

- 原来那句"排队 0 次 —— 没撞上车"有个致命含糊:**"没撞上"可以是两件完全不同的事** ——
  ① 撞得上但这轮联动次数太少(期望撞上 < 1);
  ② **撞都撞不上**(m 远小于 poll)⇒ 通路压根没被走到
  ⇒ 报告分不清这两件事,读报告的人就会以为闸验过了。
- 修法:报告生成时**读这一轮实际用的那份工程**(副本),按 **r = m / poll** 分三档
  (档位是**实测**的,不是推算):`r<0.6` ⇒ 基本走不通(实测 r≈0.48 ⇒ 0/360);
  `0.6≤r≤1.0` ⇒ 走得通但不是常态(实测 r≈0.95 ⇒ 12~19%);
  `r>1.0` ⇒ 大概率撞上(实测 r≈1.25 ⇒ 54%)。
- ★ **不能用"m<poll ⇒ 走不通"的二分法** —— **m=190 < 200 却照样撞 12~19%**
  (写滞后与下一读滞后两段区间各自都有几十 ms 抖动,会交叠)。
  ★ 这个二分法**是我自己写完测的时候被打脸的**(m=190 被判成"走不通")⇒ 改成按比值分档。
- ★ 顺带修掉一个**会误导人的提示**:原来"排队 0"给读者的建议是
  "给从站加 `--reply-delay-ms 120`" —— ★ 那正是被上面推翻的说法 ⇒
  改成"把 min_duration_ms 抬到逼近 poll",并明写"**不是**加回包延迟"。
  (`run_soak.ps1` 里 `$SlaveReplyDelayMs` 的注释一并更正 ——
  原文"120 是实测撞车率最高的值"是**在 poll=50 下测的**,被错误推广到了 poll=200。)

**改动文件**:`hmi/ModbusMaster.{h,cpp}`、`hmi/tests/tst_WriteStatsFormat.cpp`(新)、
`hmi/tests/tst_ModbusWriteQueue.cpp`、`hmi/tests/CMakeLists.txt`、
`scripts/long_run.ps1`、`scripts/verify_soakw_write_side.ps1`、
`scripts/soakw_field_check.ps1`(新)、`scripts/run_soak.ps1`、`scripts/test_slave.py`。

### ▸ 2026-10-27

### fix(alarm): 报警→联动→PLC 写【整条通路 24 小时一次都没跑通】—— 一条从没生效过的"停机"联动

> ★ 详见 `docs/现状.md` 第七节【G-15】。

**现象**:24 小时长跑(`soaks/20261021_164804`,1443.4 分钟 / 39 万次读 /
**0 失败** / 无崩溃)跑完,从站那边却数出这个:

| 观察点 | 实测 |
|---|---|
| 从站 `FC3 读` | **390369** |
| 从站 `FC6 写` / `FC16 写` | **0 / 0** |
| 应用日志 `[Action]` 行 | **0** |
| 应用日志 `hmi.alarm` 分类的行 | **0** |

**读一直在跑、写一次没发生** —— 范围缩到"报警触发了、联动接上了、但值没写进去"。
而那两条联动是 `"温度高"/"温度低" → Speed 写 0`,**在现场就是"温度高就停机"** ——
一条从来没生效过的安全动作。

**根因**(BUGFIX-C5):`Variable::setValue` 的类型校验是**严格 typeId 相等**
(`Variable.cpp:35-45`),`UInt16` 只认 `QMetaType::UShort`(36);
而 `write_value` 是 JSON 的 `0` → `QVariant(LongLong)`(**typeId 4,实测**)→
`4 ≠ 36` → `Rejected` → **不 `markDirty`** → `WriteScheduler` 永远看不到这个变量
→ 整条写通路一次都没被用过。

> ★★ **一个必须写下来的实测事实:JSON 的整数 → `QVariant(LongLong)`,不是 `QVariant(Int)`。★★**
> 这一点我**凭 Qt 头文件推断过两次,两次都错**。最后是编了探针挂真 Qt 6.8.3 跑出来的:
>
> | JSON | typeId | typeName |
> |---|---|---|
> | `0` / `-1` / `70000` | 4 | `qlonglong` |
> | `0.5` | 6 | `double` |
> | `"0"` | 10 | `QString` |
>
> 理由:Qt 6 的 `QJsonValue::Type` 里**没有单独的 Integer**,
> 但"枚举里只有 Double"**不等于** `toVariant()` 给 Double。
> ⇒ 全仓凡是说"JSON 的 0 → QVariant(Int)"的注释,**全都是错的**,已全部改正。

★ **同一个洞有两个独立实例**(所以两条路都要修):JSON 那条是 `LongLong(4)`,
C++ 字面量 `addMapping(..., 0)` 那条是 `QVariant(Int)`(2) ——
而 `Variable::DataType::UInt16` 的**枚举序号正好也是 2**,
只测 JSON 那条会漏掉这条。

**修法**:**在调用方适配**,不放松数据层(`Variable` 的严格性有测试在守,
而且"严格"是对的 —— 数据层就该知道自己值的类型)。本项目既定做法同
`tst_ControlBaseWrite.cpp:188`、`Binding.cpp:130-138`,这次把那份适配**抽出来共用**:

- **新增 `hmi/src/util/ValueCoercion.{h,cpp}`** —— `coerceToDataType(QVariant, Variable::DataType)`。
  ★ **负数写进 UInt16 一律拒掉,不许静默回绕成 65535** ——
  写个 -1 结果寄存器变最大正数,现场表现是"我明明要停机,结果设备跑到了最高速",
  这比直接报错危险得多。已经是目标类型的值**原样返回**(float→float 走一遍转换会丢精度)。
- **`hmi/ActionManager.cpp`** —— 写之前先适配;适配不了 / `setValue` 返 `Rejected`
  一律 `qCWarning` + `return`,**不 `markDirty`、不 `emit actionExecuted`** ——
  审计不许记"已执行"而 PLC 没收到。
- **`hmi/hmi.cpp` 的 `initActionManager`** —— 那个字面量 `0` 也显式转好。
  这里转比在 `ActionManager` 里转**更早**:mapping 存的就是已经对类型的值,
  连"写进工程文件"这条路(`Project::saveToFile` 原样写进 JSON)也是对的。
- **新增 `hmi/src/alarm/ActionWiring.{h,cpp}`** —— 把 `alarmTriggered → onAlarmTriggered`
  这根 connect 从 `hmi.cpp` 里抽出来,`hmi.cpp` 和测试调**同一个函数**
  (`Qt::UniqueConnection` 兜住重复连接 —— 重复连接的表现是"停机动作执行两次")。
  ★ 理由跟 `MenuBuilder` / `AlarmTablePresenter` 一模一样:
  **写在 `hmi.cpp` 里的逻辑,测试只能复制一份跑 —— 测的是副本。**

**短跑实测**(`scripts/short_action_run.ps1 -Minutes 4`,产物 `soaks/short_20261025_220042`):

| 观察点 | 实测 |
|---|---|
| 进程退出码 | **0** |
| 从站 `FC6 写帧` | **3**(全部 `FC6 写 addr=2 value=0`) |
| 应用日志 `[Action]` 行 | **3** |
| 读回 `Speed=0` 的 `FC3` 行 | **66** |
| 轮询统计最后一行 | `发出=1091 成功=1091 失败=0 在途=0 PLC=1 变量=3` |

从站日志的时间线(逐字抄):

```
FC3 读 addr=0 count=3 → [8, 88, 87]     ← 写之前,Speed=87
FC6 写 addr=2 value=0                    ← ★ 从站真的收到了写
FC3 读 addr=0 count=3 → [8, 88, 0]      ← ★ 写完之后,Speed 读回是 0
```

**写-读回环闭合。** ★ 判据是**从站日志的写帧计数** ——
不是应用日志里那行 `[Action] ... = 0`(那是应用**自称**执行了),是**从站真的收到**。

**整链负向对照**(`scripts/negctl_action_integration.py`,三阶段):

| 阶段 | 退出码 | 从站写帧 |
|---|---|---|
| ① 基线 | 0 | **2** |
| ② 变异(拆掉类型适配) | 1 | **0** |
| ③ 还原 | 0 | **2** |

★ **拆掉守卫必须变红,还原必须变绿** —— 这是"这测试到底有效无效"的唯一判据。

> ★★ 这个 harness 自己踩过一个坑,记下来是因为太容易再犯 ★★
> 三个阶段**共用一个 `-OutDir`**,而从站日志是**追加模式**写的 ——
> 第②轮数出来的"写帧"里**混着第①轮的**,变异明明咬住了,判据却报"绿"。
> **假绿比假红更坏** —— 它会让人以为验证过了。
> 修法:每轮一个独立目录(`negctl_int_<tag>_<pid>`),跑之前 `shutil.rmtree`。

### test(alarm): 新增 `tst_ActionWrite` —— 端到端钉住"报警→联动→PLC 写"

走**真的** `Project::loadFromFile`(不手工 `addMapping` ——
手工 add 就等于"测副本",生产里 JSON 那条路还是坏的),钉四件事:
① 工程 JSON → 联动 mapping → 报警触发 → 变量被写成**正确类型的值**;
② 写出去的**值本身**编码身份(不是"发了一次",是"发的是 0");
③ 类型适配的**边界** —— 负数写不进 UInt16(不许静默回绕成 65535);
④ 装不上驱动时**不许**假装写成功(不许撒谎的审计)。

另有 `scripts/negctl_action_write.py`(单测层负向对照,4 个变异全部变红):
M1 拆掉类型适配 / M2 负数改成静默回绕 / M3 拆掉 `WriteScheduler` 的 dirty 检查 /
M4 抽掉 `bindActionToAlarms` 的 connect —— **全部变红**。
### fix(poll): 轮询回包会把联动刚写的值【冲掉】—— 发出去的是另一个数

> ★ 详见 `docs/现状.md` 第七节【G-16】。
> ★★ 这是上一条(G-15)【第八节】自己列出来的"已知,本次没修",这次修掉了。

**现象**:联动(`"温度高" → Speed 写 0`)执行后,在动作写完到
`WriteScheduler` 下一拍(100ms)之间,轮询回包到了:

```
t=0        动作把 Speed 设成 0 并 markDirty      -> 本地值 = 0
t=0~100ms  轮询回包带着【PLC 里的旧值 100】
           -> 原来这里无条件 v->setValue(100)     -> 本地值被冲回 100
t=100ms    WriteScheduler 下一拍【现取 v->value()】-> 发出去的是 100,不是 0
```

**现场表现**:界面显示停机成功、审计记着"写了 0"、**PLC 上跑的还是老转速**。
(`buildWritePayload` 是在 `onTick` 里**现取** `v->value()` 的,不是动作那一刻拍下来的。)

**★ 为什么这个洞能活这么久 —— 仓库里早就有人写下它,然后绕开了它:**

- `tst_PlcMultiServerE2E.cpp:567-596` 的注释逐字写着
  "读会 setValue 覆盖本地值,而 WriteScheduler 在 onTick 里现取 v->value(),
  两者一起跑就有真实竞态" —— **判断是对的**,但它把这事当成了**测试的障碍**,
  不是**一个 bug**。于是被"测试绕开"而不是"代码修掉"。
- 本该抓住它的 `tst_ActionWrite.cpp`,mock 的 `sendReadRequest`
  是 `return true;` —— **什么都不做** ⇒ 那个文件里没有任何一条用例碰得到读通路,
  而这个 bug **整个住在读通路上**。

**修法**:

- `hmi/PollScheduler.cpp`(`onDriverReadFinished`)加守卫:
  `const bool writePending = v->isDirty() && v->access() == Variable::Access::ReadWrite;`
  —— **只跳过 `setValue` 一行**,`setQuality(Good)` / `emit rawRead(v, raw)` /
  `nextPollAtMs_` **三样照做**。理由(每一条都有代价):
  跳过 `setQuality` ⇒ `ThresholdAlarmChecker::onRawRead` 头一行
  `quality == Good` 不成立 ⇒ **整个报警系统对这个变量哑掉**;
  跳过 `rawRead` ⇒ **报警不再触发**,而**报警正是联动的触发源**;
  跳过 `nextPollAtMs_` ⇒ 每帧都重发读请求 ⇒ **把总线打满**。
- ★ 条件里带 `access() == ReadWrite` 是必须的:`WriteScheduler::onTick` **只发**
  `ReadWrite` 的变量,而 `ActionManager` **不检查 access** ——
  联动配了只读变量的话,它会被标脏却**永远写不出去**,
  这时候保护它的读回 = 那个值**永久停在联动写的值上**(引入一个新的"值不刷新"故障)。
- `hmi/WriteScheduler.{h,cpp}`:新增 `pendingSentValue_`,
  在 `buildWritePayload` **之后**取 `sentValue` 登记,`onWriteReply` 里
  `e.newValue = sentValue;` —— 审计记的是**实际发出去的那一帧**,不再是 reply 时刻现取。
  ★ 这跟旁边那行 `e.plcId` 用"发出时的 plcId"是**同一个教训的两面**
  (那边防"变量在途时被改归属",这边防"变量在途时本地值被改")。

**测试**(`tst_ActionWrite.cpp` 加 4 条,全文件 17 -> 21 条):
mock 改成**记下请求但不自动回包**,回包由测试用 `deliverReadReply()` 决定何时到 ——
★ 这个 bug 的 essence 就是**时序**,自动回的话测的就不是那个竞态了。
(`pendingCount()` 也改成把读算进去 —— 生产里 `ModbusMaster` 读和写共用一个在途槽。)

| 用例 | 钉的是哪条边 |
|---|---|
| `pollReply_doesNotOverwriteTheValueAnActionJustWrote` | 值不被冲掉 **+ 发出去的那一帧是 0** |
| `pollReply_stillFeedsTheAlarmSystem_whileAWriteIsPending` | **只**跳 `setValue`(报警还在响) |
| `readOnlyVariable_isStillOverwrittenByPollReply` | `access()` 那一半(只读变量照常被覆盖) |
| `auditRecords_theValueActuallySent` | 审计记的是**发出时**的值 |

> ★★ **其中两条的第一版是【假绿】的,记下来免得再犯:**
> ① 报警第一版挂在**另一个**变量上(只读的 `Temperature`),dirty 的是 `Speed`
>    —— 于是"跳过整个分支"这个变异**测不出来**。改成挂在 dirty 的那个变量上。
> ② 审计第一版靠"轮询回包冲掉值"来制造差异,但那个冲掉**已经被守卫挡住了**
>    ⇒ 两个值都是 0 ⇒ **把审计的修复撤掉照样绿**。
>    改用"reply 回来之前本地值被改成 77"来制造**必然**的差异。
>    ★ 一条假绿的测试比没有测试更坏:它让人以为这条路被守住了。

**负向对照实测**(`scripts/negctl_action_write.py`,9 个变异):

| # | 变异 | 实测 |
|---|---|---|
| — | **基线** | `21 passed, 0 failed` |
| M1 | 拆掉 `ActionManager` 的类型适配 | `12 passed, 9 failed` |
| M2 | "负数拒绝"改成静默回绕 | `20 passed, 1 failed` |
| M3 | 拆掉 `WriteScheduler` 的 dirty 检查 | `19 passed, 2 failed` |
| M4 | 抽掉 `bindActionToAlarms` 的 connect | `11 passed, 10 failed` |
| **M5** | **拆掉 `PollScheduler` 的 `isDirty` 守卫** | **`19 passed, 2 failed`** |
| **M6** | **守卫写宽了(不判 `access`)** | **`20 passed, 1 failed`** |
| **M7** | **跳过整个分支(报警一起被打死)** | **`19 passed, 2 failed`** |
| **M7c** | **只跳过 `rawRead`(`setQuality` 还在)** | **`20 passed, 1 failed`** |
| **M8** | **审计改回 reply 时刻现取 `v->value()`** | **`20 passed, 1 failed`** |
| — | **还原后** | **`21 passed, 0 failed`** |

★ M7c 是最有说服力的一条:M7 会被"质量没设成 Good"那条断言先抓住,
**没证明**"报警那条断言本身有效";M7c(只跳 `rawRead`、留 `setQuality`)
**只有报警那条用例红** —— 那才证明那条断言**自己**是有效的。

> ★★ 过程中**脚本自己坏了两处**,都记在 `docs/现状.md`【G-16】第六节:
> ① `shutil.copy` **保留 mtime** ⇒ ninja 判定"不用重编" ⇒ 跑的还是被变异的二进制
>    ⇒ 现在还原之后一律 `touch()`。
> ② `"0 failed" in "10 failed"` —— **子串匹配**,M4 明明红了却判成"还是绿的"
>    ⇒ 现在改成解析出整数(`failed_count()`)。

**全套测试**:`100% tests passed, 0 tests failed out of 97`(65.81 秒,2026-10-26 实测)。

⚠️ **本次没有重跑 24 小时长跑** —— 那需要用户明确许可。
★ 而这次修的**恰恰是长跑最该验的那条通路**:修好 BUGFIX-C5 之后联动**真的**开始写 PLC 了,
于是这个洞**第一次有了生效的机会** —— 修之前它被"联动一次都没执行过"掩盖着。
⇒ **先修这个、再投长跑**,顺序不能反。


### test(action): 短跑判据从"数写帧"改成"查写出去的值" —— 并且**先证明它是假绿**

> ★ 详见 `docs/现状.md` 第七节【G-16】第十节。
> ★★ 这一条是**给上面那个 G-16 修复补的现场级验证**。
>   上一条只有【单元层】的负向对照(改源码 → 编测试库 → 跑 `tst_ActionWrite`),
>   没有【现场层】的:没有真的跑起进程、没有真的过网线、
>   没有真的看**从站从网线上收到的字节**对不对。

**旧判据的洞**:它只做两件事 —— 数 FC6/FC16 写帧的**条数** > 0、找一条读回 Speed 是 0。
**它从来没检查过写出去的值是多少。**
★ 而 G-16 的现场形态恰恰是"写出去的数是错的" ⇒ 旧判据判它**绿**:
写帧确实有(条数 > 0)✓、读回时 Speed 是 0 ✓(从站的 tick 会把寄存器重新写成波形值)。
⇒ 一个"停机写成了 100"的现场,旧判据判"联动写通路通了"。
**这跟 2026-10-21 那个"联动一次都没执行过"是同一类错误:判据量的是【有没有动作】,不是【动作对不对】。**

**新判据的核心**是**从站日志里那一行**:
```
FC6 写 addr=2 value=0
```
★ 这个 `value` 是**从站从网线上收到的字节** —— 从站不会撒谎,
这是唯一不能被应用自己骗的证据。★
期望值**不是写死的常量**,是从**工程文件**里读出来的
(`actions[].variable → variables[].address` / `actions[].write_value`)——
判据要是跟被测对象配成一样的,那它就只会"验证自己"。

判据从 J1~J9 扩到 **J1~J10**,新增的核心是:
- **J3 ★写出去的值都对★** —— 从站收到的字节必须等于工程里配的值
- **J10 ★这一轮真的撞上竞态了吗★** —— 守卫命中 ≥ 1 次

**★★ 而 J10 是被一次【假绿】逼出来的 ★★**

第一版 4 分钟短跑:J1~J9 全绿、值全是 0 —— **但守卫命中 0 次**,
那个竞态**一次都没撞上**。★ 这跟 G-15 那次("轮询统计的正则坏了")是**同一类假绿**:
判据全绿,可是它压根没验到要验的东西。★

**为什么撞不上(★ 实测的时序模型,不是推的 ★)**:
命中条件 **`D > g - m`**(g = 两次回包间隔 ≈ 113ms,
D = 写节拍相对联动的相位 ∈ [20,60]ms 且**在一次运行里几乎不变**,
m = `min_duration`)。
★ **我原来的推理是【反的】,被实测推翻 ★**
原以为"把轮询收紧、min_duration 调小,下一次回包就落进窗口";
实测 `m=45` ⇒ 需要 `D > 68`,而 D 最大才 60 ⇒ **结构性撞不上**
(19 次联动、命中 0 次)⇒ **不是 m 越小越好,是 m 越大越好**。

实测扫描(每档 1 分钟):

| `min_duration` | 守卫命中 | 写帧落地 |
|---|---|---|
| 45(原) | **0** | 20/20 |
| 85 | **604** | **0/21** ★ 见下面"第二个问题" |
| **95(现在用的)** | **4** | **21/21** |
| 99 | 2 | 20/20 |

★ **相位是锁死的,所以命中数对 m 不是单调的** —— 这是扫出来的,不是算出来的。

**正式短跑实测**(2026-10-26 19:25,`soaks/short_20261026_1935`,4 分钟):

```
FC6 写帧 75 条(全部 addr=2 value=0)/ FC16 写帧 0 条
读回 Speed=0 的 FC3 行 494 条
[Action] 75 / [Write] 发写 75 / [Write] OK 75
★ 守卫命中 1 次(已核对时间戳:落在【Action 之后、发写之前】的危险窗口里)
轮询统计: 发出=2068 成功=2068 失败=0 在途=0
J1~J10 全绿
```

**★ 顺带发现的第二个问题(★ 2026-10-26 已修,见下面 fix(comm) 一节 ★)★**
`min_duration=85` 那轮:守卫命中 **604** 次,但 **FC6 写帧 0 条**,
应用日志里 **604 条**"driver 拒收了 Speed 的写请求 —— dirty 保留,下一帧重试"。
**机制**:读和写**共用同一个在途槽**(`ModbusMaster.cpp:322` 读、`:410` 写,
都是 `if (!pending_.isEmpty()) 就拒收`)⇒ 写节拍每拍都撞上一个在途的读
⇒ **写被读饿死**,`dirty` 一直发不出去。
★ 这是**跟 G-16 完全不同**的第二个问题(一个是"值被冲掉",一个是"值根本没出去"),
但**现场症状很像** ⇒ 排障时必须分清这两个,否则会修错地方。

**★ 过程中脚手架自己坏了三处(★ 症状都跟"程序坏了"一模一样 ★)★**
① `-SlavePort` 只改了从站、没改工程副本的 `communications.port`
   ⇒ 应用照着工程里的旧端口去连一个没人监听的端口
   ⇒ 从站日志 0 行、J1/J4/J6/J7/J10 全红,现场看着像"联动彻底坏了"。
② 端口"能连上"不等于"能 bind":上一轮被杀之后 Windows 留着 TIME_WAIT,
   bind 报 `WinError 10013` —— 而那报错**长得跟"端口被占用"完全不一样**。
③ **QDebug 的空格**(★ 又栽在同一个坑上 ★):QDebug 在相邻两项之间插空格,
   日志里落的是 `addr=0x "2" value= "0"`,**不是** `addr=0x2 value=0`
   ⇒ 第一版判据的正则按"代码里想的样子"写,3 条发写行 + 3 条 OK 行**全解析不出值**
   ⇒ J5b/J6b 判红,而**程序完全正确**。
   ★ 这跟 **G-15 的轮询统计正则**是**同一个坑**。

**新增**`scripts/negctl_action_race.py` —— 现场级反例(与 `negctl_action_write.py` 是一对):

| | `negctl_action_write.py` | `negctl_action_race.py` |
|---|---|---|
| 层级 | 单元层 | **现场层** |
| 编什么 | 测试库 | **主程序 `hmi.exe`** |
| 跑什么 | `tst_ActionWrite` | **真实短跑 + 从站收到的字节** |

| # | 反例 | 改哪儿 | J3 必须红的原因 |
|---|---|---|---|
| **CX1** | 写出去的值 +1 | `WriteScheduler::buildWritePayload` | 从站收到的字节直接就是错的 |
| **CX2** | 拆掉守卫 | `PollScheduler` 的 `writePending` | 轮询回包覆盖待写的值 ⇒ 发出去的是被覆盖后的值 |

★ **CX2 有个前提**:它只有在**真的撞上了竞态**时才会红。
所以脚本先跑基线、确认**守卫命中 ≥ 1 次**,不满足就拒绝跑
("没撞上竞态 ⇒ 那个反例证明不了任何东西")。

**实测(2026-10-26 19:30~19:37,每轮 2 分钟)**:

| 轮次 | 判据 | 守卫命中 | 说明 |
|---|---|---|---|
| **基线** | **绿** | **4** | 撞上了竞态,值全对 |
| **CX1**(值 +1) | **红** ✓ | 3 | `J3` 红:**38 / 38** 条写帧的值不对 |
| **CX2**(拆守卫) | **红** ✓ | 0 | `J3` 红:**2 / 39** 条写帧的值不对(87、91) |
| **还原后** | **绿** | 1 | 值全对 |

**★★ CX1 带出来的一条要紧发现:J5b/J6b 是【绿的】★★**
CX1 里从站日志是 `FC6 写 addr=2 value=1`(应该是 0),
但应用自己的日志(`[Write] 发写` / `[Write] OK`)**照样写着 "0"**。
⇒ **应用日志会撒谎,从站日志不会。**
⇒ 所以判据的核心**必须**是 J3(从站那一行),J5/J6 只能当**辅助证据**。
★★ 反过来说:**如果只用应用日志做判据,这个 bug 照样判绿。★★

**CX2 的 2 / 39 这个比例本身也是量出来的**:
39 次联动里只有 2 次真撞上了竞态(≈5%,比推的 45 % 低)——
因为**被覆盖的值只有当它 ≠ 期望值时才抓得住**:
这 2 次撞上时寄存器里的旧值恰好是 87 / 91;
另外几次撞上时旧值恰好也是 0 ⇒ 写出去还是 0 ⇒ 抓不住。
⇒ **判据必须比"有没有撞上竞态"更严**:它查的是**值本身对不对**。

**改动**`scripts/test_slave.py`:加 `--wave-period`(默认 = **2π×60**)。
★ 默认值取 2π×60 而不是 60,因为改动前的相位是 `t/60.0` 而 `sin` 的周期是 `2π`
⇒ **实际周期是 2π×60 ≈ 377 秒**。实测印证:4 分钟里温度只越限 3 次,
相邻两次间隔 **~188 秒** = 377/2,正好一个波峰到波谷。
⇒ 默认值取 2π×60 ⇒ **24h 长跑的波形行为跟改动之前逐位一致,一个字节都没变**
(已用 python 验证相位到 9 位小数相同)。

⚠️ **短跑的 `min_duration=95` 是【扫出来的相位共振点】,不是【最稳的值】** ——
它对"轮询节拍 / 写节拍的相位"敏感 ⇒ 换机器 / 换 Qt 版本 / 改了定时器间隔就会漂。
换环境后要**重跑一次扫描**,别照抄 95。
(这也是 J10 存在的理由:共振点漂了,J10 会立刻把"没撞上"报出来,而不是给你一个假绿。)


### fix(comm): 写被读饿死 —— 整个 24 小时可能【一个字节都写不出去】,而活体判据照常绿

> ★ 详见 `docs/现状.md` 第七节【G-17】。
> ★★ 这是 G-15 / G-16 之后的**第三个实例**,同一个形状:
>   **判据全绿,而被验的那件事压根没发生。**

**现象**(2026-10-26,`soaks/sweep_m85`,`min_duration=85`):

| 观察点 | 实测 |
|---|---|
| 从站 `FC6 写` | **0 条** |
| 应用 `[Write] 发写` 行 | **604** |
| 应用 `[Write] OK` 行 | **0** |
| 应用 `driver 拒收了…的写请求` | **604** |
| `[Action]` 联动行 | 21 |
| 轮询统计 | `发出=547 成功=547 失败=0` ← **读全都正常** |

★ **写一次都没出去,而读照常成功** —— 现场表现跟"联动没生效"一模一样。

**根因**(BUGFIX-E1):读和写**共用同一个在途槽**,
`if (!pending_.isEmpty()) 就拒收`。写节拍每拍都撞上一个在途的读
⇒ 写被读饿死 ⇒ `dirty` 一直留着、下一帧重试、下一帧又撞上。

★★ **这个洞的关键性质:它是【启动相位的一次抛硬币】,不是概率 ★★

写节拍和轮询节拍都是 **100ms 定时器** ⇒ **相位锁死**,
**相对偏移在进程启动那一刻定死了,之后一辈子不变**。

实测(同一套参数、只改 `min_duration`):

| `min_duration` | 写尝试 | 被拒 | 落地 |
|---|---|---|---|
| **85** | **604** | **604** | **0** |
| 70 / 88 / 92 / 95 / 97 / 99 | 几十 | **0** | **全部落地** |

⇒ **"哪个 m 会暴雷"不是 m 的性质,是那一次启动相位的性质。**
⇒ 推论一:**"我这个配置跑绿了"证明不了修好了。**
⇒ 推论二:**24h 长跑掷到坏的那一面,整场都在"写不出去"**,
  而读照常成功 ⇒ **长跑的活体判据(它数的是【读】)24 小时全绿。**

**修法**(BUGFIX-E1):写**排队**,不再被拒收。

| | 改之前 | 改之后 |
|---|---|---|
| 槽被占时的写 | **拒收**(nullptr) | **排队** |
| 调用方看到 | "被拒,下一帧重试" | "已受理,必定会有一个 `writeFinished`" |
| 值什么时候定 | —— | **入队那一刻**定死 |
| 队列满 | —— | 才拒收(上限 8) |

★ Modbus TCP 是**串行**协议,一条连接同时只能有一个未完成请求
⇒ 给读写各开一个槽会导致**帧交错** ⇒ **排队**才是对的修法。
★ 槽只有一个出口(`notifyIdleIfEmpty()`)⇒ flush 挂在那儿,
  读回包 / 超时清理 / 连接变化**三条路径一次全盖住**。
★ **值必须在入队时定死** —— 跟 BUGFIX-D1 同类(在"reply 时刻"取错值),这次是"发送时刻"。
★ **自己写错的第一版**:把"槽被占就排队"放在参数校验**前面**
⇒ 不合法的写也会被排队 ⇒ `values` 为空时 flush 出一个 `byteCount=0` 的**畸形帧**。
⇒ 校验在前、排队在后。

**★ 修的过程中挖出第二个洞(BUGFIX-E2)★**

断线 handler 和 `connectTo()` 原来都只是 `pending_.clear()` —— **不发任何失败通知**。
那些请求的 reply 上确实 `setError()` 了,
**但那只是给调用方的 `QModbusReply` 句柄**;
而 `PollScheduler` / `WriteScheduler` 等的是**信号**,不是那个句柄。

⇒ `PollScheduler::inFlight_` 和 `WriteScheduler::pending_`/`inflightPerPlc_` **永久泄漏**
⇒ 那台 PLC **从此不再读也不再写**,而且**零日志**。
★ 跟 2026-10-21 的"16.5 小时零轮询流量"(BUGFIX-C1)同一个形状,
  只是那次走协议级失败,这次走**连接断开/重连**。

**修法**:加 `ModbusMaster::failPendingRequests(reason)`,
断线和重连各调一次,**每个在途请求发一个失败通知**,
且**按读/写分流**(写发 `writeFinished`,读发 `readFinished`)。

**测试**:`hmi/tests/tst_ModbusWriteQueue.cpp` **11 条用例**(新增)。

**负向对照**:`scripts/negctl_write_queue.py` —— **7 个变异**
(W1 拆排队分支 / W2 排队时不存值 / W3 重连不作废 / W4 不发 `writeFinished` /
W5 校验挪到排队后 / W6 断线不通知 / W7 重连不通知)。
实测(2026-10-27,对当前代码重跑):**基线 11 passed → 7 个变异全红 → 还原后 11 passed**。

★ **每个变异红在【哪条】上(证明"红的不是碰巧")**:

| # | 变异 | 红的用例 |
|---|---|---|
| W1 | 拆掉排队分支 | `writeIsNotRejectedWhenSlotIsBusy`(4 条红) |
| W2 | 排队时不存值 | `queuedWriteReachesTheSlave` + `queuedWriteKeepsTheValueItWasQueuedWith` |
| W3 | 重连时不作废排队的写 | `reconnectVoidsQueuedWrites` |
| W4 | 作废时不发 `writeFinished` | `disconnectVoidsQueuedWrites` + `reconnectVoidsQueuedWrites` |
| W5 | 校验挪到排队后面 | `invalidWriteIsRejectedNotQueued` |
| W6 | 断线时不通知在途请求 | `inFlightWriteGetsFailureOnDisconnect` + `inFlightReadGetsFailureOnDisconnect` |
| W7 | 重连时不通知在途请求 | `inFlightWriteGetsFailureOnReconnect` |

★★ **负向对照自己抓到过一个"测试漏了" ★★
**W7 第一版【没有变红】** —— 测试只覆盖了断线路径,没覆盖重连路径。
★ **那不代表重连路径是对的,只代表【没测到】。**
⇒ 补了第 ⑨ 条用例(重连时在途写必须收到 `writeFinished`),W7 才变红。

**现场级验收**(新增 `scripts/sweep_write_phase.ps1`):
扫多个 `min_duration` × 多个重复(★ **每次重复都是新进程 = 换一次相位**),
判据只看**写有没有落地**(从站 `FC6` 帧数、`[Write] OK` 行数、
`driver 拒收了` 行数、`写队列已满` 行数)。
★ **J10 守卫命中【不】参与判定** —— 修之前 m85 那轮的 604 次守卫命中
**本身就是 starvation 的症状**(写出不去 ⇒ `dirty` 清不掉 ⇒ 每次轮询都命中)。

**★ 修后实测(★ 实测的写实测 ★)**:

| 轮次 | FC6 写帧 | `[Write] OK` | J3 值全对 | J8 写/联动 | 守卫命中 |
|---|---|---|---|---|---|
| **修之前** `sweep_m85` | **0** | **0** | — | 0 / 21 | 604 |
| **修之后** `fix3_m85` | **60** | **60** | **0 / 60** | **60 / 60** | **0** |
| **修之后** `fix2_m85` | **74** | **74** | **0 / 74** | **74 / 74** | **4** |

★ **`fix3_m85` 的 J10 红是【判据的假象】,不是缺陷**:
修之前那 604 次守卫命中**本身就是 starvation 的症状**;
修好之后写不再卡住、`dirty` 当场清掉 ⇒ 守卫自然不命中。
**`fix2_m85`(m=95)的守卫命中 4 次**证明**判据本身还在正常工作**。

**★ 一处测试改动值得单独说 ★**
`tst_ThrottleNotAnError.cpp` 原来断言 `sendWriteRequest(...) == nullptr`
—— **那是在把 bug 钉死**。⇒ 改后断言"排队而不是拒收"。
★ **一个测试可以锁住错误的行为** —— 看到测试跟现实对不上时,先怀疑测试。

**改动**`scripts/short_action_run.ps1`:日志配置加上 `hmi.comm`
—— 排队的诊断("写请求【排队】"/"写队列已满")在那儿,
之前只开 `write`/`poll` ⇒ **那几条 DEBUG 一条都落不了地**,
而"看不见证据"长得跟"没问题"一模一样。


### test(comm): 现场级负向对照 —— 并**实测推翻**了"回包延迟越大越容易撞车"的直觉

> ★ 配套:上面那条 `fix(comm)` 的**现场层**验收。
> ★ 单元层(`negctl_write_queue.py`)证明"那几条用例钉住了这个行为";
>   **这一层**证明"整条通路(轮询→报警→联动→写→排队→**从站收到的字节**)真的被钉住了"。

**新增**`scripts/negctl_write_starve.py` —— 改源码 → 编**主程序 hmi.exe** → 跑**真实短跑**
→ 看**从站收到的字节**会不会断。**两个**变异,各验一件事:

| 变异 | 拆的是什么 | 验的是 | 依赖相位? |
|---|---|---|---|
| ① `revert` | 把"排队"整段换成"直接拒收"(**BUGFIX-E1 修之前的原样**) | "**当年那个洞**,判据抓不抓得住" | ★ **是** —— 撞上槽被占着时才拒收 |
| ② `always-reject` | 让**每一次**写都被拒(不管槽空不空) | "判据对'写被饿死'这种故障**有没有牙**" | ★ **否** ⇒ 一定能红 |

★★ **每一阶段都先验"咬到了没有"(排队 > 0 / 拒收 > 0)★★
变异轮如果一次都没拒收 ⇒ 变异体没被走到 ⇒ 判据当然不会红
⇒ 那种"没红"**不能证明判据好**,只能证明"这一轮没验到" ⇒ 重试;
重试到底还没咬到 ⇒ 判【**无效**】,不判绿。

★ **这是本项目第 N 次栽在同一类坑上**:"没测到"被当成了"没问题"。

---

★★ **实测推翻了一个直觉:回包延迟【越大】撞车【越少】★★

★ 起因:相位扫描 15 轮,"写请求【排队】"计数**全是 0** ——
  **排队那条通路一次都没被走到** ⇒ 那 15 轮证明的是
  「**没撞车时写是好的**」,**不是**「**撞车时写也能落地**」——
  而后者才是 BUGFIX-E1 的核心。★
  ⇒ 于是给从站加 `--reply-delay-ms`,想**故意**制造撞车。
  ⇒ **而我第一版的假设("延迟越大 ⇒ 槽占得越久 ⇒ 撞车越多")是错的**:

| 回包延迟 D | 写尝试 | **落在读窗口内** | 排队次数 |
|---|---|---|---|
| 0(默认) | 38 | 0 | 0 |
| 95ms | 39 | 0 | 0 |
| **120ms** | 38 | **3** | ★ **3(最高)** ★ |
| 190ms | 39 | **0** | 0 |
| 400ms | 38 | **1** | 1 |

**原因(实测时序,不是推演)**:写尝试落在**读回包之后约 100~150ms**
(写节拍与轮询节拍相位锁定),而读占槽的窗口是 `[发出, 回包] = D`。
⇒ **D 越大,写落下时那一轮读【早就回包了】** ⇒ 越不容易撞上。
⇒ 撞车是**相位问题**,不是**延迟大小问题**;D 只是挪动了相位。

★ **这个方向写反了会浪费大量时间**(我自己就试了 190ms 和 400ms,
  两轮各 2 分钟,白跑)—— 已写进 `docs/现状.md` G-17 §六之四。★

**D=120ms 那轮的实测**(`soaks/sweep_write_phase_fix_e1_delay/m85_1`):

| 指标 | 数值 |
|---|---|
| FC6 写帧 | **38** 条(`FC6 写 addr=2 value=0` × 38) |
| `[Write] OK` 行 | **38** 条 |
| **排队(入队)** | **3** 次 ★ 排队通路被真的走到了 ★ |
| **排队写已发出** | **3** 次,帧全是 `01 0C 00 00 00 06 01 06 00 02 00 00` |
| 拒收 / 队列满 | 0 / 0 |
| J3 值全对 | 0 / 38 不对 |
| 整轮 | **绿** |

★ **"排队的写真的到了从站"才是最硬的证据** ——
  它证明的不只是"写落地了",而是"**被挡住的写,后来也落地了**"。★

---

★ **脚本自己踩的两个坑(写在这儿,免得下一个人重写一遍)★

1. **锚点必须唯一** —— `"if (!pending_.isEmpty()) {"` 在 `ModbusMaster.cpp` 里出现
   **3 次**(第 76/328/473 行)。第一版用它做锚点 + `find()`,
   抓到第 76 行那个,结束标记从那里一路找到 430 行外的 `return queuedReply`
   ⇒ **一口气替换了 17898 个字符**,把文件中间一大段都吃掉了。
   ★ 而这种错误**不会报错** —— 脚本照样跑,变异体照样编得过,
     只是它已经不是"拆 BUGFIX-E1 的闸"了。★
   ⇒ 改法:锚点用**排队分支独有的那一行**(`queuedWrites_.size() >= kMaxQueuedWrites`,
     全文件只出现一次),**替换完必须自检**(区间长度 + 必须含的标记),不符合就当场退出。
2. **还原之后要 `touch`** —— `shutil.copy` 保留 mtime,
   源文件比 .obj 还旧 ⇒ ninja 判定"不用重编" ⇒ 跑的还是**被变异的二进制**。

**改动**`scripts/test_slave.py`:加 `--reply-delay-ms`(0 = 立即回,默认保持原行为逐位一致)。
**改动**`scripts/short_action_run.ps1`:加 `-ReplyDelayMs`,透传给从站。


### fix(logging): 日志级别过滤把告警【全吞了】—— 整个应用一条告警都写不进日志

> ★ 这是做上面那个联动负向对照时**顺带挖出来的**,
> 但严重程度**比它还大**:① 是**一条**联动没生效;②是**整个应用的告警能力**从第一天起就是瞎的。

**根因**:`QtMsgType` 的枚举值【**不是按严重程度排的**】(实测 Qt 6.8.3):

```
QtDebugMsg    = 0
QtWarningMsg  = 1
QtCriticalMsg = 2   ← QtSystemMsg 也是 2
QtFatalMsg    = 3
QtInfoMsg     = 4   ← ★ Info 是【后加上去的】,数值比 Fatal 还大
```

`Logging.cpp` 原来是 `if (type < effLevel) return;`,
而**默认级别就是 `QtInfoMsg`(= 4)** ⇒ `Warning(1) < 4` ⇒ **全部丢弃**。
`Critical(2)`、`Fatal(3)` 同样被丢。

**实测证据**:

- 24 小时长跑的两份应用日志(891 + 2026 = **2918 行**),
  **级别分布 = `INFO` 2918、`WARN` 0、`CRIT` 0、`FATAL` 0**。
  (唯一的 1 条 WARN 在 `runner.log` 里,是长跑脚手架自己打的,不是应用打的。)
- 启动期那条**固定会出现**的告警 —— `hmi.cpp:311` 的
  `qWarning() << "[协议可用性] S7 尚未实现..."` —— 在 24 小时日志里**一次都没出现过**。
- 修完之后同一条日志里就有了(修后短跑实测):
  `[WARN ] default - [协议可用性] "S7(未实现)" 已在下拉框置灰: ...`

> ★★ 这个洞**伪装得很好**:日志文件在长大、轮询统计在打、界面一切正常 ——
> 只有"出事的时候日志里什么都没有"这一个症状。
> BUGFIX-C1(2026-10-21)查"16.5 小时零轮询流量"时,根因就是一条同类的静默路径,
> 当时**只**修了那一处,没发现过滤本身是坏的。

**修法**:新增公开 API `qwhmi::logging::severityRank(QtMsgType)`,
比【严重程度排名】,不比 `QtMsgType` 数值:

```
Debug(0) < Info(1) < Warning(2) < Critical(3) < Fatal(4)
```

`messageHandler` 的过滤改成 `if (severityRank(type) < severityRank(effLevel)) return;`。

★ 放在**匿名 namespace 之外** —— 它要能被测试直接断言。
★ `QtSystemMsg` 的枚举值**跟 `QtCriticalMsg` 一样**(都是 2)——
写两个 `case` 会编译报错(`error C2196: case 值"2"已使用`),
所以只留一个,留着 Critical、去掉 System:两者数值相同,`switch` 本来也只会走同一个分支。
未知级别按 **Info** 处理 —— **宁可多写,不可静默丢掉告警**。

### test(logging): 补两条用例 —— 原来的日志测试打的是**最低那一档**,怎么坏都不会红

`tst_LoggingCategory.cpp` 里原来每一条用例打的都是 `qCDebug` ——
**最低的那一档,任何 `effLevel` 都放行**。**换句话说:过滤逻辑坏成什么样,这些用例都不会红。**

这跟 G-11(测了 above 从没测 below)、BUGFIX-C3(主画面报警表整张废了而 68 个测试全绿)
是**同一类**:测了 A,从来没测 B。

| 新用例 | 断言 |
|---|---|
| `warningLevel_mustSurviveInfoDefault` | `defaultLevel = QtInfoMsg` 时,`qCInfo` **和** `qCWarning` 的行**都**必须落盘 |
| `everyLevelAboveDefault_mustBeWritten` | ① 直接断言 `severityRank` 的**顺序**是 Debug < Info < Warning < Critical < Fatal<br>② 钉 `static_cast<int>(QtInfoMsg) > static_cast<int>(QtWarningMsg)` —— **把 Qt 的真实枚举值钉住**,免得有人"顺手改回去"<br>③ Warning + Critical 必须落盘<br>④ Debug 必须**不**落盘(反向对照) |

★ ①的"直接断言顺序"不能省:Fatal 一旦真打出来,进程就结束了 ——
那一档**没法用"看这行有没有出现在日志里"的办法测**。

**负向对照**(把修复还原成原来的 `type < effLevel`):

```
FAIL!  : warningLevel_mustSurviveInfoDefault() 'log.contains("TC-SEV-WARN-")' returned FALSE.
FAIL!  : everyLevelAboveDefault_mustBeWritten() 'log.contains("TC-SEV-W2-")' returned FALSE.
Totals: 6 passed, 2 failed
```

**原有 6 条全绿**(4 条原用例 + `initTestCase` + `cleanupTestCase`)——
这就是"它为什么能活这么久"的答案:**没有任何一条能感觉到过滤坏了。**
还原后:**8 passed, 0 failed**。

### build: `hmi.vcxproj` / `hmi.vcxproj.filters` 登记 `ValueCoercion` / `ActionWiring`

`sync_vcxproj.py --apply` + `fix_filters_entries.py --apply`,两边都登记了
(`.cpp` 与 `.h` 各一条)。⚠️ 走 MSVC 那条路(`hmi.slnx`)时,这两个文件也必须在里面。

### ⚠️ 这次**没有**做的(别误以为全齐了)

- ⚠️ **没有重跑 24 小时长跑** —— 需要用户明确许可。
  **"已修"是代码层面的结论,不是"24 小时已验证"的结论。**
  短跑 4 分钟验的是**联动写通路**,不是内存曲线。
- `PollScheduler` 每次轮询回包都 `v->setValue(val, false)`,不看 `isDirty()` ——
  轮询回包**可能覆盖掉联动刚写进去的值**。**已知,本次没修。**
- `WriteScheduler::auditLog_` / `TrendWidget` 的 `graph_->addData(...)` **都没有上限**;
  `HistoryRecorder::cleanupExpired` **从来没被调用过**。本次没动。
- `hmi/hmi.cpp` 里剩下约 2900 行**仍然一行测试都没有**。
- `EditorMainWindow.cpp:33` 硬编码的 `#include "../../Project.h"` 没动。
- ★ **BUGFIX-C6 修完之后日志量会明显变大** —— 之前被丢掉的 Warning/Critical
  现在都会落盘。**"以前日志很安静"的地方,以后会开始有告警。**
  需要重新看一眼 `max_file_bytes` / `retention_days` 的默认值合不合适。




### fix(alarm): 主画面报警表的状态列【从来没被创建过】—— 2026-10-14 的 G-1 重构引入,五处连锁静默失效

> ★ 详见 `docs/现状.md` 第七节【G-14】。

**现象**:主画面那张报警表(2026-10-14 起)**整整十天**:
状态列永远是空的、点"确认"那一行纹丝不动、**整张表一格颜色都没有**、
严重/危急级不闪、右键菜单里"确认"**恒灰**。

**根因**:G-1(`2f51374`)把两套报警 UI 的配色收成一个权威,顺手把
**造状态列**的代码删了,只留下**读状态列**的代码:

```diff
-    ui.alarmTable->setItem(row, 4, new QTableWidgetItem("未确认"));
+    setAlarmRowState(row, a.state);
```

而 `setAlarmRowState()` 只 `item(row, 4)` **不造** ——
读一个从来没被创建过的 `QTableWidgetItem` 恒为 `nullptr`,
于是五处依赖它的地方**全部静默失效**:

| # | 地方 | 坏掉的表现 |
|---|---|---|
| ① | 状态列本身 | 表头写着"状态",格子永远空着 |
| ② | `setAlarmRowState()` | 改的是空气 —— 点"确认"纹丝不动 |
| ③ | `repaintAlarmRow()` | 提前返回 → **一格颜色都没有** |
| ④ | `updateAlarmBlinkTimer()` | 跳过每一行 → **严重/危急不闪** |
| ⑤ | `onAlarmContextMenu()` 的 `canAck` | 恒 false → **"确认"菜单项恒灰** |

**为什么 68 个测试全绿**:G-1 的自测测的是新抽出来的**纯函数**
(`tst_AlarmRowPalette`),**从没测过主画面那张表** ——
`hmi.cpp` 根本不在测试构建里,主画面逻辑**从来没被任何测试执行过**。
纯函数是对的,接线是断的。(跟 G-11「测了 above 从没测 below」同一类:
测了 A 没测 B;G-11 漏的是一个方向,这次漏的是整整一个界面。)

**修法**:抽出 `src/alarm/AlarmTablePresenter.{h,cpp}` —— 报警**行**的呈现
(行怎么造 / 怎么改 / 怎么上色 / 留多少行)的**唯一实现**。
`hmi.cpp`(主画面)和 `src/widgets/AlarmListControl.cpp`(运行时画布)
**共用它**,不再各写一份。走的是 `MenuBuilder`(2026-10-16)那条已经走通的路:
`hmi.cpp` 不在测试构建里,逻辑必须抽成两边都调的东西,
否则测的只能是**副本**,而副本测不出"接线断了"这种 bug。

读不到 `kStateRole` 时**向"更像还没处理"兜底**(等级往 Warning、状态往
Unacknowledged)+ `qCWarning` 不静默 —— 理由同 `AlarmRowPalette.h`:
**漏报比多报危险得多**。

### fix(alarm): 主画面报警表无界增长 —— SOAK-2 内存线性增长的另一半

`hmi.cpp` 的 `onAlarmTriggered` 每条报警 append 一行,**全仓唯一的清空点**
`onAllAlarmsCleared` 24 小时里一次都没触发 → 长跑后表里 **12028 行** ×
约 2034 字节 ≈ **24.3 MB**,与实测的私有内存增量吻合。

**修法**:`AlarmTablePresenter::trimToLimit()`,上限 **500 行**
(跟 `AlarmManager::kMaxArchived` 同量级):

- **只丢已经不在 `activeAlarms()` 里的行**(已恢复的);
- **还没确认、还没恢复的报警,一条都不丢** ——
  ★ 宁可表超上限,也不把操作员还没处理的报警从他眼前拿走
  (本项目原则:漏报比多报危险得多);
- 丢的**永远是最旧的**。

### test(alarm): 新增 `tst_AlarmTablePresenter`(19 条)—— 附负向对照

四个变异**全部变红**(拆掉守卫必须变红 —— 绿色的测试不一定是有效的测试):

| 变异 | 结果 |
|---|---|
| M1 状态列不创建(= 还原 2026-10-14 那个 bug 的原样) | **红 ✓**(进程崩了,连 `Totals:` 都没打出来) |
| M2 裁剪时把活动报警也丢掉 | **红 ✓**(18 passed, 1 failed) |
| M3 裁剪丢最【新】的行而不是最旧的 | **红 ✓**(18 passed, 1 failed) |
| M4 状态改动只改文字、不改 UserRole | **红 ✓**(17 passed, 2 failed) |

还原后:**19 passed, 0 failed**。


### fix(alarm): Below 方向的报警判据重叠 —— 24 小时里同一条报警重复报了 11568 次

★ **SOAK-2 内存线性增长的机制之一,已定因并修掉。** 详见 `docs/现状.md`
第七节【SOAK-2 到底是个什么东西】。

#### 现场(长跑实测,不是推算)

`soaks/20261021_164804/appdata/QianWei/HMI/history.db` 的 `alarm_history` 表:

| 报警 | 方向 | 触发次数 | 触发间隔 | 触发值实测 |
|---|---|---|---|---|
| 温度高 | Above 50 | **460** | 188 秒(三角波半周期) | 51 / 52 |
| 温度低 | Below 10 | **11568** | **0.44 秒** ★ | **0~9,从未回到 10 以上** |

「温度低」的触发序列:时刻 0.000s 值 8 → 0.464s 值 8 → 0.884s 值 6 → ……
**值一直在 0~9,从来没真的恢复过**,却每 0.44 秒报一次。
这是**重复触发**,不是"高→正常→再高"那种两次独立工况(后者是正确的工业语义)。

#### 根因:`ThresholdAlarmChecker.cpp` 的两个沿在 Below 方向重叠

```
Above:  触发沿 val >  T  → (T, +∞)   恢复沿 val <= T  → (-∞, T]   ★ 互斥 ★
Below:  触发沿 val <  T  → (-∞, T)   恢复沿 val <= T  → (-∞, T]   ★ 重叠 ★
```

Below 的恢复沿写成了 `!(val > recoveryLimit)`,`hysteresis=0` 时就是 `val <= T`,
**而触发沿是 `val < T`**。值 = 9 时两条**同时成立**("还超限" 和 "已经恢复"),
于是:报一次 → 立刻判恢复 → 下一个轮询周期再报。

**为什么 hysteresis 治不了它**:Below 的 `recoveryLimit = threshold + hysteresis`
在**上**,触发线在**下** —— 恢复区间必然**包含**触发区间,
所以 `hysteresis > 0` 只会让重叠区**变大**。这是滞回从落地起就有的方向性错误。

#### 改法

Below 的恢复沿要问"值是否已经**不**低于阈值",即
`!(val < recoveryLimit)`(= `val >= T + hysteresis`),不是 `val <= recoveryLimit`。

```
hysteresis=0 → 触发 (-∞,T) / 恢复 [T,+∞)     ★ 互斥 ★
hysteresis>0 → 触发 (-∞,T) / 恢复 [T+h,+∞)  ★ 互斥 ★
                且 [T, T+h) 是死区:不超限、也不算恢复 ★
```

—— 滞回终于在 Below 方向真正有用了(以前是反的)。
Above 那边的写法本来就是对的,**一个字没动**。

#### 测试(有牙齿的)

`hmi/tests/tst_ThresholdAlarmChecker.cpp` 新增两条:

| 用例 | 钉住什么 |
|---|---|
| `belowSustainedUnderThreshold_doesNotRetrigger` | Below 持续超限 → 报**恰好一次** |
| `belowWithHysteresis_sameShapeAsAbove` | Below 加滞回 → 死区 [T, T+h) 不算恢复,升到 T+h 以上才恢复 |

★ **为什么这两条以前不存在 ★**
**全套 F2 滞回用例清一色 `Direction::Above`,Below 方向一条都没有** ——
所以 Below 的判据重叠**从来没被任何测试执行过**,它在长跑里活了 24 小时。
(这跟 G-11 那个"三个星期没人发现"是同一类:测了上面,没测下面。)

**负向对照已做**:把恢复沿改回单公式 → 两条新用例**立刻变红**
(第一条实测报 **4** 次而不是 1 次);装回去 → **12/12 全绿**。

### fix(soak): SOAK-2 内存线性增长定因 —— 请求轴和时间轴都被排除,剩下报警轴

**长跑数据自己分不开** —— 那 24 小时里请求率恒定 4.53 次/秒、
报警率恒定 ~8.5 次/分钟,拿它们当自变量拟合 R² 都会是 0.998+
(**那是恒定变量的数学后果,不是证据**)。所以做了三件互相独立的事:

**① 请求轴 —— `scripts/mem_probe.ps1` 实测排除**

| 实验 | 窗口 | 请求倍数 | treatment 净增 | control 净增 |
|---|---|---|---|---|
| 20 分钟 | `memprobe\20261024_200525\` | 8× | **−0.17 MB** | **−0.12 MB** |
| 90 分钟 | `memprobe\20261024_204513\` | 8×(实测 7.96) | 见 `docs/现状.md` | 见 `docs/现状.md` |

若真是"每请求 60.5 字节",8 倍请求在 20 分钟里该涨 **+2.99 MB** ——
实测**两组都是 0**。

**② 时间轴 —— PID 42428 对照排除**

那是个从 2026-10-20 17:05:40 就在跑的 `hmi.exe`:**同源码**(用
`git log --since --until -- hmi/` 验过)、同工程、同 1 台 PLC,
但 PLC(127.0.0.1:502)够不着 —— **0 请求、0 报警**,却照样写心跳。

| | 请求 | PrivateMB | 斜率 |
|---|---|---|---|
| 42428(950.9 分钟) | **0** | 21.11 → 21.77(**+0.66 MB**) | **+0.042 MB/h** |
| 24h 长跑 | 390369 | 21.41 → 45.68(**+24.27 MB**) | **+1.037 MB/h** |

**③ 报警轴 —— 长跑曲线拟合 + 现场数据锁定**

```
PrivateMB = 22.2414 + 0.001940 × 累计报警行数
每行 2034 字节     R² = 0.998687
```

"每行字节数"随时间**收敛**(前 120 分钟 3052 → 第 1440 分钟 2117,
最后 600 分钟稳定在 2078~2132)—— 不是巧合能凑出来的形状。

机制是 `hmi.cpp:2101-2124` `onAlarmTriggered` 每次报警触发都
`ui.alarmTable->insertRow(row)` 追加一行,**全仓唯一的清空点是
`onAllAlarmsCleared`(`hmi.cpp:2386`)**,长跑期间一次没触发过 →
12028 行永不删。运行时画布那张 `AlarmListControl` 是从 `activeAlarms()`
重建的(有界),**只有主窗口这张表在累积**。

★ **这条还没修 ★**
修完上面的 Below 抖动,24 小时触发数会从 12028 降到约 460,
内存增量随之从 24.3 MB 缩到约 1 MB —— **但"无界"这个性质还在**,
必须单独修(只保留最近 N 行,或改成跟运行时画布一样从 `activeAlarms()` 重建)。

### fix(build): vcxproj 漏登记新文件 —— CMake 的 GLOB 兜底把它藏了三个星期

`src/util/Paths.cpp` 有实代码(`appDataDir()`),被 **6 个 .cpp** 引用
(`main.cpp` / `AuditLog.cpp` / `UserStore.cpp` / `CrashHandler.cpp` /
`HistoryRecorder.cpp` / `Logging.cpp`),但**不在 `<ClCompile>` 里** ——
MSBuild 不编译它,链接期找不到符号。

**为什么三个星期没人发现**:CMake 那条路有 GLOB 兜底
(`hmi/CMakeLists.txt:246-255`),CI 走的也是 CMake(`build.yml:201`),
**vcxproj 根本不在 CI 链路里**。CMake 的安全网正好挡住了会炸的那条路。

**负向对照(这行 `ClCompile` 确实在承重)** —— 删掉再编:

```
HistoryRecorder.obj : error LNK2001: 无法解析的外部符号 "qwhmi::util::appDataDir(void)"
Logging.obj / CrashHandler.obj / UserStore.obj / AuditLog.obj : error LNK2001: 同上
hmi.exe : fatal error LNK1120: 1 个无法解析的外部命令
```

**5 个引用者一个不少地报错**。恢复后重编 → 绿。

已登记(`hmi.vcxproj` + `hmi.vcxproj.filters`):

| 文件 | 登记项 | QtMoc? |
|---|---|---|
| `src\util\Paths.cpp` | `<ClCompile>` | — |
| `src\util\Paths.h` | `<ClInclude>` | 无(纯头) |
| `src\drivers\IPlcDriverProvider.h` | `<ClInclude>` | 无(纯接口) |

验证:`sync_vcxproj.py` 缺 0 残留 0;**MSBuild 真编一次** exit=0;
**Ninja 侧 93/93 全绿**;两个 vcxproj 文件仍是 UTF-8 BOM + 全 CRLF、裸 LF = 0。

> ★ 别拿 CMake 编得过当 MSBuild 编得过 ★
> 2026-10-09 那条笔记说过"CMake 那条路读不到 filters,别拿 configure 成功当验证",
> 同一个道理换个方向又撞上。

### fix(scripts): `sync_vcxproj.py` 漏扫构建目录 —— `--apply` 会毁掉 vcxproj

`EXCLUDE_DIRS` 只写了字面量目录名(`x64` / `out` / `tests` / `installer` / `docs`),
而构建目录是**前缀式**的:`build/`、`build-menu/`、`build_ninja/`、`cmake-build-*/` 一个都没覆盖。

dry-run 因此报出 **75 个"缺 ClCompile"的假差异**,全是 CMake 构建产物
(`build-menu/hmi_autogen/*/moc_*.cpp`、`qrc_hmi.cpp`、`CompilerIdCXX.cpp` …)。

> ★ **`--apply` 是纯追加的,那 75 条会真的写进 vcxproj ★**
> 它们自己带 `#include "moc_X.h"`(路径还指向 `build-menu/`)→ 编译阶段就挂;
> 就算编过了,`moc_*.cpp` 里的 `staticMetaObject` 会跟 Qt 自己的 moc 产物**重复定义**。
> **`--apply` 一旦跑过,vcxproj 就废了。**
>
> 而 `build-menu/` 是被 `.gitignore` 的 `build-*/` 命中的
> (`git check-ignore` 实测:`hmi/.gitignore:3:build-*/ 命中 hmi/build-menu`)
> —— **git 忽略了,脚本却扫到了**,规则没对齐。

修法:新增 `EXCLUDE_PREFIXES = ("build", "cmake-build")` 走前缀匹配,
跟 `.gitignore` 的 `build/` + `build-*/` 对齐;
顺带排掉嵌套的旧 VS 副本 `hmi/hmi/`(77 个 `moc_*.cpp`)
—— **脚本头部的注释早就写着这件事,只是规则没落实**。

修完 dry-run:**75 + 4 → 3**,剩下 3 个正是真实缺失。

### feat(scripts): `sync_vcxproj.py` 自己判断 Q_OBJECT —— 21 条噪声换成一个能信的判据

以前这个脚本判断不了 Q_OBJECT,于是每次 dry-run 都刷
"本脚本无法判断 Q_OBJECT,请 Wqian 手动确认" + **21 条"可能缺 QtMoc"**。

**那 21 条全是噪声**:2026-10-24 逐个人工查过,代码里一个真 Q_OBJECT 都没有。
**噪声的害处不是烦,是让人习惯性跳过这一段** —— 真缺的时候(`Paths.h` 那次)
也就一起被跳过了。**一个只会说"不知道"的检查,等于没有检查。**

判据:先抹掉 `//` / `/* */` 注释和字符串字面量的**内容**(保持偏移不变),
再找独立的 `Q_OBJECT` 宏(前后加否定环视,挡住 `MY_Q_OBJECT` / `Q_OBJECT_COUNT`)。
不抹注释的话,`src/drivers/IPlcDriverProvider.h:16` 那句
"纯接口,无 Q_OBJECT"会让它被**判反**。

### fix(build): 清掉 5 个多余的 `<QtMoc>` 登记 —— 违反仓库自己写下的约定

自动判据一上线就暴露了 5 个**代码里没有 Q_OBJECT 却登记了 `<QtMoc>`** 的头:
`JsonSerializer.h` / `src/editor/GroupHandleItem.h` /
`src/editor/PropertyChangeCommand.h` / `src/editor/ResizeHandleItem.h` /
`src/editor/SelectionFrameItem.h`。
(全仓也没有 `Q_GADGET` —— 唯一能单独触发 moc 却不带 `Q_OBJECT` 的宏。)

moc 照样跑了,产出 **5 个 0 字节的空文件**。

> ★ 仓库**自己**就写下了这条约定(`hmi.vcxproj:362-365` 和 `:368-371`):
> "【不需要 QtMoc 条目】… 加了 QtMoc 反而会生成一个空的 moc 文件。"
> `GeometryChangeCommand.h` / `ControlListCommand.h` 就是照这条做的,
> 这 5 个是当年加文件时无脑照抄留下的历史遗留。

`JsonSerializer.h` 它**只有** `<QtMoc>` 没有 `<ClInclude>` —— 直接删会把它
**从工程里彻底抹掉**,所以换成 `<ClInclude>`;顺带补上
`src/history/AlarmHistoryView.h` 缺的 `<ClInclude>`(它真含 Q_OBJECT)。

**结果**:moc 产物 **76 → 71**,**0 字节空文件清零**;
vcxproj ↔ filters **完全对齐**(`ClCompile 97/97` / `ClInclude 72/72` / `QtMoc 71/71`,零差集);
**MSBuild 全量 Rebuild exit=0**(`hmi.exe` 9.7 MB)。

### test: Q_OBJECT 判据的正向 + 负向对照,登记为 ctest 目标(93 → 95)

```
tst_QObjectDetection  (scripts/check_qobject_detection.py)  正向
tst_QObjectNegCtl    (scripts/negctl_qobject.py)           反向
```

正向:6 个探针覆盖假阳性/假阴性两个方向 + 抹注释行为 + 真仓库抽查 +
全仓交叉核对(99 个 .h / **71 个真含 Q_OBJECT** ↔ vcxproj 的 **71 个 `<QtMoc>`**,
精确对上)+ 登记成 `<QtMoc>` 的头都得在磁盘上 + vcxproj ↔ filters 零差集。

反向(负向对照)才是"这个测试有牙齿"的证据:
造一个同构的迷你工程,故意漏登记真含 Q_OBJECT 的头 ——
守卫在位必须报出来,**把守卫拆掉后必须不再报**。

> ★ **绿的测试不一定是有效的测试。** 判据和仓库"同时错"的时候,正向测试也是绿的。
> 必须让它咬自己一次:拆守卫 → 期望红 → 装回去 → 期望绿。

> ★ **测试的扫描范围必须用【脚本自己的】`scan_source_files()`** ★
> 踩过:测试原来只扫 `src/**`,`3rdparty/qcustomplot/qcustomplot.h`(**真的**有
> Q_OBJECT)不在范围内,测试就报"多余登记"—— 可那根本不是多余的。
> **判据和被测对象必须用同一把尺子。**

CI 上没有 `python` 这个命令名(`windows-2022` 上可能是 `python`/`py`/`python3`),
改用 `find_package(Python3 COMPONENTS Interpreter QUIET)` 让 CMake 自己找;
找不到就把这两条**标 DISABLED** —— 判据检查是**守门**,不是被测对象,
守门缺席不该让整条流水线红。

### fix(scripts): 两处"说错话"的地方 —— 报告说的和实际做的不一样

**(一)"filters 还需要同步"是无条件打印的 → 误报。**
`sync_vcxproj.py --apply` 每次都喊"⚠ filters 还需要同步",但**它从来不检查**。
实测:filters 已经和 vcxproj 零差集时,它照样喊;紧接着跑它推荐的那条
`fix_filters_entries.py`,得到的是"✅ 无缺失条目 / ✅ 无残留条目"。
**两句矛盾的话里,错的那句会让人白跑一趟,还会让人开始不信这个脚本的输出** ——
跟 21 条噪声同一个毛病:**说错话比不说话更贵**。
修法:加 `filters_needs_sync()`(判据跟 `fix_filters_entries.py` 同一套),
只在真的要同步时才提示。

**(二)`--apply` 遇到"已登记 `<ClInclude>` 但缺 `<QtMoc>`"的头 → 不写(真 bug)。**

> ★ **报告说有,`--apply` 却不干。** ★

`insert_include_into_vcxproj()` 判重用的 `existing` 集合
**把 `ClCompile`/`ClInclude`/`QtMoc` 三种标签混在一个池子里**。
一个头已登记为 `<ClInclude>`、但缺 `<QtMoc>`(而它代码里真有 `Q_OBJECT`)时,
`if p in existing: continue` 命中 —— **`<QtMoc>` 永远写不进去**。
而 `compute_diff()` 那头**是**会报出来的(它按 `qt_moc` 集合判)——
所以报告说"缺",`--apply` 却不写。

实测复现:造一个只登记 `<ClInclude Include="HasObj.h" />` 的 vcxproj,
`missing_moc = ['HasObj.h']`,写完之后文件里**还是没有 `<QtMoc>`**。

修法:三种标签**各记各的**,判重只看**同一个标签**;
补 `<ClInclude>` 看 ClInclude 标签(已登记就不重复写),但 `<QtMoc>` 该写还是要写。

> ★ 差一点点就又是 G-12 那种"三个星期没人发现"——
> 它**不报错**、报告还显示"缺 1 个",只有真去比对文件才发现没写进去。
> 所以负向对照 C 专门盯这条:断言"compute_diff 报出 missing_moc"
> **且**"`--apply` 之后文件里真的有 `<QtMoc>`"。

### docs: 放大器实测倍数落进两份权威文档

`mem_probe.ps1` 改写成多 PLC 放大器后**实测成立**(2026-10-23 13:52,
`-PlcCount 4`、三道闸全过):从站请求 **1137 vs 4541**,
**4541 ÷ 1137 = 3.99 ≈ 4 = PLC 台数**。
单台 **4.55 /秒**,比配置推算(5.00)低的那 10% 正是已知的「90 折」。

**斜率仍然没测出来** —— 3 分钟太短,`PrivateMB` 两组都平(斜率 −0.022 MB/min,在噪声里),
**分不出"每请求漏一点"和"每分钟长一点"**,SOAK-2 依旧是**未定因**。
要跑满 20 分钟才算数,这一轮没跑。

### ▸ 2026-10-23

### fix(poll): **地址不连续的工程,第一次轮询之后永久停摆,日志零告警**

一个 P0,今天做 `mem_probe` 时撞出来的。现场表现是**全线"正常"的假象**:
进程活着、CPU 低、内存平、统计行照常每 60 秒打印,只有计数永远不动。

**实测(2026-10-23,同一个二进制、同一批从站、同为 `--soak`,并行 70 秒)**:

| 组 | 地址布局 | 顶层窗口 | 从站请求 | 轮询统计 |
|---|---|---|---|---|
| A2gap | `0,2`(2 个变量,**不连续**) | 6 个,**比 B 组多一个可见的** | **1** | `发出=1 成功=1 失败=0 在途=0` |
| B16ok | `0..15`(16 个变量,连续) | 5 个,1 个可见 | 318 | `发出=272 成功=272 失败=0 在途=0` |

A 组那个多出来的可见窗口,标题就是 **`Modbus 错误`**。

> 判据只写"比 B 组多一个可见窗口",不写"几个可见" ——
> 窗口【总数】在两次跑之间会变(6 vs 5),只有"多一个可见的"是稳定的。
> 上一版写的"3 个可见"取自 P/Invoke 还没加 `CharSet.Unicode` 的那次运行,是错的。

**成因**:一根信号被两处当成两件事用。

```
地址不连续 → onTick 把地址排序后拆成多批,一个 tick 连发多帧
          → 第 2 帧起撞上 ModbusMaster 的单 in-flight 限流
          → emit errorOccurred("上一帧未完成,稍后再发")     ← 内部调度细节,不是错误
          → hmi.cpp:377 把它接到「改状态 Failed + 弹模态框」
          → QMessageBox::warning 模态阻塞,主线程焊死
          → 轮询永久停摆(而节流那条消息走的是 qCDebug,INFO 级别看不见 → 零告警)
```

**为什么 92/92 全绿没抓到**:调度器层的回滚是用**假 driver** 测过的
(`tst_IPollDriver.cpp`、`tst_PlcMultiServerE2E.cpp` 都覆盖了"地址不连续"),
假 driver 上方没有 `hmi.cpp`。**没有任何一个测试穿过 `errorOccurred` 这根线** ——
每一层单独测都对,接起来就死。

**修法**(协议层 + UI 层都改,只堵一边会复发):

1. `ModbusMaster.cpp` —— 限流分支不再 `emit errorOccurred`,改 `qCDebug`。
   读、写两处都改了(写请求和读请求抢同一个 driver,在多 PLC 工程里撞车是常态)。
   **功能零损失**:BUGFIX-B1 本来就在 100 ms 后自动重发,没丢帧,只是延后一轮。
   `errorOccurred` 从此只留给真正的故障:未连接 / 参数非法 / 超时 / 回包异常。
2. `hmi.cpp` —— `errorOccurred` 的 lambda 加 `modalAlertsEnabled()` 守卫,
   `qCDebug` 提到 `qCWarning`(原来 INFO 级别下一行都不落)。
   另把 4 处**机器触发**(不是用户点按钮)的弹窗一并收进守卫:
   连不上(:356)、断了(:356)、画面加载失败 / 空画布 / 控件没绑上变量(:1452 起)。
   —— 这跟登录框、`AdminSetupDialog` 是同一类东西:人机界面挡住机器。
   `main.cpp:420` 的全局开关 2026-10-21 就加了,当时漏了这几处。

### test(poll): 回归测试 `tst_ThrottleNotAnError` —— 并且先证明它有牙齿

**7 条用例,两半**:

- **协议层(行为断言)**:真的 `ModbusMaster` + 自己写的最小从站
  (`SilentSlave` 收下请求但**永不回包`,让 `pending_` 一直非空)。
  断言限流时 `errorOccurred` **一条都不发**;另有一条断言
  **限流的行为一个字都没变**(仍拒收、不登记 `pending_`、不发 `readFinished`)。
- **UI 层(静态守卫)**:弹窗没法在进程内断言(`QMessageBox` 模态阻塞,
  弹出来测试自己就卡住 —— 跟现场同一个坑),所以读源码文本,
  断言 `hmi.cpp` 的 6 处机器触发弹窗**每一处**都被 `modalAlertsEnabled()` 守着。

**★ 负向对照(这条才是重点)★**
第一版的守卫判据是"锚点往后 3000 字符里有没有 `modalAlertsEnabled()`"。
回滚守卫 → **用例照样绿** —— 因为那个窗口混进了 `hmi.cpp` 别处的守卫调用。
改成**结构判定**(抹掉注释 → 按花括号配对定位块 → 看【块头】和
【同一块内、弹窗之前的那一段】)之后,回滚守卫 → **精确变红**,
失败信息把块头和块内的实际结构都打出来。
协议层那半也回滚验过(改回 `emit errorOccurred`)→ 精确变红。

> **绿色的测试不等于有效的测试。** 这条判据是从负向对照里长出来的,
> 不是设计出来的 —— 没咬自己一口,谁也看不出来它是空的。

**顺带的量化结论**:非连续地址在修复后仍然"每 100 ms 发一批"
(BUGFIX-B1 重试的代价),16 个离散变量要 1.6 s 轮完一圈。
这决定了 `mem_probe` 的放大倍数只有约 2 倍而不是设计的 16 倍 —— 见下条。

### feat(soak): 24h 长跑第一次真跑完 —— F2 销账

从 2026-07-27 立项挂到今天,共 58 天的那句「**F2 未真验证 —— 从未真跑过
24 小时**」今天销账。产物 `soaks/20261021_164804/`,终判落于
**2026-10-22 16:51:28**,退出码 **3(WARN,无 FAIL)**。

| 判据 | 结果 | 数字 |
|---|---|---|
| SOAK-1 崩溃上报 | PASS | 基线无残留,本次未产生新 dump |
| SOAK-2 内存曲线 | **WARN** | 私有内存 21.41 → 45.68 MB(2.134x),斜率 1.01 MB/小时 |
| SOAK-3 句柄/线程 | PASS | 句柄 首459/峰466/尾451;线程 首14/峰18/尾12 |
| SOAK-4 日志体量 | INFO | 本次新增 304.4 KB |
| SOAK-5 日志滚动 | INFO | 文件数 0 → 2;最大单个 211.8 KB(阈值 100 MB) |
| SOAK-6 业务活体 | PASS | 成功读 **+389462**,失败 **+0**,在途 0;CPU 3.84% |

规模 1443.4 分钟 / 1440 个采样点。

**三条限制,跟着结论一起读**:

1. 验的是**自建从站**,不是现场 PLC —— 「对现场设备不掉线」依旧没验过。
2. 被测二进制 `out/build/debug2/hmi.exe` 构建于 **2026-10-21 16:16:09**,
   **不含**当天 **17:50:37** 才落地的 BUGFIX-C1 与 G-9。
   本次失败计数为 0,那两条路径根本没被走到 ——
   稳定性结论成立,「这版已验证」不成立。
3. SOAK-2 那条 WARN 还没定因(见下一条)。

### test(soak): 内存线性增长定因 —— `scripts/mem_probe.ps1`

SOAK-2 的 WARN 有两种完全不同的读法:**每发一次请求漏一点**,还是
**每过一段时间长一点(碎片 / 周期任务)**。长跑数据自己分不出来 ——
那 24 小时里轮询频率恒定,「每请求多少」和「每分钟多少」是同一个数。

**已排除的嫌疑(实测,别再往这几个方向找)**:

| 嫌疑 | 实测 | 结论 |
|---|---|---|
| SQLite / `HistoryRecorder` | 24 小时只写 1447 次心跳 × 3 行 = **4341 行**;`history.db` 是从旧 profile 播种来的(`users.json` mtime = 9/17) | 排除 |
| 日志 | 24 小时总共 **2918 行** | 排除 |
| `PollScheduler` 容器 | `pending_` 是 take、`inFlight_` 是 insert,无累积 | 排除 |

**做法**:两个实例并行、墙钟时间相同、**只把请求率拉开**。
隔离靠 `HMI_DATA_DIR` + `HMI_INSTANCE_KEY` + 从站端口,
脚本只结束自己启动时记下的那些 PID。

**★ 放大器从"多变量"改成"多 PLC"(2026-10-23 改写)★**

原设计是"对照组 3 个连续地址变量 vs 实验组 16 个非连续地址变量",
指望后者因为合并不了而多发 15 倍请求。**这个放大器是坏的,设计作废**:

- 非连续地址的工程,请求率上限被 `PollScheduler::onTick` 的单 in-flight
  防御钉在 **10 次/秒**(1 帧 / 100 ms)——
  第 2 批起撞上限流被拒收,BUGFIX-B1 回滚 `inFlight_` + `nextPollAtMs = now+100`。
  所以【一台 PLC 上的变量个数,基本不影响请求率】。
- 16 个变量实测只有约 2 倍(不是设计的 16 倍),**斜率不可换算**。
  (那个"约 2 倍"是推算:修复后只跑过 2 变量那组,实测 544 次 / 70 秒 = 7.8 请求/秒;
  16 变量那组还没跑。别把它当已验证的数字用。)
- 更糟的是:修复**之前**,这种工程第一个 tick 之后就不动了 ——
  实验组从站一个请求都收不到,而**闸门抓不到**:统计行照常每 60 秒出现,
  只是计数永远停在 1。差点拿废数据下结论。

**正确的放大器是【多 PLC】。** `dueByPlc` 按 `plcId` 分组,
**每台 PLC 有自己的 driver、自己的 `pending_`** —— 跨 PLC 不撞限流,
每台都能跑满自己的帧率,而每台内部仍然合批(连续地址还是 1 帧)。
N 台 PLC = N 倍请求率,倍数**可精确预期、可核对**。

改写后的 `scripts/mem_probe.ps1`:

| 组 | PLC 台数 | 每台变量 | 端口段 | 预期请求率(推算) |
|---|---|---|---|---|
| control | 1 | 3 个连续地址(0,1,2)→ 合批 1 帧 | 1510+ | ≈ 5 请求/秒 |
| treatment | **8**(`-PlcCount`) | 同上 | 1530+ | ≈ 40 请求/秒 |

> 这张表里的"预期"是**推算**(5.00 = 200 ms 一轮)。实测值见下一段:
> 单台 **4.55 /秒** —— 比推算低的那 10% 就是下面那条"90 折",不是放大器的问题。

变量两边**完全一样**,唯一差别是 PLC 台数 —— 斜率差只可能来自"请求数"。
每台 PLC 一个自己的从站进程,端口一一对应,两组端口段不重叠。
三道闸保留(卡模态框 / 等不够久 / 连错从站),其中闸三改成
**每组的每一台都要查**,不能只查第一台。

> ★ 闸三自己也有个 bug,顺手修了 ★
> 原写法 `-Pattern ([regex]::Escape($want)) -SimpleMatch` —— 两个开关互相抵消:
> `Escape` 把 `127.0.0.1:1510` 变成 `127\.0\.0\.1:1510`,而 `-SimpleMatch` 找的是
> **字面串**,于是它去找带反斜杠的那串,日志里当然没有 → **闸三永远挂**。
> (第一版只有 1 个端口时也是这么写的,只是从来没人跑过这个脚本。)
> 改成只用 `-Pattern` 靠 `Escape` 走正则,闸三才第一次真的会放行。

**★ 放大器实测成立(2026-10-23 13:52)★**

`mem_probe.ps1 -Minutes 3 -IntervalSec 20 -PlcCount 4`,三道闸全过,
产物 `memprobe\20261023_135239\`:

| 组 | PLC 台数 | 从站请求 | 窗口 | 实测请求率 |
|---|---|---|---|---|
| control | 1 | 1137 | 250 秒 | **4.55 /秒** |
| treatment | 4 | 1135+1135+1134+1137 = **4541** | 250 秒 | **18.2 /秒** |

**4541 ÷ 1137 = 3.99 ≈ 4 = PLC 台数** —— 倍数对上了,放大器能用。

顺带一个独立印证:实验组**平均每台** 4541 ÷ 4 ÷ 250 = **4.54 /秒**,
跟对照组那台的 4.55 /秒 几乎一样 —— 每台各跑各的节奏,没互相拖累。
配置 200 ms 本该 5.00 /秒,差的正是下面那条**已知的 90 折**(长跑量的是 4.51 /秒)。
两个不同来源的数字落在同一处,说明放大器没顺带改掉节奏。

> ★ **斜率仍然没测 ★**
> 3 分钟太短,`PrivateMB` 两组都平(15.72 → 15.66,斜率 −0.022 MB/min,在噪声里),
> **分不出"每请求漏一点"和"每分钟长一点"**。
> 要解 SOAK-2 得跑满 20 分钟 —— **这一轮没跑**,SOAK-2 依旧是**未定因**。

### fix(poll): 轮询一直在打 90 折,长跑自己没报

`slave.log` 里 390369 条全是 `FC3 读 addr=0 count=3` ——
3 个变量被合并成 1 次请求。于是:

```
配置:200 ms 一轮 → 应该 5.00 请求/秒
实测:390369 ÷ 86604 秒 = 4.51 请求/秒 = 222 ms/轮    ← 90.2%
```

不是掉链子,是稳定少 10%。方向在 `PollScheduler::onTick`:
`drv->pendingCount() > 0` 时**整批** defer 100 ms(`PollScheduler.cpp:359-365`)——
一个慢往返赔掉一整个 tick,而不是只赔掉剩下的延迟。
不影响稳定性结论,但「按配置的轮询速率」这句话目前是假的。

### docs: F2 结案 + 头部口径刷数

- `docs/现状.md` 新增第七节【G-10】,并把 F2 从 🟡 转 ✅,
  同步改掉三处「F2 未真验证 / 从未真跑过 24 小时」的旧口径。
- `docs/现状.md` 新增【G-11】(地址不连续 → 永久停摆),含证据表、
  成因链、修复说明、**回归测试与负向对照**的记录,
  以及"恢复文件后要 touch"那条方法教训。
- `docs/现状.md` 头部:最后核对 2026-10-16 → 2026-10-23(注明全仓代码逐条
  核对仍是 10-16),测试数 72 → **93**。
- 本文件头部:91 → **93**(92 是 10-23 上午的数,加 `tst_ThrottleNotAnError` 后为 93)。

### ▸ 2026-10-21

### fix(comm): 写响应的 echo 地址比对,是个【从没填上的占位】

`ModbusMaster::handleWriteResponse` 里这一行,从 2026-07-07 写下来到今天:

```cpp
if (echoAddr != quint16(req->reply ? /*addr 通过 reply 拿*/0 : 0)) {
    qCDebug(hmiComm) << "[ModbusMaster] 写响应 echo addr 与请求不一致";
}
```

三元的**两个分支都是 0**。所以它实际判的是 `echoAddr != 0`,
**不是**注释说的"与请求地址比对"。两个方向都错:

| | 现场 | 老代码的反应 |
|---|---|---|
| 正常写(地址非 0) | 回包 echo 也是那个非 0 地址 | 判成"**不一致**" —— 每一次正常的写都报一次假警报 |
| 真不一致,但回包地址恰是 0 | 请求 0x0100,回包 echo 0x0000 | 判成"**一致**" —— 真的不一致**一声不吭** |

换句话说:它抓的全是不该抓的,漏的全是该抓的。
而这行是 `qCDebug` —— 默认 INFO 级别下一行都不落,现场看不见。

**修法**:请求地址在**发出去的时候**存进 `Pending::startAddress`,回包时拿它比。

> 为什么不"回包时去拿"?`QModbusReply` 上**根本没有**请求地址这个信息
> (它只有结果数据)。原来那句 `/*addr 通过 reply 拿*/` 是个**空想** ——
> 改成 `req->reply ? addr : 0` 一样编不过、一样错。唯一正确的做法是发的时候存。

**只报警,不判失败**:沿用原来的取舍(有些从站实现宽松),
把写判成失败会让本来能用的现场直接瘫掉。但必须**看得见** ——
所以改走 `logCommError`(本文件既有的限速告警出口:第 1 次 WARNING,
之后 10 秒内降级到 Debug,每 10 秒补一条汇总),顺带解决了
"从站一直回错地址 → 日志被刷爆"。

★ 消息里**带出两个地址**(回包是哪个、请求是哪个)——
只说"不一致"的话,看日志的人还得自己翻请求那一行才知道差在哪。

**协议事实**(别搞错):写响应(0x05/0x06/0x0F/0x10)回显起始地址;
**读响应(0x01~0x04)只有 byteCount + 数据,没有地址字段** ——
所以只有写能比,给读加一个"地址比对"是把协议读错了。

**测试** `tst_ModbusEchoAddress`(新文件):自己开一个**按 Modbus 协议现写的**
最小从站,回什么地址由用例显式指定 —— 不跟被测代码共享任何逻辑
(免得又变成"自己拿自己当参照")。四条用例:
正常回显不许报 / 写到 0 号地址也回 0 不许报 / 回显别的地址必须报 /
**回显地址恰是 0 也必须报**(老代码唯一完全看不见的那一种)。

**负向对照 —— 实测两轮,红集互不相交**:
- 轮次一:比对改回老代码那个空占位(含 Debug 级 + 老措辞)
  → 红 2(两条"必须报"的),绿 2。
- 轮次二:条件改成恒真(永远报)
  → 红 2(两条"必须安静"的),绿 2。

★ 轮次一还带出一个观察:老代码确实会把正常的写报成不一致 ——
但它报在 **Debug 级**、措辞也不同,于是**连测试都看不见**。
一条没人看得见的告警,跟没有告警是一样的。

### fix(project): 删掉一个变量,这个工程就再也打不开了

**病**:变量被删掉之后,还有报警/联动引用着它。这时候再点保存,
存出来的工程**整个打不开**。

```
用户删掉变量 Temp
   ↓
报警 "炉温高" 还在引用它
   ↓
点保存
   ↓
存出来的 JSON 里,那条报警的 variable 是 ""
   ↓
下次打开 → findVariable("") 拿不到 → failWith → 【整个工程打不开】
```

现场表现是"我明明存成功了,怎么打不开了",而且**无从推断**:
界面那边删变量时根本没提示过(界面那侧是拒删的,这条路只有数据层能走),
日志里也没有一句"这条引用是悬空的"。

**两个坏法不一样,所以只修一个不够**:
- 报警侧:`ThresholdAlarmChecker` 存的是 `QPointer<Variable>`,变量没了它就变空
  (`ThresholdAlarmChecker.h:121-125` 那段注释明说:"QPointer 解决的是
  【不该崩的地方不崩】,不是【不该写坏的文件不写坏】")→ 存盘时写出空串。
- 联动侧:`ActionManager::Mapping` 存的是**变量名字符串**
  (`ActionManager.h:66`,故意不存裸指针)→ 变量没了那个名字**原样留着**,
  文件里 `"Temp"` 看着挺正常,**肉眼看 JSON 根本找不出哪里坏了**。

**修法**:存盘时跳过悬空的那条,并在日志里点名。
为什么是"跳过"而不是"报错不让存":报错不让存 = 用户被卡死在
"我删了一个变量,现在存不了了",而他删那个变量时界面根本没提示过;
写出去 = 整个工程(不只是那一条报警)全丢。两条路里,丢一条已经没用的报警
比丢整个工程轻得多。而且报警引用的变量已经没了,它本来就不可能再触发。

★ 变量名在变量被删的那一刻就没了(QPointer 变空,没人记得它叫什么),
所以没法"保留报警配置只清掉引用" —— 只能整条跳过。

**测试**:`tst_ProjectMultiPlc` 新增
`danglingReference_isSkipped_butValidOnesSurvive`。
为什么必须新增而不是只把老的两条修绿:那两条只断言"存出来的工程能打开",
而"**什么都不写**"也满足这个断言 —— 空的 alarms 数组在加载时循环体一次都不进,
工程照样打得开。老的两条【结构上就抓不住】"好的被一起砍掉"这种实现。

**负向对照 —— 实测两轮**:
- 轮次一:修法换成最粗暴的版本("所有报警和联动统统跳过")
  → **红 1**(只有新用例),绿 23。老的三条**照样绿** —— 正是上面说的那个洞。
- 轮次二:bug 原样装回去
  → **红 3**(老的两条 + 新用例),绿 21。

两轮合起来才说明修法是对的:一轮证明"新用例补的是老用例够不到的洞",
一轮证明"红是真的因为 bug 在"。

★ 附带记一个坑:**回滚源码忘了改时间戳 → ninja 不重编 → 跑的是旧二进制**。
`Copy-Item` 会把源文件的旧 mtime 一起带过去,而 ninja 只看 mtime。
现象是"源码明明修好了,测试还是红的"—— 假红会让人去改本来正确的代码。

### fix(scripts): 判据的结论里,数字【是空的】—— 而且专挑出事那支

冒烟跑完,`verdict.txt` 里 SOAK-6 那一行是这么写的:

```
★ 成功读 +{0} 次 —— 业务真的在跑,判定资格成立。
```

`{0}` 没被替换。**它没有报错、没有红,判据照常判了 PASS。**
而这行字的全部作用就是把"业务真的在跑"**量化**给读报告的人看 ——
数字没了,它就退化成一句自我声明,恰好是它本该避免的东西。

两种漏法,2026-10-21 在 `long_run.ps1` 的 `Get-LivenessVerdict` 里**各踩到过**:

| | 写法 | 实际行为 |
|---|---|---|
| (A) | `"…+{0} 次" + "另一段"` | 压根没写 `-f` |
| (B) | `"…+{0} 次" + "在途变量 = {1}" -f $a, $b` | **`-f` 优先级比 `+` 高** ⇒ 实际是 `"…+{0} 次" + ("在途变量 = {1}" -f $a, $b)` ⇒ 只有最后一段被格式化 |

★ **(B) 那个陷阱最阴**:它读起来完全正常 —— 字符串拼得好好的、`-f` 也在、
参数也对。而 PowerShell **不报错**,它照常返回一串合法字符串,只是内容是错的。
并且**踩中的正好是"真出问题时才走的那两支**("从站不回包"和"应用卡死")——
平时跑得再顺也发现不了,等真出事那天,报告才是空的。

同一支判据里还有个更朴素的错:该有的那支(PASS)**连 `-f` 都漏了**。
三处都改掉之后,`verify_soak6_liveness.ps1` 新增**用例 9**:
把判据的**每一支**都跑一遍,断言结论里既没有 `{N}` 形状的占位符、
又确实写着**那个真的数**(不是"有个数字就行")。

### feat(scripts): 报告落盘前扫占位符 —— 坏了要【响】

上面那三处是**这一轮**发现的。但下一个会漏在哪儿?所以加了一道**通用守卫**:

`long_run.ps1` 落盘前扫一遍整份报告,凡是还带着 `{N}` 形状占位符的地方 ⇒
**文件里写明"这份报告的数字不可信"** + 退出码给 **4(没验成)** +
控制台一条红横幅。判据的**状态**仍然照判(PASS 还是 PASS),
但那份报告不再能被当成验收结论读走。

★ 为什么值得加这道:2026-10-21 这一天里栽了两次同一种跟头
——「轮询统计行格式对不上」和「占位符漏替换」。**两次的共同形状是:
坏了不响。** 判据坏掉的样子,和被测物坏掉的样子,一模一样。
所以这次不只修那一处,还要让**下一次**坏掉时必定有人被吵醒。

### feat(scripts): 静态检查 PowerShell 的 "-f 优先级高于 +" 陷阱

上面那种错,肉眼扫不出来 —— 每一段字符串单独看都完全正常,
合起来的优先级顺序要查文档才知道。所以做了 `scripts/check_ps_format_leak.ps1`:

用 PowerShell 自己的 **AST**(不是正则 —— 正则分不清括号和字符串):

1. 找出所有 `-f` 节点,**管辖**它左边那些字符串字面量
2. 找出所有**拼接**出来的字符串字面量
3. 带着 `{N}` 形状占位符、又**不在**任何 `-f` 管辖范围内的 ⇒ 漏替换,报出来

★ 只查"拼接出来的"字面量:像 `$reLine = '^\d{4}-\d{2}…'` 这种
**正则里的 `{4}` 是量词**,不是占位符 —— 全扫一遍必然误报。
★ `{{0}}` 这种转义写法要放行(`-f` 把 `{{` 当成一个字面的 `{`)。

已用**六种形状**验证过(漏(A)、漏(B)、正确写法、单串 `-f`、正则量词、转义):
只报前两种,后四种一律放过。**负向对照做过了** —— 不然这就是一个
"自己拿自己当参照"的测试,那正是这次栽的第三种跟头。

它挂在 `ctest` 上(`tst_PsFormatLeak`),几秒钟跑一次。

### feat(scripts): 24 小时挂上就走 —— 独立进程,不占会话

上一轮长跑跑了 950.9 分钟最后什么都没留下,原因不是被测程序崩了,
是**harness 自己**在 08:56 死了。而它当时只在脚本最后一行写 `verdict.txt`,
没有增量落盘 —— 于是 16 小时的证据退化成一份没有结论的 CSV。

两件事分别堵两个洞:

- **增量落盘**(在 `long_run.ps1` 里):每个采样 tick 刷新一次 `verdict.txt`
  (状态=RUNNING),采样循环包 try/catch/finally
  ⇒ harness 死了也留得下"跑到哪了、采到第几点"
- **独立进程**(新增 `scripts/start_24h_soak.ps1`):用 `Start-Process` 起一个
  完全独立的 powershell(隐藏窗口 + 输出重定向到文件),**立刻返回**。
  24 小时不能挂在一次交互会话上 —— 会话一断,那一串就跟着完。

起之前先自己查一遍(缺 exe / 没 python / 没给账号 / 用户库不存在 → 直接停):
**24 小时挂上之后才发现路径写错了,代价就是 24 小时**;这道检查花两秒。
启动信息(`harness PID` / 二进制路径 / 日志路径 / 判定文件)落在产物目录的
`RUN_INFO.txt` 里,会话断了也找得回来。

### feat(scripts): 长跑看门狗 —— 上一轮真正的死法,进程是活的

上面那条把 harness 改成了独立进程、增量落盘,补的是「会话断了它还活着」
和「死了留得下现场」。但还剩**最后一层**没人管:

> harness 在 03:00 死了 ⇒ 什么都不响,一直安静到第二天的提醒。

这一层的由来不是想出来的,是**另一个项目的旧账**给的:那边一轮 24 小时
验收批在 00:40 死了,58 个采样点之后再没人知道,而 README 还「跑批中」挂了
两天。那条记录自己写下的结论就一句话 ——「**跑批是 session-only,崩了无人发现**」。

新脚本 `scripts/watch_soak.ps1`(只读,**绝不结束任何进程**——正在跑的那一轮
不能被看门狗搅黄,而且结束别人起的进程需要人明确点头)。每 5 分钟查五件事:

| | 查什么 | 抓到的是什么 |
|---|---|---|
| A | `verdict.txt` 的修改时间 | harness 卡死 / 机器睡了 |
| B | harness 进程还在不在 | 采样循环死了 |
| C | 被测 `hmi.exe` 还在不在 | 被测程序退了 |
| D | 从站 `slave.log` 还在不在长 | 从站死了 |
| E | ★ **成功读次数还在不在涨** | ★ **程序活着但业务停了** |

★ **E 才是上一轮真正的死法**,前四件都抓不到它:
2026-10-20 那 16.5 小时零轮询流量,进程全程健在、句柄正常、CPU 不高 ——
唯一不对劲的是**一次都没跟 PLC 说过话**(根因:协议级失败不发
`readFinished`,而 `PollScheduler` 清 `inFlight_` 的唯一入口就是它)。
**「进程还在」不是活着的证据,「成功读次数还在涨」才是。**
应用日志每 60 秒打一行 `轮询统计:发出=… 成功=…`,看门狗就盯这个字段。

**自测(`tst_SoakWatchdog`)造假现场,验的是「该报的报、不该报的不报」**:
健康 / harness 死 / verdict 停更 / 被测退 / 从站死 / 成功不涨 / 没有统计行 /
跑完了不报 / 状态异常 / 刚启动不误报 / 旧格式(带空格)也认得出 / 连日志都没有。

写自测时当场逮到自己一个真 bug:第 7 条「应用日志里没有统计行」**根本没报出来**
—— 那种现场里日志文件压根不存在,而代码把整段检查跳过了。
修法是拆成两种病分别报(「连日志文件都没有」vs「日志有但没有统计行」),
免得看的人查错方向。

它自己会退场:状态变 `DONE` 就退;超过「计划时长 + 1 小时」也退(并记一笔
「长跑没跑完,判定不算数」)——免得看门狗自己变成没人认领的孤儿进程。

### fix(poll): 轮询统计行的格式对不上 —— 判据一次都没匹配上

长跑的启动自检等满 **120 秒**,一条轮询统计行都没匹配上,判成
「这一轮没资格跑」—— 而那 120 秒里程序**一直在正常轮询**
（成功 271 次、失败 0 次）。**判据坏掉的样子,和程序坏掉的样子,一模一样。**

根因是两边对不上:

| | 格式 |
|---|---|
| 程序**真打出来**的 | `轮询统计:发出= 271  成功= 271  失败= 0`（等号后有空格） |
| 判据要的 | `轮询统计:发出=271 成功=271 失败=0` |

那个空格哪来的:**QDebug 在相邻两项之间插一个空格**。于是
`qCInfo(cat) << "发出=" << count` 出来的是 `发出= 271` —— 而不是
`PollScheduler.cpp` 里那段注释写的、也是 harness 正则认的 `发出=271`。
**程序一直在违反自己的文档**,而没有任何测试发现它。

**为什么能潜伏这么久**:判据自带的验证脚本 `verify_soak6_liveness.ps1`
**一直绿** —— 因为它喂给判据的是 `发出=123`（没空格）,
那是**它自己想象的格式**。一个拿自己当参照的测试,证明不了它和现实对得上。
2026-10-21 那次 950.9 分钟的长跑,`SOAK-6` 这条判据**一次都没真正判过**。

四处同时改:

- `PollScheduler::formatStatsLine()`:整行拼成**一个**字符串再输出,
  QDebug 就没有可插空隙的地方了 → 输出与它自己注释里的格式一字不差
- `long_run.ps1` 的 `$rePollStats`:等号后**允许空白**(`\s*`)
  ⇒ 判据对**新旧两个二进制都有效**（那台机器上还挂着一个旧二进制在跑）,
  而字段名/顺序改了照样会失配（那才是要命的）
- `verify_soak6_liveness.ps1`:改用**从真日志里原样抄下来的黄金样本**,
  并加了两条:新旧两种格式都判 PASS、格式漂移必须判 UNKNOWN（**要响**）
- 新增 `tst_PollStatsFormat`:把 `long_run.ps1` 里的 `$rePollStats`
  **原样读出来**,去匹配程序**真的打出来的那一行**
  （真调度器 → 真轮询 → 真计数器 → 真日志行 → 判据的正则）。
  单独钉程序那一侧没用 —— 两边照样能各改各的、一起漂走。

**负向对照**（改前绿、改后精确红）:判据正则退回旧式 → 红 2;
程序格式退回带空格 → 红 2。

### fix(auth): 单元测试每跑一次,就把现场的审计日志删掉

`AuditLog::resetForTesting()` 里有一句 `QFile::remove(defaultFilePath())`,
而 `defaultFilePath()` 指向**真实的** `%LOCALAPPDATA%\QianWei\HMI\`。
`AuditLog` 此前**零隔离** —— `tst_AuditLog` / `tst_AuditE2E` 里的
`tempDir()` 辅助函数是**摆设**:它清的是临时目录,文件实际写在真实目录里,
谁也没拦住。

后果实测到了:2026-10-21 跑完一轮 `ctest`,当时正在跑的那一轮长跑的
`audit-2026-10-21.log` **当场消失**。

修法不是给 `AuditLog` 加一条"只给测试用"的路径接口,而是引入
**应用级开关 `HMI_DATA_DIR`**（见下条）——读写两端一起改,
生产代码里不留一条"只为了测试才存在"的分支。

### feat(scripts): 长跑实例与已经在跑的实例共存（不动它一个字节）

上一轮长跑的进程从 2026-10-20 17:05:40 一直挂到现在,而它从启动后第一秒起
就**没再跟 PLC 说过一句话**。用户的要求是「不想影响它」。
以前这个脚本只有两个选择:「拒绝开跑」,或者「把那个结束掉」。

现在两件事做到**各跑各的**:

- **独立单实例键**(`HMI_INSTANCE_KEY`):两把锁,不抢。
  同一把键的第二个实例照样被挡(`tst_SingleInstanceKey` 钉着),
  所以这不是「取消单实例」,只是「这次长跑用另一把锁」
- **私有数据目录**(`HMI_DATA_DIR`):日志 / `history.db` / 审计日志 /
  崩溃标记全部分开。不隔离的话,两个实例会同时写同一个 SQLite 文件,
  长跑的证据就废了

★ **踩过的死路**:一开始试的是「改 `LOCALAPPDATA` 环境变量」—— **没用**。
Qt 在 Windows 上用 `SHGetKnownFolderPath` 解析 LocalAppData,**不认环境变量**。
实测那个实例照样写进了真实的 `%LOCALAPPDATA%\QianWei\HMI\`,
还把同名的 `audit-2026-10-21.log` 截断了。隔离只能走应用自己认的开关。

`util::appDataDir()`(`hmi/src/util/Paths.h`)是应用数据目录的**唯一出处**:
`Logging` / `AuditLog` / `UserStore` / `HistoryRecorder` / `CrashHandler`
全从它那儿拿目录(以前各算各的)。**没设 `HMI_DATA_DIR` 时,算出来的路径与
改动前逐字节相同。** `tst_Paths` 逐个点名 users.json / 审计日志 / 崩溃 dump /
`history.db` / 日志目录 —— 只测 `appDataDir()` 本身是弱测试:
真正的风险是「某个调用方忘了跟着走」。

### ▸ 2026-10-14

### fix(crash): 崩溃 dump 的消费端断了 28 天 —— 写和读的不是同一个目录

`crash/pending.txt` 停在 `2026-09-16T09:34:10` / `exception_code=0xC0000005`,
**92 次启动从它身边走过,全程零报错**。

根因不是逻辑 bug,是**路径算错了地方**。`dumpDirectory()` 用
`QStandardPaths::AppLocalDataLocation`,它含 `<org>/<app>`,而 `main.cpp`
把 `setOrganizationName/setApplicationName` 排在 `crash::install()` /
`hasPendingDump()` **后面**:

| 时机 | org/app | 落点 |
|---|---|---|
| **崩溃发生的那一瞬间** | ✅ 早已设好 | `AppData/Local/QianWei/HMI/crash/` ← dump 真在这 |
| 启动时 `hasPendingDump()` | ❌ 未设 | `AppData/Local/crash/` ← 从没写进去过 |

`AppData/Local/crash/` 这个空壳 **2026-09-08 16:28:38 就建好了** ——
正是本项目第一次运行的时间,说明这个顺序 bug 从第一天起就在。

叠加的第二个问题:`main.cpp` 原本在 `QApplication` 构造**之前**就
`QMessageBox box; ... box.exec();`。`QMessageBox` 是 `QWidget`,
没有 `QApplication` 实例构造即 abort —— **就算路径对了,弹框自己也会打死进程**。

**为什么 28 天没人发现**:`CrashHandler.cpp` 此前**零测试覆盖** ——
它根本不在 `hmi/tests/CMakeLists.txt` 的 `HMI_CORE_SOURCES` 里。
「写 dump」和「崩了有人知道」是两件事,后者从没被测过。

修法(不是简单调 `main()` 顺序):把 dump 路径改成**纯函数** ——
`GenericDataLocation` + 常量拼接,完全不读 `QCoreApplication` 的全局状态。
**顺序是靠注释约束的,纯函数是靠测试守着的**;只要"调用方什么时候设了什么"
还会漂移,漂移的后果就是崩了却没留下任何可分析的现场。

- org/app 收成 `crash::kOrgName` / `kAppName`,`main.cpp` 也从那儿取
- `main.cpp`:元数据提到最前;弹框挪到 `QApplication` + SingleInstance 之后
  (后者顺带防止**第二实例把主实例该报的崩溃信息吃掉**)
- 新增 `HMI_CRASH_DIR` 覆盖开关:运维收集现场 dump / 测试隔离都用它

⚠ **本次修复中我弄坏的东西,如实记**:新写的 `tst_CrashHandler.cpp` 最初在
`cleanupTestCase` 里写了 `QDir(crash::dumpDirectory()).removeRecursively()`。
上一轮运行 `initTestCase` 的隔离护栏**判红了**,而 Qt **不会**因为
`initTestCase` 失败就跳过 `cleanupTestCase` —— 那句递归删除对着**真实的**
`QianWei/HMI/crash/` 执行,**删掉了现场的 `pending.txt` 与那个 366 KB 的 dump**。
日志、审计、`history.db`、`users.json` 未受影响。

教训:**护栏只保护它自己所在的函数,不够。** 测试不配拥有"递归删除任意路径"
的能力,已整句删除,改用 per-test 的 `init()` 钩子重新锁隔离。

新增 `tst_CrashHandler`(6 条)。`ctest` **69/69 通过**。
负向对照 3 组,先绿后红再撤销:

| 变异 | 结果 |
|---|---|
| `dumpDirectory()` 改回 `AppLocalDataLocation` | 1 条红(精确) |
| `takePendingDump()` 不删标记 | **4 条红** |
| 去掉 `HMI_CRASH_DIR` 覆盖 | `initTestCase` 即拦下,测试体一个未跑,真实目录未被创建 |

顺带更正头注释:原写「位置 `%APPDATA%/HMI/crash/`」,两处都错
(`AppLocalDataLocation` 落在 **Local** 而非 Roaming,且中间还有一层 org)。

### feat(scripts): 24h 长跑验收脚手架

新增 `scripts/long_run.ps1`,把 `docs/现状.md` 里挂了许久的
「F2 未真验证 —— 24h 长跑」变成五条带数字的判据
(崩溃上报 / 内存曲线 / 句柄线程 / 日志体量 / 日志滚动),
退出码 PASS→0 / WARN→3 / FAIL→1。

开工前先量现状,发现四条路径**从来没被真正跑过**:崩溃上报链条(见上)、
日志滚动分支(最大日志 42.6 KB vs 阈值 100 MB,差 2400 倍)、
**5 周 127 次启动**(一次启动一个日志文件)、资源曲线无基线。

脚手架自身被负向对照逮到 3 个问题,其中一个是最坏的一类:崩溃窗口原写成
「现在往前推运行时长」,比实际运行时间短一截,**开头几秒内真发生的崩溃会被
漏掉报 PASS**(假阴性)。已改为以基线时刻为界。

⚠ **仍未验证**:没有 PLC 就没有 `hmi.comm` 日志,「24h 不掉线」验不了,
脚本会明说这一点,不含糊过去。

### fix(scripts): 给 `build.ps1` / `build_tests.ps1` 补 UTF-8 BOM

两个脚本各有 104 / 116 个汉字却**都没有 BOM**。PowerShell 5.1 对无 BOM 的
`.ps1` 按系统 ANSI 代码页(本机 936/GBK)解码,而 **GBK 解码 UTF-8 字节会把
紧跟其后的 ASCII 引号吞进双字节字符**,导致字符串引号配对崩掉。
新写的 `long_run.ps1` 当初就是这么炸的 —— 26 个语法错。
两个老脚本只是**侥幸没崩**(取决于中文有没有贴着引号)。已补 BOM + CRLF 并实跑验证。

**凡是带中文的 `.ps1` 在这台机器上都需要 BOM。**

### 两套报警 UI 合并到一个配色权威(Wqian 拍板:抽公共层,统一到"本档变亮")

新增 `src/alarm/AlarmRowPalette.{h,cpp}`(`qwhmi::alarm` 命名空间,纯函数无 Q_OBJECT)。
`colorsFor / shouldBlink / visualStateFor` 是两套报警 UI 配色的**唯一入口**:
主画面 `ui.alarmTable`(`hmi.cpp`)与运行时画布 `AlarmListControl` 都只调它。

**实测发现漂得比文档记录的严重。** 抽之前先量了两边的实际差异:

| | 主画面 `hmi.cpp` | `AlarmListControl` |
|---|---|---|
| **静止态四档色** | **【根本没有】** 非闪烁行被 `setData(BackgroundRole, QVariant())` 清成白底 | 四档各有色 |
| 闪烁手法 | 换成固定红 `#f05a5a` / 橙 `#ffc864` | 本档底色提亮,色相不变 |
| 闪烁相位 | 函数内 `static bool`,**跨实例共享、停表时不复位** | 成员变量,停表时复位 |
| 等级从哪来 | 解析中文"严重"/"危急" | 解析英文 `Critical`/`Emergency` |

最要命的是第一行:主画面静止时 Info / Warning 两行是白底,
跟"这一行没有报警"长得一模一样 —— 而这恰恰是 F3 在 `AlarmListControl` 上
明确认定要修掉的缺陷。**F3-b 只补了闪烁、没补静止色,主画面把这个老毛病留到了今天。**

**等级/状态改存 `Qt::UserRole`**(`kLevelRole`/`kStateRole`),不再从文字反查。
原来一边匹配中文、一边匹配英文,判据天生对不上;翻译一改配色会安静地错位
**而且不报错**。读不到 UserRole 时向"更像未处理报警"的方向兜底 + `qCWarning`,不静默。

### `AlarmManager::acknowledgeAll()` 接线:两套报警 UI 都有了"全部确认"

先更正我自己前几天的一句话:我当时说它"空转"。读了代码之后更准确的说法是 ——
**它逻辑上完全能工作(`acknowledgeAll()` 自己遍历 `activeAlarms_`),
问题是全项目没有任何入口调它**,所以操作员一次只能确认一条。
现场一次异常同时来七八条,挨个点的时候他最该做的是去现场看一眼。

- `AlarmListControl`:计数标签右边加"全部确认"按钮。**没有未确认时灰掉** ——
  一直亮着的按钮按下去只得到一句"没有可确认的",在操作员眼里就是坏了。
- `hmi.cpp` 报警右键菜单:加"全部确认"(原来只有单条"确认")。
- 两处都在无权限时**在界面上明说**"无确认权限",不静默 ——
  沉默的话操作员分不清是"没权限"(该找工程师)还是"已经确认过了"(正常)。
- **不弹窗**:这个控件跑在触摸屏上,弹窗要么被别的窗口挡住、要么要点两次才关掉。
  代价是提示会被下一次刷新冲掉 —— 有意的取舍:宁可提示短暂,
  也不要为了留住提示让计数撒谎。

### 测试逮到两个我自己写的假注释

这次特意先写测试再收尾,两条用例直接判红 —— 都不是新代码的错,是**搬过来的注释里有假话**:

1. **已处理行的灰字达不到 WCAG AA。** F3 当年定的 `#787878` 配 `#f0f0f0`
   只有 **3.87:1**(AA 是 4.5:1)。这一档不是装饰,它上面写着报警名、触发时间、
   触发值 —— 操作员事后回看"十分钟前那条确认过没"读的就是这几个字。
   压到 `#696969` 之后 **4.82:1**,层级关系没变。
2. **注释表里的对比度四行错了三行。** `AlarmRowPalette.cpp` 头部那张表写的是
   `11.6 / 10.1 / 8.3 / 5.34`,实算是 `8.99 / 6.27 / 6.15 / 5.34`,
   最严重的"严重"档虚高了 35%。那些数是"看着挺高"写上去的,没有一个真算过 ——
   而这个文件的全部存在意义就是"别让注释里的对比度变成一句没依据的话"。

   → 新增 `tst_AlarmRowPalette::documentedRatiosAreTrue`,断言的是
   **"注释里写的数 == 实测的数"**(不是"实测 ≥ 某条线")。
   WCAG 用例守住 ≥4.5 的地板,它守住"改了颜色注释不会悄悄变成谎话"。
   它是**有意脆弱**的:颜色一动就红,强制注释和代码两边一起改。

另外把"严重"档亮相的 `#ff9682` 换成 `#ff9b87`:前者色相 9.6°、`QColor::hue()`
取整成 9°,而暗相是 10°,被 `lit_keepsTheSameHueAsDark` 判红。
色相 = 60×(G−B)/(R−B),`#ff9b87` 的 R−B=120、G−B=20 → **精确 10°**,与暗相完全相同。
差 1° 肉眼看不出来,但那条测试守的是"色相不许变" —— 与其把判据放宽成"差 1° 算过",
不如把颜色改成精确保色相。

### 变异验证(改前绿,改后精确红)

| 变异 | 结果 |
|---|---|
| 严重亮相改回固定红 | 2 条红:`lit_keepsTheSameHueAsDark`(hue 10→0)+ `documentedRatiosAreTrue` |
| Handled 短路去掉 | 1 条红:`handledRow_ignoresBlinkPhase` |
| 已处理字色退回 `#787878` | 2 条红:`bothPhases_stayAboveWcagAA`(报 3.87:1)+ `documentedRatiosAreTrue` |
| "全部确认"按钮恒亮 | 3 条红 |
| `AlarmListControl::acknowledgeAll()` 不落库 | 3 条红 |

"确认了"断言的是 **`Alarm::state` 而不是表格文字** —— 文字谁都能写,state 才是证据。

验证:`ctest` **68/68 通过**、`hmi.exe` 编译通过(6.68 MB)、
`hmi.vcxproj` **MSBuild 全量通过**(这是唯一真读 `.filters` 的路径)。
`AlarmRowPalette.h/.cpp` 已登记进 `hmi.vcxproj` + `hmi.vcxproj.filters`
(纯函数无 Q_OBJECT,只进 ClInclude/ClCompile,不进 QtMoc)。

### ▸ 2026-10-10 (六)

### TcpClient 重连:"放弃"之后客户端自己又活了(改善清单 #2)

**新开 `tst_TcpClient`** —— `TcpClient` 从阶段 1 起就是核心类，
此前**一个测试文件都没有**，重连/退避/放弃整套逻辑从没被验证过。

Qt 连接失败时的信号顺序是**确定的**：`errorOccurred` 先，`disconnected` 紧跟其后，
两个槽都调 `scheduleReconnect()`。平时靠 `reconnectTimer_->isActive()` 挡住第二条。
但"重试到上限放弃"那条分支**故意没有启动定时器** —— 防护失效了；
那条分支又顺手把 `retryCount_` 清成 0，于是紧接着的 `disconnected`
看到 `retryCount_=0 < 5`，**又排了第 1 次重连**。

后果不是"偶尔多试一次"：**每一轮放弃后都重启，客户端永远停在"重连中"，
界面上"连接失败"一闪而过** —— 恰好是操作员最该看见的那句话。
而且没有任何人按过重连按钮，是它自己活过来的。

改法：加 `reconnectAbandoned_` 标志，置位后 `scheduleReconnect()` 直接返回。
标志由 `connectTo()`（用户手动重连）和 `onSocketConnected()`（连上了）清掉 ——
**不能做成永久状态**，那比原 bug 更严重（机器再也连不上）。

负向对照：去掉守卫后，只有 `abandoned_thenDisconnected_doesNotRestartRetryCycle`
和 `abandoned_emitsAbandonedOnlyOnce` 两条转红（`abandoned.count()` 变成 2 和 4，
正是"放弃 → 重启 → 再放弃"的循环）；
`abandoned_clearedWhenUserConnectsAgain` **保持绿**，证明反向没被误伤。

### 改善清单 #10 复核结论：这条清单是错的，照做会让程序变慢

清单原话"`setSocketOption` 每次都设 → 移到构造"，听起来是纯粹的清理。实测不是：
在**未连接**的 `QTcpSocket` 上设 `LowDelayOption` 是 **no-op**，Qt 直接丢弃这个请求。
把 `onSocketConnected` 里那行挪进构造函数后，连上再读 `socketOption` 拿到的是 **0**
—— Nagle 根本没被关掉，每个小 Modbus 帧又慢 ~40ms，而**代码上看不出任何变化**。

维持原样，并在构造函数处写了长注释防止下一轮再被"优化"回去。
`lowDelayOption_mustBeSetAfterConnect` 用两个**与 TcpClient 无关的裸 socket 探针**
隔离验证（第一次想直接在 TcpClient 上断言，被自己先红了一次：
`onSocketConnected` 本来就在设 1，分不清是哪一次设的 —— 分不清来源的断言不算断言）。

验证：`ctest` **67/67 通过**、`hmi.exe` 编译通过（6.67 MB）。

### 更正：上一条把触发路径讲错了,而且错进了代码注释

把悬空指针的触发路径查到底后发现,`e2b18e2` 里写的
「用户在界面上删变量」**是错的**,而且写进了 4 处注释,全部更正:

> 全仓查过 —— `removeVariable()` 除了测试**没有任何生产调用方**,
> `hmi.ui` 里也**没有删变量的入口**(只有导出按钮和数据显示区)。
> 照着原注释去找触发路径是找不到的。

真正在生产里踩中的路径更普通:**用户点【打开工程】换工程** →
`Project::loadFromFile` 第 4 步 `varMgr_->clear()` 一次删光**全部**变量,
而这发生在**轮询正在跑**的时候。第二遍及以后的换工程必然命中
(第一遍加载时 `start()` 还没跑,容器是空的)。

### 最后一个没验的持有者:`ThresholdAlarmChecker` —— 孤儿槽

裸 `Variable*`,而它的 `onVariableReplaced` 槽**至今没有任何地方 connect** ——
注释说「由 hmi.cpp 连接」,而 hmi.cpp:490 明写那条连接在 E#29 改成「按名查」时被删了。

**追到底的结论是:今天不崩。** `Project.cpp` 第 4 步先 `varMgr_->clear()`
后 `alarmMgr_->clearAll()`,`clearAll()` 只 `delete`、
`~ThresholdAlarmChecker` 是 `= default` —— `variable_` 悬空的那扇窗口里
**没人解引用它**。这是**碰巧安全,不是设计安全**,已在 `Project.cpp` 写明依赖,
并加了注释说明哪天加一行析构日志就会变成 UAF。

### 我把不变量写错了,测试自己顶了回来

第一版测试断言「变量被 delete 的那一刻 `alarmMgr` 里应该已经没有 checker」。
实跑 **`Actual=1`** —— checker 那时确实还活着,生产里也一样。
我以为的「安全来自两行顺序」是错的,真正的安全来自「窗口里没人解引用」。
改成可观测的那条:**换工程后每条 checker 的 `variable()` 必须正好是 `varMgr_` 里现存的指针**。

★ 附带实测出一条反直觉的性质:临时拿**已释放指针**做 `QCOMPARE`,
不是干净地红,而是**直接崩** `0xC0000005`,栈顶
`QTest::Internal::pointerToString<Variable>` ——
`QCOMPARE` 报告失败时会**解引用**两个指针取名字。
所以断言只能拿确定还活着的指针去比,否则测试自己就变成那个崩溃。

验证：`ctest` **67/67 通过**、`hmi.exe` 编译通过（6.67 MB）。

### ▸ 2026-10-10 (五)

### F6 区域过滤 —— 卡了很久,因为它不是界面活,是改工程文件格式的决定

Wqian 拍板:**手填自由文本 + 已用过的值做补全**。三个选项里
（a 加 `area` 字段 / b 不做 / c 拿画面当区域复用）选了 a 的一个变体。

三条理由：

1. **不复用 `plcId`** —— 它是**通信归属**不是**组织归属**。
   一台 PLC 常同时带一号泵房和二号泵房，一个区域也可能横跨两台 PLC。
   **一个经常筛错的筛选框比没有更糟。**
2. **不做工程级区域清单** —— 自由文本是清单方案的**真子集**：
   现在只多一列 `TEXT`，将来想收窄成下拉清单只改 UI 不动 schema；
   反过来先做清单、日后发现多数项目只有两三个区域，就得迁移第二次。
3. 老库迁移不再是障碍 —— F2 已建好探测式加列。

链路：`Alarm.area` / `CheckerConfig.area` → JSON → `ThresholdAlarmChecker`
→ `AlarmRecorder` 落库（11 列）→ `AlarmHistoryView` 下拉筛选
→ `AlarmConfigDialog` 表格 + 可编辑下拉 → `CsvExporter` 导出。

**★ 落地时冒出来的额外要求（原始设计里没有）**
老库里**全部**记录 `area` 都是 NULL。用户第一次用新版本，选「一号泵房」→ 0 行
→ 他会得出「报警历史丢了」的结论，而真相是记录都在、只是没区域可分。
**一个筛选器如果能把用户引向错误的结论，那它比没有这个功能更糟。**
所以下拉里必须有「未分配」，而且必须真的能筛出来 ——
区分靠 QString 的 **null（不筛）/ 空串（筛未分配）**。

**★ 途中踩到一个真实的 Qt 坑：`QVariant` 把 null 和空串判成相等。**
最初把区域值放进 `QComboBox::itemData`，`findData("")` 命中了索引 0 那项
「全部」（data 是 `QString()`，null）—— **「筛未分配」静默退化成了「不筛」**。
界面看不出任何异常。改成旁路一份 `QStringList areaValues_`（不过 `QVariant`），
并在 `reloadAreaCombo` / `selectedArea` / `setAreaFilter` 里一律显式 `isNull()` 比较。
**是测试逼出来的**：`areaFilter_unassignedBucketIsReachable` 期望 1 行、实得 2 行。

**CSV 也补上了 area 列** —— 事故分析要的是「按区域透视」，
而那是把 CSV 拖进 Excel 干的事。区域只进数据库不进 CSV，功能等于不存在。
追加在**末尾**（插中间会让按列号取值的老脚本串列），
未分配导出成**空**而不是「未分配」三个字（否则 Excel 透视里会多出一个假区域）。

负向对照（拆掉实现重跑，红的是且仅是该红的）：
`COALESCE` 去掉 → 只红 1 条；`unassigned()` 返回 null → 只红同一条；
`insertAction` 不绑 area → 红 4 条；对话框导出丢 `cfg.area` → 红 2 条；
去掉 `.trimmed()` → 只红 1 条；CSV 少 `area` 列 → 红 3 条且原有 4 条 CSV 用例**仍绿**。

新增 18 条用例：`tst_AlarmRecorder` 5 + `tst_AlarmHistoryView` 4 +
`tst_AlarmConfigDialog` 6 + `tst_CsvExporter` 3。
测试**目标数**仍是 66（新增的是用例不是可执行文件）。
`ctest` **66/66 通过**、`hmi.exe` 编译通过。

### ▸ 2026-10-10 (四)

### 报警历史库补上老库升级路径 —— 纯基建,不含 schema 语义变更

`AlarmRecorder::ensureSchema()` 原本只有 `CREATE TABLE IF NOT EXISTS`，
而 `IF NOT EXISTS` 的语义是**表在就什么也不做**。老库一旦少了列就一直少着，
直到用户现场第一次写报警或查历史才抛 `no such column`。
新装环境永远建完整表，**这条路径压根没人走过** —— 测试全绿、现场才炸。

- `kColumns` 列清单成为 `alarm_history` schema 的**唯一真相源**：
  `CREATE TABLE` 由它拼出，老库升级也逐列比对，两处不再可能漂移。
- 新增 `addColumnIfMissing()`：`PRAGMA table_info` 探测 → 缺才
  `ALTER TABLE ADD COLUMN`，幂等。沿用 `HistoryRecorder`（D.2）既有做法。
- **没有引入版本号**：`AlarmRecorder` 与 `HistoryRecorder` 共用同一个
  `history.db`（`hmi.cpp:531`），而 `PRAGMA user_version` 是**文件级唯一整数**，
  两个类各自记版本会互相覆盖、且不报任何错。

验证方式不是"加了之后是好的"，而是**负向对照**：临时开关关掉迁移循环后，
红的是且仅是 3 条新用例，其余 15 条老用例照常通过。其中
`legacyDb_existingRowsSurviveUpgrade` 暴露的真实现场症状是 ——
缺列时 `query()` 返回 **0 行**，即"报警历史全空"。

`ctest` **66/66**、`hmi.vcxproj` 经 **MSBuild** 编译通过。

### ▸ 2026-10-10 (三)

### F5-a 漏掉的两张报警表 —— 「报警名」被截断,「状态」空摊 440px

F5-a 在 `AlarmConfigDialog` / `AlarmHistoryView` 上修掉过
"拉伸最后一列 → 短列吃走全部余量"这个缺陷，但**漏了报警表本身**。

`hmi.cpp` 与 `AlarmListControl.cpp` 两处配置完全一样
（时间/报警名/等级/值/**状态**），都是 `setStretchLastSection(true)`
且**没有** `ResizeToContents`。实测 876px 视口：

| 列 | 改之前 | 改之后 | 内容需要 |
|---|---|---|---|
| 时间 | 100 px | 55 px | — |
| **报警名** | **100 px（★截断★）** | **708 px（够）** | 135 px |
| 等级 | 100 px | 32 px | — |
| 值 | 100 px | 38 px | — |
| 状态 | **476 px（空 440）** | **43 px（空 7）** | 36 px |

真实报警名（如「3#锅炉给水温度高高报警」）需要 135px，而那一列只有 100px。

`AlarmListControl` 那一处优先级不低于主窗口 —— E.5 之后操作员实际盯的是
**运行时画布**上这个"会闪的"列表，不是主窗口那张。

做法照搬 F5-a 已确立的写法：`ResizeToContents` + 指定列 `Stretch` +
`stretchLastSection(false)`，余量给宽度最不确定的一列。
审计表（`hmi.cpp`）同构处理，拉伸 `Variable` 列。

**这一条是量出来的，不是看渲染图看出来的** —— `tst_ProtocolComboShot` 里
新增 `measureStretchLastSection`，把列宽直接打出来，并把「改之前放不下 /
改之后放得下」两头都钉成断言，免得有人把配置改回去还照样绿。

未动：`UserManagementDialog`（末列是时间戳，不是空列，吃不满余量）、
`TableControl`（列头由用户配置，**不能写死索引**，规则待 Wqian 拍板）。

验证：`ctest` 66/66、`hmi.exe` 经 **MSBuild** 编译通过。

> ⚠️ 期间全量套跑出现过 **1 次红**，连续 8 次复跑全绿，未取到失败断言原文，
> 未能确认是否仍是那条已知的 `tst_Trend` 偶发失败。**如实记，不编原因。**

### ▸ 2026-10-10 (二)

### 把协议下拉框真的渲染出来看 —— 结论:功能是好的,但我差点修错东西

上一条把 S7/EIP 置灰做完之后,只跑了单元测试就收工了。问题是那是个**纯视觉**改动 ——
"用户能看出这一项没实现" —— 而 `tst_ProtocolComboGrey` 断言的是
`itemData(Qt::ForegroundRole)` 的数值,那是**数据对了**,不是**像素对了**。

新增 `tst_ProtocolComboShot`:载入**真的 `hmi.ui`**、调**真的生产函数**、
真的弹框、真的抓像素存 PNG。

**渲染结果是对的**:

- 字体 Microsoft YaHei UI 9pt,`(未实现)` 四个字形全部存在 —— 不会画成豆腐块。
  这条字符串断言永远测不出来,是本次唯一有价值的"渲染才知道"的事。
- 深色主题下 Modbus 白字(对比度 ≈14.2:1)、S7/EIP 灰字 `#9E9E9E`(≈5.3:1),
  都过 WCAG AA(4.5:1),两者之间也分得开。

### ★ 一次靠"负向对照"才没闯过去的假修复

排查时发现 tooltip 的 `ToolTipRole` 数据在、但怀疑**弹不出来**,
于是加了个 `QEvent::ToolTip` 事件过滤器,并"验证"了它确实弹出 tooltip。

**然后做了负向对照:把新加的过滤器摘掉,再发一次事件 —— 照样弹。**

即 `QComboBox` 的弹出框本来就支持 item tooltip,原代码没毛病,
那个过滤器**修的是不存在的问题**,已整个撤掉。

错在探针本身,两处:

1. 用 `QTest::mouseMove` 触发。Qt 的 `ToolTip` 事件是**事件派发器在鼠标停住不动之后**
   合成的,`mouseMove` 只投递移动事件,压根不产生该事件 —— 有没有过滤器都是"不弹"。
2. 找窗口类名 `"QToolTip"`。Qt 6 里 tooltip 那个窗口叫 **`QTipLabel`**,
   `QToolTip` 只是个 `QObject` 单例,不是窗口。按错名字找,永远找不到。

★ 只验"加了修复之后是好的",**验不出这个修复根本没必要**。
这跟上一条里 `sync_vcxproj` 探针自己打印 PASS 是同一个毛病:
**探针必须有一条能证伪自己的对照**,否则它只是在替我已有的结论背书。

验证:`ctest` **66/66 通过**(生产代码一个字没改)、`tst_ProtocolComboShot` 全绿。

### ▸ 2026-10-10

### 协议下拉框置灰 —— v0.2.0 只发 Modbus,S7/EIP 之前是"假可用"

`isSupported()` 答的是"工厂认不认识这个名字",而 S7/EIP 有骨架、**认识**。
于是两个 stub 被当正常协议摆在下拉框里,用户选下去只看到一句
"协议不兼容,不能切换" —— **界面从头到尾没说过它们没实现**。

拆成两个函数:`isSupported()` 保持原义,新增 **`isUsable()`** 答"真能连吗"
(v0.2.0 只有 Modbus 返 true)。UI 抽成 `ProtocolAvailabilityUi.cpp`,负责置灰 +
加"(未实现)"后缀 + tooltip 写明档期,启动时逐条 `qWarning`,选中时弹说明并撤回下拉框。

> 抽成生产代码是为了让测试打的是**真代码**。第一版把这段逻辑抄进测试文件,
> 那样测的是副本 —— `hmi.cpp` 里那份被谁改错,测试照样全绿。

顺带修掉两个**此前从未执行过**的 bug,都是被新测试逼出来的:

- **下拉框撤回那段是死代码**:`findText(current, Qt::MatchFixedString)` 大小写敏感,
  拿协议 ID 去显示名里找永远返回 -1,撤回逻辑从未生效。
- **`"EtherNet/IP"` 匹配不上任何协议标识**:显示名小写是 `"ethernet/ip"`,
  工厂认的是 `"eip"` / `"ethernet_ip"`。为此加了 `normalizeProtocolName()`。

这两个一直没暴露,是因为 `DriverFactory::create` 硬编码 `"modbus"`,
S7/EIP 分支**从来没真跑起来过**。v0.3.0 真接上时第一个撞的就是它们。

三条行为变更全部做了变异验证(`isUsable` 放行 s7 / 后缀不拆 / 撤回退回 `indexOf`),
三次都如实红过再绿回来。

**验证做到哪一步**:`ctest` **66/66 通过**(64 + `tst_ProtocolAvailability` +
`tst_ProtocolComboGrey`)、`hmi.exe` 构建通过、**MSBuild 真编一次**。
注意 64→66 这两个新测试**不登记进 vcxproj** —— 测试走自己的 CMake 工程,
CMake 根本不读 `hmi.vcxproj`,所以它们证明不了工程文件是对的。

### `sync_vcxproj.py --apply` 会毁掉 vcxproj —— 已修,并加了脚本守着

登记新文件时顺手 `--apply` 了一次,**文件当场坏掉**,靠 `git checkout` 撤销:
BOM 从 `239,187,191` 变成 `60,63,120`、CRLF 406 行变 0 行、
git diff **395 增 403 删**、连带 filters 报出 **222 条"假的不一致"**。

修的时候又挖出两层。第一版修复(按字节写回 BOM + CRLF)只挡住了表层 ——
ElementTree 照样把 `<Project xmlns="...">` 写成 **`<ns0:Project xmlns:ns0="...">`**,
并且**丢掉全部 68 条 XML 注释**(23814 → 20103 字节)。

最终**根本不用 ElementTree 写**:改成文本级纯追加,在 `</Project>` 前插一个新
`<ItemGroup>`。判据一句话:**纯增行、零删行** —— 真的 diff 就该是"加了两条",
不是"重排了四百行"。

★ 第一版探针**打印了 PASS**:我只查了 BOM / 裸 LF / XML 能否解析,三条全过,
而文件已被改得面目全非。**自检脚本自己也会假绿**,判据必须挑真能区分好坏的项。

新增 `scripts/check_vcxproj_writeback.py` 守这条写回路径(TEMP 副本上跑,不动真文件)。
**这已是本项目第三次被"脚本说成功、文件其实坏了"绊到** —— 前两次分别死在
`fix_filters_entries.py` 的 `return 0` 排在写回之前、和这次的 `tree.write()`。

### ▸ 2026-10-09

### vcxproj.filters 漏配 27 条 —— 编译不受影响,所以测试全绿也照样漏

约定 3 要求新增 `.cpp/.h` 同时登记到 `hmi.vcxproj` **和** `hmi.vcxproj.filters`。
实测登记长期只做了前一半:QtMoc 缺 12、ClCompile 缺 11、ClInclude 缺 4,
最早可追到 5.2 阶段的 `ThresholdAlarmChecker`,一直到昨天的 `AlarmConfigDialog`。

**为什么没有任何自动检查抓到它**:`.filters` 只管 VS 资源管理器的**显示**,
Ninja / ctest 走 CMakeLists,根本不读这个文件。症状是"文件在 VS 里看不见",
而 64/64 全绿。已用新增的 `scripts/fix_filters_entries.py` 补齐(默认 dry-run)。

顺带清掉 2 条幽灵条目:`HighAlarmChecker.h/.cpp` 在 `369451f` 就删了、
改名成 `ThresholdAlarmChecker`,filters 里的旧名没人跟着清。
`--prune` 只删磁盘上也不存在的条目 —— `AlarmHistoryView.h` 那类
"只登记 `<QtMoc>` 不登记 `<ClInclude>`"的(29 个头都是这惯例)保留,那是惯例不是错。

### 待办里"EXCLUDE_DIRS 应跳过 `3rdparty/`"这条照做会编译失败

原 P1 写的做法会**直接编译失败**:`3rdparty` 下只有 `qcustomplot` 真的有源文件,
而 `qcustomplot.cpp` 是必须编进 hmi 的(`CMakeLists.txt:37` + `hmi.vcxproj` 都已收录)。
真正要排的是 `3rdparty/qcustomplot/examples/` —— 5 个示例程序、21 个源文件,
**其中 5 个定义了 `main()`**;`--apply` 塞进去就是链接期 `multiple definition of main`,
而这个错**只在链接期爆**,编译阶段一路绿灯。已改的是 `"examples"` 子目录名。

> 改完 dry-run 从「缺 12 个 .cpp + 7 个 .h」变成「缺 0 残留 0」,
> 顺带证明 `hmi.vcxproj` 本体一直是准的(本次没动它)。

**工程文件是 UTF-8 带 BOM + 全 CRLF,本项目已经因此踩坑两次**。
脚本按字节读写,已核对:BOM 仍是 `239,187,191`、CRLF 675→753、**裸 LF = 0**。

验证做到哪一步:filters 222 条逐条查磁盘 0 幽灵、`sync_vcxproj.py` 缺 0 残留 0、
**MSBuild 真编一次**(唯一会读 filters 的路径 —— CMake 那条读不到,别拿 configure 成功当验证)、
`ctest` 64/64。

### ▸ 2026-10-08

### CI 一直在假装运行 —— 阶段 A 标 ✅ 的那一项,实际一次都没跑过

`docs/现状.md` 一直把阶段 A 记作"✅ 8/8 验证通过"。复核时发现 CI 那项**从没执行过一次**:
**GitHub 只读仓库根的 `.github/workflows/`**,而文件一直在 `hmi/.github/workflows/build.yml`
(仓库根是 `E:/qianwie/hmi`,`hmi/` 只是子目录)。没被执行 → 没跑过 → 自然也没红过。

> 本地 64/64 全绿 + 文档写着"✅",两个证据互相印证着,谁也不会去查 CI 配置本身。

已移到仓库根,并修了另外三处,**每一处都实测过**:

- `cmake -S . -B build` → `CMakeLists.txt` 在 `hmi/` 下,原来那条必失败;测试同理
- 产物路径 `build/bin/Debug/hmi.exe` → 实跑 VS generator 读 `.vcxproj`,
  `<OutDir>` 是 `build\Debug\`,**没有 `bin` 这层**
- 上面那个错配配的是 `if-no-files-found: warn` → **产物从来没上传过,而 CI 不会因此变红**。改 `error`
- 删 `submodules: recursive`:`git ls-files -s` 里 gitlink 一个都没有,仓库没子模块
- `QT_QPA_PLATFORM: offscreen` 显式设上:64 个测试里 **27 个不自己设**,本地靠
  `build_tests.ps1` 设,CI 上没这个脚本。实测设与不设结果一致,零风险
- **超时 30 → 60 分钟**:本机 Ninja 从零编**仅 64 个测试目标**实测 **19.5 分钟**,
  而 CI 还要多编主程序再跑测试,runner 通常更慢。30 分钟会在编译中途被掐掉,
  报出来是"超时失败",没人想得到去查编到第几个。
  (这 19.5 分钟是本机值,不是 CI 值,真跑完还可能不够,到时再校)

**一条我原本猜错、实测才发现无害的**:`hmi/CMakeLists.txt` 无条件
`set(CMAKE_PREFIX_PATH "D:/Qt/6.8.3/msvc2022_64")`,我本来认定它会顶掉 CI 上
`install-qt-action` 的环境变量。**实测是错的** —— 把硬编码改成不存在的路径,
`find_package(Qt6)` 仍从环境变量回落找到 6.8.3。它不是 bug,但仍改成
"优先环境变量 → `$ENV{QTDIR}` → 本机兜底":理由是这个文件要进 CI,
写死本机 D 盘路径会让人以为"CI 依赖某人的 D 盘",谁当真去排查就是白查。
改完验了三种情形,`.\build.ps1 -Clean` 从零重编 94 个目标通过。

⚠️ **修完的 CI 一次都没在 GitHub 上真跑过** —— push 不通(代理),推不上去就无从触发。
所以只记"已修正并本地实测等价命令可跑通",**不记 ✅**。下次 push 通了第一件事看 Actions。

### F3-b 运行时画布的报警列表会闪了 —— 并且抓到一句我自己写的假注释

**补的什么**:运行时画布上的 `AlarmListControl` 原来**根本不闪**。
而 E.5(运行时画布)之后,操作员实际盯的就是运行时画布 ——
也就是"会闪的那套"根本不在他眼前。主画面 `ui.alarmTable` 会闪,它不会。

- **速度对齐 500ms**(同 `hmi.cpp:423`),**判据对齐** `hmi.cpp:1492`:未确认 + 严重/危急。
  信息/警告闪 = 最吵的永远在闪,真出事的那条被淹;已确认的还闪 = 骗操作员二次处置。
- **定时器会停**:有该闪的行才开表;停之前把相位复位 ——
  否则新报警第一帧是暗相、颜色还停在上一轮的亮相上,看着像"新报警颜色不对"。
- **关键设计:闪的是【亮度】,不是【换一套颜色】**。
  主画面 `hmi.cpp` 是直接换成 `QColor(255,80,80)` / `(255,200,100)`;
  那样危急/严重/警告会共用一个红,而"哪一档"正是颜色在表达的信息。
  改为**本档底色变亮/变暗、色相不变**:闪在说"还没处理",色深在说"有多重",两通道不打架。

**这一笔真正的收获是抓到自己写错的东西。**

`repaintRow()` 里我先写的是亮红 `#f05a5a` 配白字,注释还特意标了"保证对比度不降"。
拿 WCAG 相对亮度公式算了一遍,发现**那句话是假的**:

| | 底色 | 字色 | 对比度 |
|---|---|---|---|
| 危急 暗相(原) | `#cd2828` | 白 | 5.34:1 |
| 危急 亮相(**原写法**) | `#f05a5a` | 白 | **3.33:1** ← 掉了一截 |
| 危急 亮相(改后) | `#f05a5a` | `#3b0606` | 5.20:1 |
| 严重 亮相 | `#ff9682` | `#780a05` | 5.39:1 |

即**闪烁最亮的那半拍恰恰是字最难读的那半拍** —— 而那正是操作员最想看清
"哪条报警、多严重"的时候。根因是底色一提亮白字必然失效,两者不能同时要。

**所以这句话不能只留在注释里。** 注释是写给我自己看的,下一次调色的人未必会重算;
而"字看得清"和"底色够亮"在屏幕上长得完全一样,没人会拿两个色块数字去比。
→ 新增 `blink_textStaysReadableInBothPhases`,断言两个相位下对比度都 ≥ 4.5:1
(WCAG AA 正文最低要求),并用变异验证:字色改回白字,该用例立刻红并报出 3.33:1。

代价如实记:危急在亮相半拍不是白字了(「唯一用白字的档」只对静止态成立)。
取舍是"看得清"优先于"用白字标识最重的那一档"—— 后者只是约定,前者是能不能读。

**测试写法**:5 条新用例全部用 `advanceBlinkForTest()` 手动走相位,
没有一条 `QTest::qWait(500)`。干等 500ms 既慢又不稳(CI 上一忙,
定时器可能没被派发,红的原因和被测逻辑无关)。两条变异都实测过会红。

**没解决的**:闪烁实现**仍是两份代码**。主画面 `hmi.cpp` 原封不动,配色也不同
(那边换色相,这边变亮度)。真统一要先定"报警闪烁的配色权威在哪一处",
那是改产品行为,留待 Wqian 拍板 —— 见 `docs/现状.md` 第七节。

### F5-a 报警三界面排版整改 —— 用户的原话是"界面有点丑"

改 `AlarmSoundDialog` / `AlarmConfigDialog` / `AlarmHistoryView` 三处。
**业务逻辑和工程文件格式一个字没动**;`ctest` 64/64。

**先读代码列缺陷,再动手** —— 不凭感觉调间距。改掉的实际问题:

- 声音设置的三段说明写死了 `\n` 换行 → 改 `wordWrap`,换个 DPI 也不会断在奇怪的地方
- 四档等级"名字+举例"塞在一个字符串里,右边参差不齐 → 拆成两列
- 提醒间隔显示"5000 ms"(现场的人心算里没有毫秒)→ 界面换算成秒,存储仍是毫秒
- **总开关关着,下面三组照样能勾能改** —— 用户以为设了,其实一条都不生效。
  新增 `updateEnabledState()` 逐个置灰;**试听按钮故意不跟着灰**,
  因为总开关关着的时候用户恰恰最需要试听来确认"这台机器到底能不能出声"
- 配置对话框 7 组表单挤一行 → 拆两行进 `QGroupBox`,标签右对齐,
  三个输入框的左边缘才真正成一条线
- 配置对话框 6 个语义完全不同的按钮挤一行(其中"删除选中"会丢数据)→ 分左右两簇
- 打开对话框时表单全灰、界面上零解释 → 加 `formHint_`,
  分"没选中行"和"这条是非阈值报警"两种说法(同 F2-c「静音不能等于隐藏」)
- 历史视图四档等级全是黑字 → 上色+加粗,色值照抄 `AlarmListControl` 的 fg 四色,
  免得同一个产品在两处给两套"危急=什么颜色"的映射

**最要紧的一条,任何断言都查不出来,只有看渲染图才能发现:**

两张表原来都用 `setStretchLastSection(true)`,即**把多余宽度全给最后一列**。
而最后一列是「阈值」(`> 80.0` 几个字)和「已屏蔽」(绝大多数时候为空) ——
于是历史视图里「阈值」摊着约 700px 空白、其余六列挤成窄缝,
配置对话框里「已屏蔽」占掉约 400px。改成**拉伸「报警名」列**。

> `ResizeToContents` 和 `stretchLastSection` 全都是"合法"的,ctest 全绿也照样难看。
> 这和 `tst_SelectionFrameRender` 记的是同一类错误:**几何对 ≠ 画出来对**。
> 当时写了个一次性渲染工具把三个界面 grab 成 PNG,看完已删 ——
> **它是工具,不是 65 号测试**。工具本身的坑也记在 `docs/现状.md`:
> `QT_QPA_PLATFORM=offscreen` 下汉字全渲成方框(该平台不带字体),
> 必须用原生平台 + `WA_DontShowOnScreen`。

**另外**:`src/drivers/ProtocolGuard.h` 补进 `hmi.vcxproj` 与 `.filters`(积压项闭环);
⚠️ 整改期间 `tst_Trend` 偶发红过 1 次,单独跑 12 次 + `ctest` 10 次 + 全套 8 连跑均未复现,
**未取到失败断言原文**,与本次改动无代码交集,如实记在 `docs/现状.md`,不下结论。

### F4 报警历史查询 —— 存了三个月的历史,终于看得见

D.3 把报警落库做完了,主窗口的"报警历史"tab 却一直是个占位 Label。
**存了但看不见的历史等于没有历史** —— 出了事故要复盘,连"昨晚到底报了什么"都答不上来。

**加了什么**

- 时间范围过滤(可手选)+ 最近 1 小时 / 24 小时 / 3 天 / 7 天快捷按钮
- 等级过滤(准确说是"最低等级",见下)
- **最新的排在最上面**
- 0 条时明确说"该条件下没有记录",而不是留一张空表
- 数据库没打开时整个界面置灰 + 说清楚是"库未启用" —— 界面能开但什么都查不出来,
  用户只会以为"没报警",而真相是数据库没开

**三件写下来才想明白的事**

1. **"等级"那一栏必须写"最低等级: 严重及以上",不能写"等级 = 严重"。**
   `AlarmRecorder::query` 的第三个参数是 `minLevel`,它是**下限**不是集合,
   选"严重及以上"会把危急一起带出来。界面上写"等级 = 严重"的话,
   用户看到危急的记录不见了,会去查"危急报警是不是没记录" —— 而它好好地在库里。
   **这是界面在撒谎,比缺功能更糟。**

2. **最新的排在最上面,但改的是视图不是 query。**
   `AlarmRecorder::query` 是 `ORDER BY action_at ASC`,那是**导出 CSV** 要的顺序
   (事故分析从头顺着读下来最顺)。但操作员点开"报警历史"是想看"刚才发生了什么",
   让他自己翻到最后一行去找,等于没有这个界面。
   两种顺序各有各的用处,改全局会连 CSV 导出和现有测试一起改掉,
   所以 `std::reverse` 放在表现层 —— 同一份数据,给人看的倒着排,给机器读的顺着排。

3. **等级和动作两列全是乱码,一条用例绊出来的。**
   报错打印 Actual 是 `ä¸¥` —— 肉眼看过去**就是"严重"两个字的乱码形状**,
   很容易以为是自己期望值写错了。真病根在实现:显示用的字面量是源码里的 UTF-8,
   代码却用 `fromLatin1` 转,"严"的 3 个字节 `E4 B8 A5` 被当成 3 个 Latin-1 字符。
   名字那一列一直是对的(直接从库里取的 QString),
   **正是这种"别的列好好的、就这两列是乱码",最容易让人以为是数据问题。**

**区域过滤没做** —— 整个代码库里**没有"区域"这个概念**
(`Alarm` 结构里没这个字段,工程文件里也没有)。要支持就得先给报警加字段、
动 schema,那是会改工程文件格式的设计决定,不是界面层能顺手加的。
三个选项(a 加 area 字段 / b 暂时不做 / c 拿画面当区域)写在 `AlarmHistoryView.h` 里等 Wqian 拍板。
**在拍板之前界面上不出现"区域"字眼**,免得用户去找一个还不存在的功能。

`tst_AlarmHistoryView` 12 条 —— **用 QTEMP 下的库,绝不碰用户真实的 `history.db`**
(测试写用户的生产数据是不可原谅的)。`ctest` 64/64 全绿。

### F5 报警声音 / 蜂鸣 —— 让报警出得了声,而且出得对

**选 Windows `MessageBeep` 而不是 Qt6::Multimedia**:不用为一声蜂鸣再装一个 Qt 模块。
`setSoundSink()` 是留给将来的替换口。

**做到了**

- 4 档等级分别用不同系统提示音(危急最刺耳,信息默认不响)
- **确认即静音** —— 操作员处理过了就不该再吵
- **重复提醒直到确认**,默认 5 秒一圈,每圈只响一次、按当前最高等级响
- **静默时段**(可设起止,默认 22:00–7:00)
- 主窗口新增"报警声音"按钮 + 设置对话框(带试听,需 EditProject 权限)

**决策逻辑(`decide()`)是纯函数,完全可单测;声音有没有真的出来测不了**
(没有 CI 声卡,`MessageBeep` 也不返回任何东西)。`tst_AlarmSound` 27 条测的是决策。
**绿灯之后仍然必须人耳验一次。**

**写这一节时挖出两个真 bug:**

- **静默时段里触发的报警,过了静默时段就再也不响了。**
  重复提醒定时器在静默时段被停掉,而**没有任何东西会再把它启动起来** ——
  于是凌晨 2 点触发的一个危急报警,一直安静到它自己恢复为止。
  修法在 `onRepeatTick()`:**必须按"还有没有待处理的报警"来停,不能按"这一圈有没有响"。**
  静默时段里 `decide()` 全返回 `SilencedByQuietHours`,按后者判断定时器会 22:00 就停掉。
- **`pendingReminderCount()` 一开始错算了静默时段。**
  我最初让"待处理"= "这一圈会响",那么晚上界面上会显示"0 条报警",
  而一个没人处理的危急报警就躺在活动列表里。已纠正:这个计数**刻意不考虑静默时段**,
  和 F2-c 的"静音不能等于隐藏"是同一条原则。

### F4-b 报警配置回灌 —— 草稿终于能落到运行中的 AlarmManager 上

F4-a 做的是"看和改草稿",改完存哪儿都清楚。F4-b 补上最后一环:**把草稿应用回运行中的
`AlarmManager`**,包括改已有报警的阈值、加新报警、删掉不再要的。

**两条用例红了,红的原因都是我的测试写错了,不是生产代码:**

- `apply_updatesThresholdOfRunningAlarm` 点"新增"造新报警,但没传 `PollScheduler`,
  新增被正确拒绝了(报"新报警没有关联到有效变量")。
  **这条用例只验"改已有报警",就不该新增** —— 新增是另一条用例的活。
  一条用例只验一件事。
- `apply_rejectsDuplicateNamesAndChangesNothing` 只有一行时根本造不出重名,
  于是断言"重名被放过了"直接绿了。先点"新增"造出第二条草稿才测得到。
  → 这条正好说明了为什么"只断条数/只断返回码"的用例容易假绿。

### ▸ 2026-09-30

### F2-c 报警屏蔽(shelve)—— 让"这条报警现在没意义"能被按掉,而且必须看得见

**加了什么**

- `AlarmManager` 新增 `shelve / unshelve / isShelved / shelveCount / shelvedNames`,
  外加 `shelveChanged(name, bool)` 信号。屏蔽收口在 `onCheckerTriggered` ——
  所有 checker 报警的唯一入口,所以阈值报警、写失败报警等**所有类别**一致受管。
  (放进各个 Checker 里就只有阈值报警能被屏蔽。)
- `clearAll()` 顺带清空屏蔽名单,换工程不会带着上个工程的静默名单开局。
- 新增 `tst_AlarmShelve`(9 个用例)。

**为什么把"可见"当成硬约束**

如果"被屏蔽的 checker 不触发"是唯一表现,那就是:屏幕上没有行、没有计数、
没有日志 —— 操作员会以为"这次真没报警",实际是**被我们藏起来了**。
更糟的是检修结束忘了取消屏蔽 → 传感器真的坏了 → 依然没有报警。
设备坏了而界面一片安静,这是能出人命的。所以三条硬约束:
`shelveCount()` 随时可查、`shelveChanged` 让界面自己跳出来、屏蔽必须能撤销。

**没做的:自动到期**。工业上常见"屏蔽 8 小时自动恢复",本次不做 ——
它需要常驻定时器 + 到期语义 + 跨重启策略,而当前项目连报警编辑 UI 都还没有
(配置只能手改 JSON)。宁可少做一半,也不做出一个"以为会自己恢复、实际不会"的半成品。

**屏蔽的是"进不进系统",不是"检测器还测不测"**

拦截点在 Manager,`ThresholdAlarmChecker` 照常在算、传感器照常在越线。
这条不能含糊:调试时看到"检测器还在报但界面没反应"是正常的,
反过来若把检测也停了,故障就彻底不可见了。

**幂等与失败语义**(UI 要能分清"名字写错了"和"本来就没屏蔽")

| 情况 | `shelve` | `unshelve` |
|---|---|---|
| 名字没注册过 | `false` | `false` |
| 已注册、首次 | `true` + 发信号 | `true` + 发信号 |
| 已注册、状态未变 | `true`,不重复计数 | `true`,no-op 不发信号 |

**证据**(反向验证,不是"改完看着对了")

把 `onCheckerTriggered` 里的拦截条件改成 `false &&` 后:

| 用例 | 拦截关掉后 |
|---|---|
| `shelvedChecker_doesNotAppearInActiveAlarms` | **红** |
| `shelveIsReversible_unshelvedAlarmTriggersAgain` | **红** |
| `shelveOtherAlarms_stillWorkNormally` | **红** |
| 其余 6 条(计数/幂等/信号/clearAll/未知名) | 绿 |

3 红 6 绿正是该有的样子:只有"抑制真的生效"的三条依赖拦截,
另外六条守的是状态机和可见性,本来就不该因为拦截被关掉而红。

**本次写测试时踩的一个 C++ 坑,记在 `tst_AlarmShelve.cpp` 头部**

`new` 出来的裸指针调非静态成员函数必须写 `ptr->fire()`,写 `ptr.fire()` 报
`C2228` 且**只报第一处**。我一度以为是 moc 认不准嵌套类,还为此把类挪出了
`TestAlarmShelve` —— 那个判断是错的。定位方法是**把报错行删掉看错误会不会顺移**,
一顺移就说明是全篇都错、只报第一个。

### F2 报警滞回 —— 治 chatter,并且先纠正一个我自己的误判

**加了什么**

- `CheckerConfig` 新增 `hysteresis` 字段(默认 `0.0` = 不启用),`JsonSerializer`
  读写 `hysteresis` 键。老工程文件没这个键 → 回落 `0.0`,行为与 5.3 完全一致。
- `ThresholdAlarmChecker` 状态机从 `bool active_` 改成显式三态
  `Idle / Pending / Fired`。滞回只在 `Fired` 档生效:报警已报出后,必须跌到
  `threshold - hysteresis` 才算恢复,值在死区里来回摆不再反复"恢复→再触发"。
- 新增 `tst_ThresholdAlarmChecker`(8 个用例)—— 这是**该文件第一次有测试**。
  `minDurationMs` 防抖逻辑此前从来没被任何一条用例执行过。

**我自己的误判,记在这里别删**

我最初判断"`active_` 同时表示待触发和已触发 → 报警恢复后再超限会【重报同一条报警】,
这是 bug",还把它立成任务 #14。**拿修复前的代码跑测试,那条断言是绿的** ——
它描述的是原有行为,不是缺陷。

真实结论:**高 → 正常 → 再高报两次是正确的工业语义**。两次就是两次独立工况,
操作员需要知道"它又犯了一次"。该压掉的只有 chatter:模拟量在阈值附近来回摆,
每次越线都超过 `minDurationMs`,于是形成一串完整的 触发→恢复→触发。

三态重构仍然保留 —— 因为单 bool 确实区分不了"待触发"和"已触发",
滞回没法只挂在 `Fired` 这一档上。但它是**为滞回铺路的重构,不是 bug 修复**,
这两者的区别不该含糊。

**证据**(反向验证,不是"改完看着对了"就交)

| 用例 | 修复前 | 修复后 |
|---|---|---|
| `chatter_slowOscillation_isSuppressedByHysteresis` | **红**(4 次触发 / 期望 1) | 绿 |
| `hysteresis_valueInDeadBand_doesNotRecover` | **红**(死区内就报了恢复) | 绿 |
| 其余 6 条 | 绿 | 绿 |

chatter 用例里 A 组(无滞回)断言 `4 次触发 + 4 次恢复` —— 这条是**在修复前就成立**的,
它先把"抖动确实会刷屏"这个事实钉住,再由 B 组(加滞回 → 1 次)对照。

**顺带记录一个滞回的边界**:低点必须**留在死区内**才有效果。
`threshold=50, hyst=10` 时死区是 `(40, 60)`,低点若跌到 30(< 40)已越过恢复沿,
照样每次都报。我第一版用例把低点写成 30,测试红着才发现 —— 边界值得写进用例。

### F3 报警列表交互 —— 操作员终于能确认报警了

范围由 Wqian 拍板:**只改 `AlarmListControl`**(主画面那张 5 列表格 5.5 就有右键确认,不动),
确认手势用**双击行**。

**开工前挖出两件比"加个按钮"严重得多的事:**

1. **运行时画布上的报警列表从来没接过数据源。**`RuntimeCanvas::loadControls` 以前
   只做 `setBasePath` + `addItem`,**从没调过 `bindAlarmManager`** —— 画面上摆的
   `AlarmListControl` 拿到的 manager 恒为 `nullptr`,表格永远空,
   **不报错、不弹窗、日志一行都没有**。跟 E.5 修的「编辑器存的画面不绑变量」
   是同一类病:链路缺一环,两端各自看着都正常,拼起来才缺。
   → `RuntimeCanvas` 构造多收一个 `AlarmManager*`,`hmi.cpp` 传 `alarmMgr_`。

2. **双击在当时的代码里是不可能的。**
   `proxy_->setAcceptedMouseButtons(Qt::NoButton)` 是 E.4b 修「选不中/拖不动」加的
   —— 代理不吃事件,事件穿透到父 item。代价是**内嵌的 `QTableWidget`
   一个鼠标事件都收不到**,连选中行都不行。两边需求正面冲突,只能切:
   → 新增 `ControlBase::setRuntimeMode()`(默认**编辑**模式),
   运行时模式才让代理吃事件;同时关掉 `ItemIsMovable`,
   免得双击被当成拖拽、把报警列表从屏幕上拖走。

**顺带修的 3 个静默失败(本项目第 4/5/6 次):**

| # | 问题 | 修法 |
|---|---|---|
| 4 | `acknowledge()` 返回 `void`,权限不足只 `qCWarning` 一行 → 界面"点了没反应",分不清是没权限还是已经确认过 | 改成返回 `bool`;两个 UI 都按三种失败分别给提示 |
| 5 | `addAlarmRow` 无条件写"未确认" → 任何一次 `refreshNow()` 都把已确认的报警变回未确认,操作员于是再点一次,第二次又没反应 | 按 `Alarm.state` 填 |
| 6 | 4 档等级只有 Critical/Emergency 有色 —— 报警列表里每行都是报警,没有"这行没报警"作参照,Info/Warning 根本分不出来 | 4 档各一色,两两不同;已确认/已恢复淡化成灰底 |

未确认计数用 **`AlarmManager` 里 `state == Active` 的条数**算,**不是表格行数** ——
`acknowledge` 只改 state 不删记录(5.5 有意为之),按行数算数字永远降不下来,
而这个指示灯的全部价值就是"降下来才说明活儿办完了"。

**测试有效性已反向验证**(两轮,共 **8 条变红**):
断双击连线 + 计数退回数行数 → 6 条红;运行时模式退回永远穿透 + 配色退回两档有色 → 2 条红。
`doubleClick_actuallyAcknowledges` 断言的是 `Alarm::state == Acknowledged`
**而不是表格文字** —— 文字谁都能写,state 才是真被确认了的证据。

**顺带发现,未擅自改**:`hmi.cpp` 的 `acknowledgeAll()` 因为上面 `count() > 0`
就 return 的守卫,**永远确认不到任何报警**,从 2026-08-04 一直是空转。
改不改涉及复位语义,属 Wqian 的决定;本次只把返回值接住并留了 qWarning。

> ⚠ **本节编号说明**:`阶段E.0_从这里继续.md` 的计划表里 **E.5 = 主题(亮/暗)**,
> 而 `1946fc7` 的 commit message 把「运行时画布」也写成了 E.5 —— **编号撞车**。
> 本节一律写全称。**建议**:运行时画布改称 E.7a、复制粘贴改称 E.7b(E.7 计划表里空着)。
> **2026-09-30 判断:暂不改。** 改编号要 `rebase` 改两条已推送 commit 的 message 并 **force-push
> 公开仓库** —— 代价是别人若已 clone 过就得重新拉;而收益只是文档措辞。
> 文档里一律写全称已经能防误读。**等 F 阶段开工时一并处理**,或 Wqian 明确要改再改。

### 阶段 E · 收口后补的两件用户路径缺口

这两件**是在 E 阶段标"全部完工"之后才发现的**。原因值得记:
`ctest` 全绿 ≠ 用户路径通了 —— 老测试只断言"控件在不在 `controls_` 列表里",
**从没断言过"主画面能不能把它显示出来"**,也没断言过"能不能复制/删除"。

#### 1. 运行时画布 RuntimeCanvas（`1946fc7`）

编辑器摆好的画面,存进工程文件后**在主画面显示不出来**。新增 `RuntimeCanvas`,
让 `hmi.exe` 按工程文件里的控件清单把画面画出来,并按 `variableName` 绑变量。

#### 2. E.7 复制 / 粘贴 / 删除（`35fc787`）

编辑器此前**只能加控件** —— 选中一个元件按 Delete 没有任何反应,也不能复制粘贴。

**为什么命令存 JSON 快照而不是 `ControlBase*`**：
`GeometryChangeCommand.h` 早就写明"QUndoCommand 被 delete 时控件可能已经没了"。
删除类命令更狠 —— 撤销一次删除,`undo()` 造的是一个**新对象**,
所有旧指针当场变悬空指针。所以 `ControlListCommand` 只存 `QList<QJsonObject>`,
把命令和控件的生命周期彻底解开。

**快照必须用 `propertiesToJson()` + `registryKeyFor()`,不能用 `toJson()`**：
后者写的 `type` 是类名 `"RectangleControl"`,而 `create()` 查的是注册表短名 `"Rectangle"`。
对不上就**静默返回 nullptr**,画面凭空少一块且零报错 —— 这正是 E.5 踩过的坑,
`tst_ControlClipboard::copy_snapshotType_isRegistryShortName_notClassName` 专门守它。

**增删合一**:`forPaste` / `forDelete` 两个工厂,内部同一个 `Kind` 枚举。
两者 undo/redo 逻辑完全一样,只有"首次 redo 是不是空操作"不同,
拆成两个类等于把快照/销毁/选中逻辑写两遍。

**顺带修掉 3 个真 bug**：
1. **粘贴首贴不偏移** —— offset 乘的是 `pasteCount_`(首次为 0),第一份会严丝合缝压在原件上,
   用户看着像没生效。改成乘 `pasteCount_ + 1`。
2. **撤销删除后控件层级整个翻转** —— `targets_` 来自 `selectedItems()`,Qt 给的是**按叠放序倒序**。
   照抄这个顺序重建,画面上的前后关系跟删之前不一样。改成按 `controls_` 原始顺序重排。
3. **`destroyControl` 缺 `setSelected(false)`** —— `QGraphicsScene` 内部拿**裸指针**记着选中项,
   直接 `removeItem` + `delete` 会留一个指向已释放内存的指针在 scene 里。

**测试** `tst_ControlClipboard` 25 用例,重点是「删→撤→删→撤」连环 5 轮 ——
命令存快照,撤销造新对象,旧指针当场失效,残留一处在第二轮就出事。

#### 3. 修 `tst_ProjectSchema` 硬编码路径（`7ef3fce`）—— ctest 才是真 57/57

上面两件做完,`ctest` 是 **57 个目标 56 通过**。唯一失败的 `tst_ProjectSchema` 红了两个多月,
一直记成"E 阶段有个已知小尾巴",实际是**测试自己在骗人**:

两个用例把输出路径写死成 `E:/qianwie/hmi/hmi/tests/build/xxx.json`,
而 `build_tests.ps1` 建的是 `hmi/tests/build_ninja/` —— `build/` 目录根本不存在,
`saveToFile` 落不了盘返回 false。**硬编码绝对路径 = 换台机器、CI 上换个工作区,这两条照样红。**

改用 `QTemporaryDir`(是**目录**不是已存在的文件,所以不跟 `QSaveFile` 抢文件名 ——
代码里原先注释担心的 `QTemporaryFile` 冲突本来就不存在),析构自动清理。

**生产代码一行没改。** `ctest` → **57/57 全绿**。

> 教训:测试红 ≠ 功能坏,得先分清是谁的问题;而"56/57"这种残缺口径一旦写进四份文档,
> 读者眼里的分量就和"全绿"差不多了。**口径要么写准,要么别写。**

#### 4. B 组 4 张 bug 现场图 —— 复现 + 修复（多选时位置框永远置灰）

`docs/bug图/README.md` 里挂了两个月"疑似遗留未修"的 4 张图(图2/图3/图6/图7),
2026-09-30 复现成功。**一个根因,不是四个。**

`PropertySheet::rebuildForm` 判断"多选是否同值"时拿的是**整个属性值**:

```cpp
if (other->property(prop.name()) != firstVal) { common = false; }
```

`position` 是 `QPointF`、`size` 是 `QSizeF` —— 比的是整个点/整个矩形。
两个控件只要有**任一分量**不同,整个复合编辑器就被 `setEnabled(false)` 置灰。

**为什么在多选时是致命的**:多选时 `position` 几乎**必然**不同值(不然就不叫多选了),
于是属性面板的位置框**永远灰着、永远看不了**。用户选了 3 个控件想看它们各自在哪,
面板只给一个灰掉的 `0.00`。

而 `0.00` 恰恰是**症状的放大器**:异值时 editor 被置空,`QDoubleSpinBox` 读回来是默认值 0。
用户看到 `x = 0.00` 会以为控件真跑到原点了,于是怀疑框算错、handle 错位 ——
图上那些"红框和控件错位"的观感就是这么来的。**框没算错,是面板在装死,还装得像报了个坐标。**

**改动**:
1. `PositionEditor` / `SizeEditor` 加按分量的接口(enabled / valid 分离)
2. `PropertySheet` 改成**按分量分别判同值**:`x` 相同就照常显示可编辑,只有真不同的那格才灰
3. 顺带修掉一个连带的坑 —— 异值那格被置空成 0,改另一格时 `onXChanged` 把这个
   **0 当真值**发出去,`applyEditorChange` 写进所有控件 → **改 x 把所有 y 刷成 0**。
   现在用 NaN 标记"该分量别动",写入侧跳过
4. `syncFormFromTarget` 同步改成分量级刷新(否则属性变更后灰度不更新)

**测试** `tst_PropertySheet` 新增 3 条:
- `multiSelect_positionNotAllZero` —— 两分量都不同 → 都该灰(别把"该灰"改成"不灰")
- `multiSelect_positionPartialCommon` —— x 同 y 异 → x 可编辑显示 10;改 x 后 y 各归各不被刷成 0
- `multiSelect_sizePartialCommon` —— size 分支同样按分量(图2 的 width/height 0.00)

`ctest` **57/57 全绿**,`hmi.exe` 构建通过。

> **教训(同类第三次)**:`efb0f56` 记的根因是错的;`3f63ddf` 计划书列的 3 处有 2 处本来不用改;
> 这次 4 张图以"疑似遗留"躺了两个月没人确认。
> **静默失败 + 归因不明 = 永远排不上优先级。** 这类条目要么当天花 10 分钟跑一遍确认,
> 要么别留在待办里占位 —— 挂着只会让人以为还有 4 个未知问题悬着。

#### 5. E.8 控件自定义底图 —— 22 个控件手绘太丑

Wqian:"这些元件的图片都太丑了,有没有那种自定义背景图片的功能"。

**为什么是"底图叠加"而不是"换掉手绘"**：泵的转子旋转、罐的液位、阀的开合
**本身就是功能**,不是装饰。换成一张静态图,储罐的液位就永远不动了。
所以图走**下层**,22 个控件的矢量层(液位/动画/状态色)**一律保留在上层**。

**改动 1:能力下沉到基类,一个文件覆盖 22 个控件**

`ControlBase` 原本是 `virtual void paint() = 0`(每个控件自己画全部)。
改成**模板方法**：

```cpp
void ControlBase::paint(...) override final {      // 终态,派生类改不了
    if (ensureImageLoaded() && !cachedPixmap_.isNull()) { /* 画底图 */ }
    paintContent(painter, option, widget);         // 纯虚,各控件自己的矢量层
}
virtual void paintContent(...) = 0;                // 22 个控件只需改函数名
```

22 个控件的改动是**纯机械改名** `paint` → `paintContent`(22 个 .h + 22 个 .cpp),
新增的底图逻辑一行都不用碰它们。**这是选基类而不是逐个控件加属性的全部理由。**

**改动 2:`ImageControl` 的属性被删掉了,不是"重复定义"**

`ImageControl` 原本**自己就有** `imagePath` / `scaleToFit`。
基类加上同名属性后,一个类上会出现两个同名 `Q_PROPERTY` ——
哪个生效取决于 Qt 元对象的继承顺序,反射和序列化行为会变得不可预测。
所以把 `ImageControl` 自己的两个属性**删干净**,只保留"没配图时画个占位框"。
**两个真值来源 = 迟早有一次不匹配。**

**改动 3:相对路径,不存绝对路径**

存绝对路径 = 把刚修掉的 `tst_ProjectSchema` 硬编码 `E:/qianwie/...` 那个错
复制到产品代码里 —— 工程文件拷给同事、换个盘符,底图全丢。
所以存**相对工程文件目录**的路径,`basePath` 从 `EditorMainWindow` / `RuntimeCanvas`
一路传到 `ControlBase`。

顺带一个坑:**pixmap 缓存的判据是解析后的绝对路径,不是 `imagePath_` 属性值**。
按属性值判的话,`basePath_` 变了(打开另一个工程)而属性没变时会命中旧缓存 ——
画面上挂着的是上一个工程的图。`basePathChange_invalidatesCache` 专门守这条。

**改动 4:加载失败回退手绘,不是画灰底**

图没了(文件被删/路径错)如果画一片灰,用户看到的是"设了没反应",
和"图加载了但太暗"分不清。所以**直接不画底图、矢量层照旧**,
`qWarning` 打出来,属性面板那个输入框**描红边 + tooltip 提示**。

**属性面板**:输入框 + `[浏览…]` + `[清除]`。
`浏览…` 直接把绝对路径**转成相对工程目录**再存 —— 用户在文件对话框里
选的是绝对路径,存的时候不转,这个功能在别人机器上就是坏的。

**测试** `tst_ControlBackgroundImage` 8 条(渲到 QImage 数像素,不是只断言 getter):
- `validImage_actuallyPaints` —— **扫红色像素**。"设了路径但没画出来"是这个功能最容易的失败方式
- `imageIsUnderneathVectorLayer` —— 满罐时罐体中心必须是液体蓝,不是底图红。**专测分层顺序**
- `basePathChange_invalidatesCache` —— 两个临时目录、同名不同色的图,换 `basePath` 后画面必须变
- `brokenPath_fallsBackToVector` —— 坏路径不能崩,也不能画空白

`ctest` **59/59 全绿**(`build_tests.ps1 -Run` 实跑,含下面 6. F3 的 `tst_JsonLoadDiagnostics`),`hmi.exe` 构建通过。

> **编号说明**:这个功能原打成 "F.1",**提交前改成 E.8** —— 阶段 F 是报警(下一步),
> 底图是 E 阶段画面的延续,打成 F.1 就是本文开头批评的 E.5 撞车,
> **同一天犯第二次没有意义**。E.7 已被复制/粘贴占用,故取 E.8。

### 已知遗留
- ⬜ 等比缩放一个**已旋转**的控件时同步旋转（保持形状）—— E 阶段只保证"不出离谱值"
- ⬜ 旋转只按 90° 整数倍换光标；45° 一档要补表（算法不用改，加表即可）
- ⬜ 主题 / Lua —— 已拍板推 v0.3.0

#### 6. F3 实测 · "加新变量 = 改 JSON 一行"

**怎么测的**：手工在 `default.json` 里加 5 个变量，然后调**生产的** `Project::loadFromFile`
—— 不是重写一份解析器，那样测的是我自己的代码不是产品的代码。这是本项目 F3 之后一直
"未真验证"的验收缺口。

**结论：卖点成立。** 5 个变量全部加载，address / data_type / access / deadband /
poll_interval_ms / alwaysPoll / range 逐字段断言全对；v1→v2→v3 schema 迁移无人值守完成。

**但暴露 3 个问题 —— 全部是"静默失败"或"报错无用"，已修。**

##### 6.1 报错不含变量名、不含字段、两种错报同一句话

`data_type` 写成小写 `int16`、漏写 `access`、缺 `name` —— 三种完全不同的错，
原来报出来是同一句 `"variable 字段缺失或类型错误"`，且**不含变量名**。
200 个变量的工程里，第 137 个写错一个字母，用户完全不知道该改哪一行，只能挨个试。

改成错误信息带**变量名 + 字段名 + 合法值**：

```
第 6 个 variable 解析失败:
变量 "Boom": "data_type" = "int16" 不合法
  合法值:Bool, Int16, UInt16, Int32, Float（注意大小写,小写 int16 无效）
```

> 合法值是 `keyCount()/valueToKey(i)` 现场拼的 —— `QMetaEnum` 没有 `keys()` 成员。
> 写死一份枚举名列表的话，加新类型时它会静静过期，变成第二种静默失败。

##### 6.2 未知字段静默丢弃

手打 `dead_band`（少个下划线）→ 死区没生效，**但用户以为配了**。
配错和没配长得一模一样 —— 这就是静默失败。

改成 `qWarning` 点名变量和字段。**只警告不报错**：报错会破坏前向兼容
（新版本加的字段被老版本读到时，不该直接拒绝加载整个工程）。
"这个字段当前版本用不上"和"用户拼错了"是两回事，不该同等对待。

##### 6.3 解析中途失败，内存里留"半个工程"

`clear()` 只在 `loadRootFromFile` 开头调一次，而下面 5 个解析循环各有 `return false`
—— 走到那里时前 N 个变量/报警已经建出来了。调用方若不检查返回值直接继续用，
就拿到了残缺状态。

收成一个 `failWith()` lambda 统一清。**抽 lambda 不是为了省那 3 行**，是为了
**不再有第 6 处 `return false` 忘了清** —— 这正是"每处各写一遍"必然漏的形状。

##### 6.4 附带发现：重名是静默替换（未修，留待拍板）

`VariableManager::addVariable` 碰到同名变量是**替换**不是拒绝（6.3 有意为之 ——
替换前后要 emit `variableReplaced` 让报警/绑定更新 `Variable*` 指针）。
所以手改 JSON 写两个同名变量，第一个被悄悄丢掉，**零提示** —— 跟 6.2 同一类。

`VariableManager.h:20` 的旧注释「返回 false:name 重复」**是错的**，已更正 ——
不更正的话下一个人会照着它写测试、把这个有意行为当 bug"修"掉。
`tst_JsonLoadDiagnostics::duplicateName_silentlyKeepsLast` 把当前真实行为锁住了，
但**只陈述事实，不主张该不该改**。

> **这 4 条是同一个病**。项目里它已经咬过 4 次：`efb0f56` 归因错误、旋转方案 2/3 分支多余、
> B 组 4 张图 2 个月没确认、这次的未知字段。**"加载成功"和"加载对了"是两件事，
> 而产品目前只报告前者。**

##### 测试

`tst_JsonLoadDiagnostics` 13 个用例（`ctest` 58 → **59/59 全绿**）：
正向手工加 5 变量逐字段断言 · 报错点名变量/字段/合法值 · 指出第几个变量失败 ·
两种错报不同句 · 未知字段忽略而不拒载 · 标准字段不刷噪音 · 失败不留半成品（两条路径）。

**改动文件**：`JsonSerializer.h/.cpp`、`Project.cpp`、`VariableManager.h`（仅注释）。

#### 7. F1 · 报警历史存出孤儿行 —— 「超额完成」是单测层面的

开 F 之前通读报警代码。**F6 之前标的 ✅「超额完成:4 档 + 列表 + 闪烁 +
触发/确认/恢复三态」要降级为 🟡** —— 那是**单测层面**的 ✅,不是产品层面的。

##### 7.1 历史表里每一条"恢复"行都是孤儿

`AlarmManager::onCheckerRecovered` 的顺序是 **erase → emit**:

```cpp
it->recoveredAt = now();
activeAlarms_.erase(it);        // ← 记录没了
emit alarmRecovered(id);        // ← 只传 id
```

而 `AlarmRecorder::onAlarmRecovered` 靠**遍历 `activeAlarms()`** 取完整数据 ——
刚 erase 的那条**必然遍历不到**,直接走兜底 `insertAction(id, {}, 0, ...)`。

**结果:历史表里每一条"恢复"行的 `name`/`level`/`variable_name`/
`trigger_value`/`threshold` 全空。** 事故追溯查出来是一行只有 id 和时间的孤儿。

**为什么两个月没人发现:** 旧测试 `recordRecovered_writesActionTwo` 只断言
`action==2 && id 匹配` —— 恰好是这条路径上**唯一没坏的两样**。
断言挑在了不会红的地方。

##### 7.2 修法(不只是调顺序)

1. 恢复的记录进 `archived_`(有界 500 条)而非直接销毁
   —— 只调顺序的话 `acknowledgedAt`/`state` 照样当场蒸发,
   「没来得及确认值就回来了」这种现场最常见的情况无从回答
2. `alarmRecovered` 多带一个 `const Alarm&` —— 下游不必回查一个可能已空的容器
3. `state` 置 `Cleared` —— 这个枚举值定义在 `Alarm.h:24` 一直没人写,是死代码
4. `clearAll()` 连存档一起清 —— 换工程时 `findAlarm()` 会串到上个工程的数据
5. `findAlarm(id)` 正确的取法:先 active 后 archived_

##### 7.3 改信号签名的回归风险已钉住

全仓有两个消费者是**老签名**(只接 `qint64`):
`hmi::onAlarmRecovered`(`hmi.cpp:1350`)、
`AlarmListControl::onAlarmRecovered`(`AlarmListControl.h:49`)。

Qt 允许"多参信号 → 少参槽"所以不影响它们,但**没有编译期检查兜底**:
失配的症状是"UI 不更新了",跟代码看着没问题完全不搭边,极难查。
`legacyIdOnlySlot_stillReceivesRecovery` 专门钉这条。

##### 7.4 测试有效性做了反向验证

临时把行为改回旧的 erase 顺序(保留新 API,只让行为退化),
`tst_AlarmRecorder` **7 条立刻变红**,改回来又全绿。
**这证明这些测试测的是行为,不是代码的形状。**
新增 7 条用例,`ctest` 仍 **59/59 全绿**(并入既有 `tst_AlarmRecorder`)。

##### 7.5 附带发现:报警 UI 有两套,能力不对等

| | `hmi.cpp` 的 `ui.alarmTable` | `src/widgets/AlarmListControl` |
|---|---|---|
| 用在哪 | 主画面(运行时) | 编辑器画布 |
| 闪烁 | ✅ `alarmBlinkTimer_` 500ms(`hmi.cpp:387-389`) | ❌ 无 |
| 未确认计数 | ❌ | ❌ |
| 确认入口 | ❌ 只读 | ❌ 只读 |

两套都只按 `id` 更新行文字。**F 阶段要么统一,要么明确"主画面那套才是运行时权威"。**

> **教训(第四次同类)**:`efb0f56` 归因错误、B 组 4 张图 2 个月没确认、
> F3 未知字段静默丢弃、F1 断言挑在不会红的地方 ——
> **都是"测试绿了 ≠ 功能能用"**。这次靠**读生产代码 + 反向验证测试有效性**抓到,
> 不是靠加测试。

**改动文件**:`AlarmManager.h/.cpp`、`src/history/AlarmRecorder.h/.cpp`、
`tests/tst_AlarmRecorder.cpp`。

---

### ▸ 2026-09-28 ~ 09-29

### 阶段 E · E.1c 补齐 + 收尾（Path 2「降级 E」）

**写在最前面**：本节之前 CHANGELOG 停在 0.2.0-rc1（E.4d-follow-7 / 18 控件）。
这 3 天做完了 E.1c 全部 5 个工业控件 + 写回 PLC 通道 + Undo 全覆盖，控件库 **22 个全落地**，
`ctest` 从「52/53，10 个长期红」变成 **53/53 全绿**。

#### 1. `ControlBase::writeToPlc` —— 控件写回 PLC 通道（计划外前置，但绕不过去）

**发现**：`ControlBase` 当时是**单向**的。`onVariableValueChanged` 只做「PLC 推过来 → 更新显示」，
反方向推不出去。而 `ToggleControl.cpp:63-70` 鼠标点击翻转本地值并发 `toggled` 信号，
**grep 全仓库没有任何人接这个信号**。也就是说当时 22 个控件**全是只读显示器,一个都写不回 PLC**。

对阀门/泵/电机是致命的 —— 不能点开的阀门、不能启停的泵就只是 5 张图片。

- 新增 `ControlBase::writeToPlc(v)`：`setValue` + `Variable::setValue` + `markDirty`。
  `markDirty()` → `WriteScheduler::onTick` 扫 `isDirty()` 发出去，**不用动 WriteScheduler**。
- 拒绝条件：未绑定 / 变量只读 / 编辑器模式 → 返回 `false`。
- 顺带修好 `ToggleControl` 断线的 `toggled`。
- 测试：`tst_ControlBaseWrite`。**最要紧的一条是 `click_readOnly_doesNotFlip`** ——
  只读变量必须连本地值都不许翻，否则画面会显示一个根本没发生的状态。

#### 2. 5 个工业控件（E.1c 原计划 0 个，全部新写）

| 控件 | 外观 | 交互 |
|---|---|---|
| `TankControl` | 矩形 + 底部液位填充 + 刻度 | 只显示（`minimum`/`maximum`/`tankColor`/`liquidColor`） |
| `PipeControl` | 圆角矩形管身 | 只显示（流量 > 0 推导 `flowing`） |
| `ValveControl` | 双三角（标准阀门符号） | **点击切换开/关 → writeToPlc** |
| `PumpControl` | 圆 + 3 叶片转子 | **点击启停 → writeToPlc**，带旋转动画 |
| `MotorControl` | 圆 + M 字 | **点击启停 → writeToPlc**，带旋转动画 |

**`SpinAnimator`（泵/电机共用）修了一个真 bug**：原来的循环逻辑是死代码。
`delta = next - lastLoop_*360` 里 `next` 恒 ≥ 0，`delta < 0` 永不成立，`lastLoop_` 从不递增；
而且纯累加在**掉一帧**时会把整圈丢掉（角度从 355 跳到下一圈的 5，累加以为只走了 5°），
表现为泵的转速随卡顿忽快忽慢。改用 `QAbstractAnimation::currentLoop()`（**是 public 的**）
+ 新增 `offset_` 让停止后重启从停下处续转而不是跳回 0°。
测试 `tst_SpinAnimator` 的 `droppedFrame_doesNotLoseAWholeTurn` 锁住这一点。

#### 3. 修一个静默失败的生产 bug：控件工厂注册表

`tst_MotorControl::pumpAndMotor_areDistinctTypes` 报「Pump 不在注册表里」。
根因：`ControlBase.cpp` 的工厂 `QHash<QString, FactoryFn>` **由构造函数填充**，
而 `EditorMainWindow.cpp` 开头那串 `delete new XxxControl;` 就是为了逼所有构造函数跑一遍。
**新增的 5 个控件没被加进那串 `delete`** —— 后果:① 调色板上不出现这 5 个控件
② 工程文件里存着它们,`loadFromFile` 静默跳过。两个症状都是「看起来坏了但说不清哪坏」。
已修 + 加 2 个回归断言(`tst_EditorMainWindow`:调色板项数 == 22)。

#### 4. 10 个过时测试的 JSON 键名 —— 基线**首次**全绿（52/53 → 53/53）

> ⚠ **归因更正**：这 10 个失败此前被记成「生产代码 `toJson`/`fromJson` 键名不匹配（w/h vs width/height）」。
> **那是错的。** 生产代码是对称的（`propertiesToJson` 走反射输出嵌套的 `position`/`size`，
> `propertiesFromJson` 读回来），**一个字都不用改**。
> 错的是**测试在断言一个从未存在过的 JSON 格式** —— 写的是平铺 `x`/`y`/`w`/`h`，
> 而 `Q_PROPERTY` 名是 `position`/`size`。`obj.contains(name)` 一个都匹配不上，
> **整个对象被静默忽略**，控件保持默认值。失败信息只说「值不等」，完全看不出是键名没匹配上。

改完顺手给 `tst_LabelControl` 加了 `toJson_fromJson_roundTrips`：
原来的 toJson 测试只验输出内容，**两边一起错也照样绿**。

#### 5. E.4d-follow-8：9 个对齐/等尺寸动作补 Undo

EditorMainWindow 的 6 个对齐 + 3 个等尺寸原来直接调 `setPosition`/`setSize`，**零 Undo 包装**。
用户按了左对齐，Ctrl+Z 撤不回来 —— 排版是反复试错的操作。

- 新增 `GeometryChangeCommand`：记「一批控件的矩形」而不是 N 条单属性命令
  （多选下「一次 Ctrl+Z = 一步操作」是硬要求，**退一半的排版比不撤销更困惑**）。
- 快照/入栈抽成 `snapshotGeometry()` + `pushGeometryCommand()` 两个辅助，9 个动作强制同一套写法。
- **几何没变就不 push** —— 否则 Ctrl+Z 会「按了没反应」。
- merge 保留**最早**的 `oldRects`（写反的话退一次之后还有控件没对齐）。
- `tst_GeometryUndo` 21 用例全绿。**这 9 个动作的 Undo 覆盖此前是 0。**

#### 6. E.4d-follow-9：选中框渲染测试（`efb0f56`）—— 生产代码一行没改

计划书说 `SelectionFrameItem::paint()` 缺蓝色虚线描边、要补外圈描边。**读 `.cpp` 发现笔刷在构造时就配好了。**
与其照着"没读过的实现"去改一个正在工作的东西，不如先证明它到底画不画得出来 ——
新增 `tst_SelectionFrameRender`（7 用例），把 frame 渲进 `QImage` 数像素。

**7/7 通过，生产代码零改动。** E 阶段挂着的"看得见的问题"(`bug图/图1.png`) 本来就是好的。

> 写这个测试时踩了两个**假象**,差点照着去改生产代码:
> ① 2px cosmetic pen 是**画在路径中心线上**的,一半落在 rect 外 → 图像正好等于 frame 尺寸时数不到像素
>    → 以为没画,其实是被裁了;
> ② 一边减了 scene 偏移一边还在局部坐标里 paint → 偏移减了两遍,框"飞"到画布外
>    → 以为位置算错了。
> **这就是"先跑再看"比"读文档就动手"值钱的地方。**

#### 7. E.4d-follow-10：旋转收尾（`3f63ddf`）—— 计划书说改 3 处，实测 2 处不用改

计划书把这条尾巴标成"风险最高、单独排"，理由是**要动的 3 处正是 E.4d 刚逐个修好的代码**
（`3163532` group handle position、`8a05de4` frame follow multi-move、`3372f67` handle 视觉对齐）。

先写 `tst_Rotation`（10 用例）当诊断量了一遍，**结论是 3 处里有 2 处本来就不用改**：

| 计划书说 | 实测 |
|---|---|
| 给 `ControlBase` 加 `Q_PROPERTY(qreal rotation)` | **不用加** —— `QGraphicsItem` 自己就有(`qgraphicsitem.h:497`)，不是 FINAL，反射已经列得出来，JSON 已经存读。照做会变成"子类覆盖父类同名属性" |
| `layoutHandlesFor` 要让 8 个 handle 位置跟着转 | **不用改** —— handle 是 target 的**子 item**，父一转它们跟着转（Qt 的父子 transform）。`handles_doNotFollowRotation_currently` 一开始是红的，细看是**断言写错了**：旋转重新定义了"哪个角在左上" |
| `SelectionFrameItem` 可能不用改但要实测确认 | **实测确认要改** —— `sceneBoundingRect()` 会变，但 frame 没接 `rotationChanged` |
| `applyProportionalResize` 含旋转控件时语义不对 | 输出仍是有效值（非负、非 0、不跑飞）。严格讲语义确实不对，那是更大的问题，留 v0.3.0 |

真修的 2 处：
1. **`ResizeHandleItem::applyCursorForRotation()`** —— 原来在左边的点转 90° 后视觉上到了上边，光标还是 `SizeHor`。
   按 target 当前 rotation 查 3 张 8 项表换光标。**非 90 整数倍不动** —— 任意角度下
   "这个点算左边还是上边"没有唯一答案，猜错比不改更糟（会出现"箭头朝左但只能上下拖"）。
2. **`EditorMainWindow::onRotationChanged()`** —— 接 `rotationChanged` 后同刷选中框和 handle 光标。
   **光标刷新必须走信号**，塞在 `installSelectionFrame()` 里没用 —— 后者只在选中变化时跑。

> ⚠ 踩到的坑：`connect(t, &QGraphicsItem::rotationChanged, ...)` 编译不过（`error C2039`）。
> 那个信号实际声明在 **`QGraphicsObject`** 里(`qgraphicsitem.h:530`)—— 信号要有 moc 才存在，
> 得继承 QObject。**属性写在基类、信号住在派生类**，这个错位很容易踩。

**E 阶段最担心的风险没有发生**：`tst_HandleVisualAlignment` / `tst_ResizeHandle` / `tst_EditorMainWindow` 全绿，
旋转没有重新打开 E.4d 修好的任何 bug。`ctest` **55/55 全绿**。

### 已知遗留
> 本节是 **2026-09-28~29 的历史快照**,当时的 55/55 是真的。更晚的进展见上面 `[Unreleased] - 2026-09-30`。

- ✅ ~~`SelectionFrameItem::paint()` 视觉（`bug图/图1.png`）~~ —— 见上 #6，本来就是好的
- ✅ ~~`ControlBase::rotation` + handle 跟随~~ —— 见上 #7，E 阶段闭合
- ⬜ 等比缩放一个**已旋转**的控件时同步旋转（保持形状）—— 本阶段只保证"不出离谱值"
- ⬜ 旋转只按 90° 整数倍换光标；45° 一档要补表（算法不用改，加表即可）
- ⬜ 主题(亮/暗)/ Lua(sol2) —— 已拍板推 v0.3.0

---

## [0.2.0-rc1] - 2026-09-28

### 阶段 A · 工程化基线 · **验证通过** 🎉（补档）
- A 阶段 8/8 验收已于 2026-09-11 通过，2026-09-16 补做 A2-5（崩溃 dump）和 A3（日志文件验证）。详细记录保留在 [0.1.0] 节。

### 阶段 B · 用户/角色/权限 + 操作审计 · **代码落地 ✅**
- 数据模型：`src/auth/{Role,User,PasswordHasher}.{h,cpp}`
- 持久化：`src/auth/{UserStore,UserManager}.{h,cpp}`（JSON + load/save + 4 signals）
- 对话框全套：`LoginDialog` / `AdminSetupDialog` / `ChangePasswordDialog` / `NewUserDialog` / `UserManagementDialog` / `InactivityWatcher`（5 分钟超时 + 自动登出重登）
- 权限：`Permission`（enum + checkPermission）/ `UIPermission`（bindButtonEnable + bindActionEnable）
- 审计：`AuditLog`（单例 + 按天滚动 + 7 类事件入口）
- 测试：`tests/tst_{PasswordHasher,UserManager,UserStore,CurrentUser,Permission,UIPermission,AuditLog,AuditE2E}.cpp`

### 阶段 C · 多协议 + 多 PLC · **代码落地 ✅（ModbusDriver）/ ⚠️ S7/EIP stub**
- 抽象层：`src/drivers/{IPollDriver,DriverFactory}.{h,cpp}`
- Modbus：`src/drivers/ModbusDriver.{h,cpp}`（包装 ModbusMaster + 工厂选择）
- S7：`src/drivers/S7Driver.{h,cpp}` ⚠️ **当前是 stub**：`connectTo/sendRead/sendWrite` 都是 `qWarning + emit errorOccurred`，`loadSnap7Library()` 直接 return false。Snap7 DLL 没真动态加载（C.2.2 TODO）
- EtherNet/IP：`src/drivers/EipDriver.{h,cpp}` ⚠️ **当前是 stub**：libplctag LGPL 库未真接
- 协议 UX 锁：`src/drivers/ProtocolGuard.{h,cpp}` + 单测 `tst_ProtocolSwitch`

### 阶段 D · 历史库 + 曲线 + 报表 + Tag 增强 · **代码落地 ✅**
- 历史：`src/history/{HistoryRecorder,AlarmRecorder}.{h,cpp}`（SQLite + 心跳 60s + 30 天保留）
- 曲线：`src/widgets/TrendWidget.{h,cpp}` + `TrendControl`（QCustomPlot）
- 导出：`src/export/CsvExporter.{h,cpp}`（QTextStream 零三方依赖）
- 表达式：`src/tag/ExpressionParser.{h,cpp}`（Pratt 手写解析 + 依赖收集）
- 标签导入：`src/tag/TagImporter.{h,cpp}`（CSV-based）
- 测试：`tst_{HistoryRecorder,AlarmRecorder,CsvExporter,ExpressionParser,TagImporter,Trend}.cpp`

### 阶段 E · 画面框架(控件库 + WYSIWYG 编辑器)· **🟡 收尾中（E.4d）**

> ⚠ 本节记录的是 **rc1 时点(2026-09-28)的快照**，当时控件库 18 个。后续 E.1c 补了 5 个工业控件
> + 写回 PLC 通道 + Undo，见本文档顶部 **[Unreleased]** 节。**看当前状态请看 [Unreleased]。**

#### 控件库（E.1）✅ 18 控件（rc1 时点）
- 基类：`src/widgets/base/ControlBase.{h,cpp}`（E.4d-follow-6 已修 setPos 路径不触发 positionChanged）
- 静态显示：`LabelControl` / `NumberDisplay` / `TextDisplay` / `BarControl` / `GaugeControl` / `LedControl` / `ImageControl` / `RectangleControl` / `LineControl` / `GroupControl`
- 控制：`ButtonControl` / `ToggleControl` / `SliderControl` / `InputEditControl`（含 placeholder 实功能）
- 数据：`TrendControl` / `TableControl` / `AlarmListControl`（E.4b 已修 proxy widget 缩放/选不中 bug）

#### 编辑器（E.2–E.4d）✅ 核心就位，🟡 视觉/对齐细节收尾
- 主窗口：`src/editor/EditorMainWindow.{h,cpp}`（6 对齐 + 3 等尺寸 + JSON 存读 + undo/redo）
- 属性面板：`src/editor/PropertySheet.{h,cpp}`（反射驱动 + E.4d-follow-2 多选共同属性）
- 撤销栈：`src/editor/PropertyChangeCommand.{h,cpp}`（QUndoCommand + 200ms 合并）
- 复合编辑器：`src/editor/{SizeEditor,PositionEditor}.{h,cpp}`（E.4c QSizeF/QPointF）
- 调色板：`src/editor/PaletteWidget.{h,cpp}`（E.4a 拖拽 + mime type 注入）
- 缩放手柄：`src/editor/{ResizeHandleItem,GroupHandleItem}.{h,cpp}`（E.4b 8 handle + Shift 等比 + E.4d-follow-3 多选组 handle）
- 选中框：`src/editor/SelectionFrameItem.{h,cpp}` 🟡 **视觉延后**：paint() 缺蓝色虚线，对应 `bug图/图1.png`（SelectionFrame 框在控件内部）

#### E.4d follow-up 链路（最近 19 个 commit 全在这条线上）
| commit | 类型 | 摘要 |
|---|---|---|
| `3473fa6` | feat | E.4d-follow-7 multi-select same width/height/size actions |
| `4735de0` | fix | E.4d-follow-6 ControlBase.itemChange emits positionChanged on setPos path（修 `bug图/12.png / 12 (2).png`） |
| `8a05de4` | fix | E.4d-follow-5 selection frame follows multi-move / resize |
| `4804bec` | fix | E.4d-follow-4 remove redundant multiMove + regression test |
| `3163532` | fix | E.4d-follow-3 group handle position bug（修 `bug图/图6/9/10/11.png`） |
| `e76115b` | feat | E.4d-follow-3 multi-select group resize handles（修 `bug图/图7.png`） |
| `32e6604` | feat | E.4d-follow-2 PropertySheet multi-select common properties |
| `f77592a` | feat | E.4d follow-up SelectionFrameItem skeleton（视觉 deferred，`bug图/图1.png` 待修） |
| `feb5fef` | test | E.4d real-click multi-select regression + cleanup |
| `8f8d61b` | fix | add E.4c SizeEditor/PositionEditor to hmi.vcxproj |
| `14e19aa` | feat | E.4d multi-select + 6 alignment actions |
| `181969c` | feat | E.4c PropertySheet QSizeF/QPointF composite editors |
| `870f846` | fix | proxy widget resize on shrink (AlarmList/Trend/Table visible-shrink)（修 `bug图/图2/3.png`） |
| `cb5529e` | fix | ControlBase.setSize prepareGeometryChange + width/height Q_PROPERTY override |
| `3372f67` | fix | handle visual edge alignment + add 5 shrink-direction regression tests |
| `04b3ab6` | fix | proxy widget 吞事件 → AlarmList/Trend/Table 选不中 |
| `ca7b50a` | fix | TrendControl/AlarmListControl 缩放跟 widget bug |
| `bf1388a` | feat | E.4b 8 handle 缩放 + Shift 等比 |
| `0c5396f` | feat | E.4a 控件调色板 + 拖拽 + 接入 hmi.exe |

### F–I 阶段 · ⬜ 未启动
- F 报警（商业级）、G OPC UA + REST、H 配方 + 报表、I 安装包 + i18n

### 改善清单 30 条进度：8 ✅ / 1 🟡 / 21 ⬜
- ✅ #8 appendRecv 限大 / #19 CMakeLists 补 Binding/WriteScheduler / #20 build.cmd 移到 scripts / #21 main try-catch / #22 setApplicationName / #23 qDebug QLoggingCategory / #26 inventory/HMI.md 作废 / #29 Mapping 改存变量名
- 🟡 #24 QSettings（仅自启注册表，主流程未用）
- ⬜ 其余 21 条见 `docs/改善清单.md`

---

## [0.1.0] - 2026-09-11

### 阶段 A · 工程化基线 · **验证通过** 🎉

**A 阶段验收状态:8/8 项通过** 🎉(详见下文)

#### 新增(代码落地 2026-09-08)
- 安装包脚本(Inno Setup):`installer/hmi.iss`
- 单实例检测:`src/instance/SingleInstance.{h,cpp}`
- 系统托盘:`src/tray/SystemTray.{h,cpp}`
- 日志系统(QLoggingCategory + 每日滚动 + 30 天保留):`src/logging/Logging.{h,cpp}`
- 崩溃 dump(MiniDumpWriteDump):`src/crash/CrashHandler.{h,cpp}`
- 单元测试(Variable / VariableManager / Serializer):`tests/tst_*.cpp`
- CI(GitHub Actions windows-2022 + Qt 6.8.3):`.github/workflows/build.yml`
- 静态分析配置:`.clang-tidy`, `.clang-format`
- 阶段 A 文档:`docs/阶段A_工程化基线.md`
- **vcxproj 同步脚本**:`scripts/sync_vcxproj.py`(标准库 only,自动扫描源码 vs vcxproj 差异)

#### 改动
- `main.cpp`:重写,集成 logging + crash + single instance + tray + 自启注册表
- `CMakeLists.txt`:GLOB → GLOB_RECURSE(子目录自动捡)
- **vcxproj**:A 阶段 8 个新文件 + DbgHelp.lib 链接器
- **vcxproj**:删除重复的 `<ClInclude>` 标签(`<QtMoc>` 已隐含 `<ClInclude>` 语义,重复注册会触发 VS 加载失败)
- **子系统**:Debug + Release 都改 Windows 子系统(启动无控制台,qDebug 输出到日志)
- **README.md**:学习路线小节加 v0.2.0 锚点,目录树反映 `hmi/hmi/` 单层结构(2026-09-08 仓库根上移重构)

#### 验证记录(2026-09-11)

| # | 验收项 | 结果 |
|---|---|---|
| A1 | F5 编译通过 | ✅ |
| A2-1 | 启动 + 托盘图标 | ✅ |
| A2-2 | 关主窗口不退出 | ✅ |
| A2-3 | 单击托盘显隐切换 | ✅ |
| A2-4 | 单实例检测(退出码 0)| ✅ |
| **A4** | **ctest 3 测试全绿** | **✅ 100% pass** |
| A2-5 | 主动崩溃 → dump 文件 | ✅ 已验证(2026-09-16,见 dump/crash_20260916_093410_510.dmp,exception_code=0xC0000005) |
| A3 | 日志文件验证 | ✅ 已验证(2026-09-16,见 logs/hmi_20260916_094322.log,5 行 [INFO] 格式正常;30 天清理机制由 24h QTimer 触发,首次清理要等 24h) |

#### 已知问题 (Known Issues)
- **A2-2 气泡提示缺失**:`hmi.cpp::closeEvent` 未 override,点 X 关主窗口不会触发 `hideRequested` 信号 → 不会弹"程序已隐藏到托盘"气泡。**临时接受**:用户已确认按 A 阶段原始标准(关窗口不退出)通过。**正式修法**:A 阶段回顾时统一补,5 行 closeEvent override。
- **Inno Setup installer 未实际编译产出**:脚本就绪,但 windeployqt + ISCC 实际打包放到 I 阶段。
- **vcxproj 手动同步**:虽有 `scripts/sync_vcxproj.py` 自动报告差异,但 vcxproj 实际写入仍需手动(或用脚本的 `--apply`)。文档同步约定见 `docs/现状.md` 第六节。

#### 跳过项说明
- A2-5 / A3 已于 2026-09-16 补做,详见上方表格。
- A3 中"30 天清理"机制由 24h QTimer 首次触发后才能真实验证,需 HMI 长跑 24h 后回头核对 `logs/` 目录。

---

## [0.0.x] - 2026-08 及以前

阶段 0~6 完成(详见 `docs/现状.md`)
- 阶段 0: Qt 热身
- 阶段 1: TCP 客户端(超时 + 重连 + 心跳)
- 阶段 2: Modbus RTU/TCP(0x01~0x10 + 异常)
- 阶段 3: 变量模型(订阅发布 + 轮询 + 死区)
- 阶段 4: 控件绑定(变量 ↔ UI 双向)
- 阶段 5: 业务层(状态机 + 报警 + 联动)
- 阶段 6: 工程文件(JSON 存读) — 6.5 端到端验收待做

---

## 下一步 · E 阶段尾巴 + 阶段 F 启动决策（2026-09-29 更新）

E 阶段尾巴（半天 ~ 1 天，做完 E 阶段彻底关闭）：
- 补 `SelectionFrameItem.cpp` 的 `paint()` 视觉（对应 `bug图/图1.png`）
- `ControlBase::rotation` + handle 跟随 —— **已明确单独排**，风险最高。
  要同时动 `ResizeHandleItem::layoutHandlesFor` / `SelectionFrameItem` / `GroupHandleItem::applyProportionalResize`
  三处，而这 3 处正是 E.4d 那 19 个 commit 刚逐个修好的代码。
  每改一处跑一次 `tst_HandleVisualAlignment` + `tst_ResizeHandle` + `tst_EditorMainWindow`。
  阻力大就只加属性不做 handle 跟随。详细风险表见 `docs/阶段E.0_从这里继续.md` 节 7。

> ~~原清单里的 vcxproj.filters 分组 / CMakeLists 显式列表 / `.bak` 清理 / `.gitignore` 已随 `1114bc0` 完成。~~

阶段 F 启动（商业级报警，2-3 周 P1）：
- Wqian 一句话"阶段 F 启动" → 展开 F 工单
- 详见 `docs/路线图.md`

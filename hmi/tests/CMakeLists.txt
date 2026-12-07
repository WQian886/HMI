# 阶段 A · A5 单元测试
# 用 Qt Test,跟主程序共用 core 源码

cmake_minimum_required(VERSION 3.21)
# ★ 阶段 G(2026-11-13):加 C 语言(与主工程一致)。
#   理由同 hmi/CMakeLists.txt:open62541 / mbedTLS 都是 C 源码。
#   ★ 两边必须一致 —— 主工程只声明 CXX 而这边声明 C CXX(或反过来),
#     编出来的 open62541 配置就可能不一样(结构体布局漂 ⇒ 玄学崩溃)。
project(hmi_tests LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
# ★ 2026-10-20:主工程 CMakeLists.txt 第 8 行有这条,测试工程【漏了】。
#   漏了它的表现是 qrc 源文件【被静默忽略】—— 不报错、不警告、不生成任何东西,
#   只有等运行时报"读不到 :/..." 才看得出少了点什么。
#   tst_Theme 正是靠它才能读到 hmi.qrc 里的样式表(与主程序同一份登记)。
set(CMAKE_AUTORCC ON)

# ★ 2026-11-13(阶段 G):Qt 下限抬到 6.8(跟主工程一致)+ 加 HttpServer。
#   6.8 的理由:QHttpServer 的路径参数 <arg> 是 6.8 才有的。
#   下限不统一的话,主工程要求 6.8、测试工程不要求 ⇒ 本机过、CI 上炸。
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Test Widgets Network SerialBus Sql PrintSupport UiTools HttpServer)
# ★ 2026-10-24:找 Python 解释器(给 Q_OBJECT 判据检查用)。
#   硬编码 "python" 会在 CI 上炸:windows-2022 runner 上命令名可能是
#   python / py / python3,不一定叫 python。让 CMake 自己找。
#   找不到也不致命 —— 那两条测试标成 DISABLED,而不是让整个 ctest 失败。
find_package(Python3 COMPONENTS Interpreter QUIET)
enable_testing()

# 主程序源码目录(用来 include 头文件)
set(HMI_SRC_DIR ${CMAKE_CURRENT_LIST_DIR}/..)
include_directories(${HMI_SRC_DIR})
# 阶段 B · B1:src/auth/ 头文件(#include "auth/Role.h" 风格)
include_directories(${HMI_SRC_DIR}/src)
# ★ D.2(2026-09-20):QCustomPlot 头文件路径(TrendWidget.h include "qcustomplot.h")
include_directories(${HMI_SRC_DIR}/3rdparty/qcustomplot)

# ★ 阶段 G(2026-11-13):OPC UA 后端 —— 【与主工程共用同一份】cmake/OpcUa.cmake。
#   不共用的话,open62541 的编译配置会漂(见那份文件头的注释)。
#   它定义 hmi_mbedtls / hmi_opcua 两个静态库,本工程 hmi_core 链 hmi_opcua。
include(${HMI_SRC_DIR}/cmake/OpcUa.cmake)

# 测试要链接的核心源文件
set(HMI_CORE_SOURCES
    ${HMI_SRC_DIR}/Variable.cpp
    ${HMI_SRC_DIR}/VariableManager.cpp
    ${HMI_SRC_DIR}/JsonSerializer.cpp
    # ★ 2026-10-21:util/Paths —— 应用数据目录的唯一出处。
    #   Logging / AuditLog / UserStore / HistoryRecorder / CrashHandler
    #   现在都从它那儿拿目录(以前各算各的),所以它必须进 hmi_core。
    ${HMI_SRC_DIR}/src/util/Paths.cpp
    # ★ 2026-10-25:util/ValueCoercion —— 值类型适配。
    #   ControlBase(控件写回)和 ActionManager(报警联动)都要调它,
    #   所以它必须进 hmi_core,否则链接不过。
    ${HMI_SRC_DIR}/src/util/ValueCoercion.cpp
    # 阶段 A · A3 日志(UserManager 用 qCInfo/qCWarning)
    ${HMI_SRC_DIR}/src/logging/Logging.cpp
    # 阶段 B · B1 用户/角色/密码哈希
    ${HMI_SRC_DIR}/src/auth/Role.cpp
    ${HMI_SRC_DIR}/src/auth/User.cpp
    ${HMI_SRC_DIR}/src/auth/PasswordHasher.cpp
    # 阶段 B · B1.2 UserManager
    ${HMI_SRC_DIR}/src/auth/UserManager.cpp
    # 阶段 B · B1.3 UserStore
    ${HMI_SRC_DIR}/src/auth/UserStore.cpp
    # 阶段 B · B2.2 CurrentUser
    ${HMI_SRC_DIR}/src/auth/CurrentUser.cpp
    # ★ 2026-11-10 (G-30):用户管理对话框 + 新增用户对话框。
    #   以前这两个对话框【零测试覆盖】—— 全仓体检发现的 4 个之一。
    #   它们要进 hmi_core,是因为 tst_UserManagementDialog 要真的把对话框
    #   构造出来看表填得对不对(不构造就只是"测了个寂寞")。
    ${HMI_SRC_DIR}/src/auth/UserManagementDialog.cpp
    ${HMI_SRC_DIR}/src/auth/NewUserDialog.cpp
    # ★ 2026-10-14:B2.2 InactivityWatcher(自动注销)
    #   【为什么现在才加】做 24h 长跑的 --soak 时发现它【零测试覆盖】——
    #   而它是个【安全特性】(5 分钟无操作自动注销)。
    #   --soak 要在长跑期间关掉它,那就等于改了安全特性的生命周期,
    #   却没有一个测试能回答"正常路径有没有被弄坏"。
    #   这跟改善清单 #13 一模一样的结构:【没有测试 ≠ 改动安全】。
    ${HMI_SRC_DIR}/src/auth/InactivityWatcher.cpp
    # 阶段 B · B3 Permission
    ${HMI_SRC_DIR}/src/auth/Permission.cpp
    # 阶段 B · B4 UI 权限绑定
    ${HMI_SRC_DIR}/src/auth/UIPermission.cpp
    # 阶段 B · B5 操作审计
    ${HMI_SRC_DIR}/src/auth/AuditLog.cpp
    # 阶段 C · C.0 schema 演进
    ${HMI_SRC_DIR}/Project.cpp
    ${HMI_SRC_DIR}/ActionManager.cpp
    ${HMI_SRC_DIR}/ThresholdAlarmChecker.cpp
    ${HMI_SRC_DIR}/TcpClient.cpp
    ${HMI_SRC_DIR}/Alarm.cpp
    ${HMI_SRC_DIR}/AlarmManager.cpp
    # ★ F5(2026-10-08):报警声音/蜂鸣
    #   【为什么声音层也要进 HMI_CORE_SOURCES】add_hmi_test 把这整个列表
    #   编进每一个测试。少加一行 = 链接期报一串"无法解析的外部符号",
    #   报错点全在测试文件里,离病根(这一行没加)很远。
    ${HMI_SRC_DIR}/AlarmSoundPlayer.cpp
    ${HMI_SRC_DIR}/src/alarm/AlarmSoundDialog.cpp
    ${HMI_SRC_DIR}/PollScheduler.cpp
    ${HMI_SRC_DIR}/ModbusMaster.cpp
    ${HMI_SRC_DIR}/WriteScheduler.cpp
    # ★ 2026-10-19:WriteFailChecker 此前【一直】没进这个列表。
    #   变量引用扫描要证明"非阈值报警会被列成查不到的",就得有一个真的
    #   非阈值报警实例 —— 而唯一那种就是它。它是生产代码,不是测试替身,
    #   用真类才能证明"生产里那类报警确实落进查不到那个桶"。
    #   这也正是上面 AlarmSoundPlayer 那段注释说的那个坑:
    #   漏一行 = 链接期报一串"无法解析的外部符号",报错点在测试文件里,离病根很远。
    ${HMI_SRC_DIR}/WriteFailChecker.cpp
    # ★ 2026-10-19:变量引用扫描(阶段 1)
    ${HMI_SRC_DIR}/VariableRefScan.cpp
    # 阶段 C · C.1 协议抽象层
    ${HMI_SRC_DIR}/src/drivers/IPollDriver.cpp
    ${HMI_SRC_DIR}/src/drivers/ModbusDriver.cpp
    ${HMI_SRC_DIR}/src/drivers/DriverFactory.cpp
    # 阶段 C · C.2 S7 协议适配器(2026-09-18)DriverFactory 创建 S7Driver 需要链接 S7Driver.cpp
    ${HMI_SRC_DIR}/src/drivers/S7Driver.cpp
    # 阶段 C · C.3 EIP 协议适配器(2026-09-18)DriverFactory 创建 EipDriver 需要链接 EipDriver.cpp
    ${HMI_SRC_DIR}/src/drivers/EipDriver.cpp
    # ★ 2b(2026-10-19):多 PLC 连接管理(把 plcs[] 变成运行期真的在线的 N 台)
    #   IPlcDriverProvider.h 是纯接口无 Q_OBJECT,不进列表(没有 .cpp)。
    ${HMI_SRC_DIR}/src/plc/PlcConnectionManager.cpp
    # ★ 2b 阶段6(2026-10-19):PLC 配置对话框(形状照 AlarmConfigDialog)
    ${HMI_SRC_DIR}/src/plc/PlcConfigDialog.cpp
    # ★ 2026-10-19:变量配置对话框 —— 【两份 CMakeLists 都要登记】
    #   漏了这份的症状是链接期 LNK2019 undefined symbol,
    #   而 hmi/CMakeLists.txt 里明明已经加了 —— 两个独立的源文件列表,
    #   只加一个不会报任何配置错(这个坑在 WriteFailChecker 上踩过一次)。
    ${HMI_SRC_DIR}/src/plc/VariableConfigDialog.cpp
    # ★ 2026-10-10:协议下拉框置灰(tst_ProtocolComboGrey 调的是这个生产函数)
    ${HMI_SRC_DIR}/src/drivers/ProtocolAvailabilityUi.cpp
    # ★ 2026-10-16:菜单栏(tst_MenuBar 调的是 hmi.cpp 调的那个同一个 buildApplicationMenu)
    ${HMI_SRC_DIR}/src/ui/MenuBuilder.cpp
    # ★ 2026-11-02:"当前支持的功能"对话框的文案。
    #   原来那段文字整段硬编码在 hmi.cpp 里 —— 而 hmi.cpp 不在 hmi_core 里
    #   ⇒ 没有任何测试能看见它 ⇒ 它说了三句假话(多 PLC 那三句)。
    #   抽出来之后,hmi.cpp 与测试调的是【同一个函数】。
    ${HMI_SRC_DIR}/src/ui/CapabilityReport.cpp
    # 阶段 D · D.1 SQLite 历史库(2026-09-18)
    ${HMI_SRC_DIR}/src/history/HistoryRecorder.cpp
    # ★ D.3(2026-09-20):报警持久化(对称 HistoryRecorder + alarm_history 表)
    ${HMI_SRC_DIR}/src/history/AlarmRecorder.cpp
    # ★ F4(2026-10-08):报警历史查询视图
    ${HMI_SRC_DIR}/src/history/AlarmHistoryView.cpp
    # ★ D.4(2026-09-20):CSV 导出
    ${HMI_SRC_DIR}/src/export/CsvExporter.cpp
    # ★ D.6(2026-09-20):派生表达式解析器(Pratt 手写)
    ${HMI_SRC_DIR}/src/tag/ExpressionParser.cpp
    # ★ D.7(2026-09-20):标签导入器(CSV-based)
    ${HMI_SRC_DIR}/src/tag/TagImporter.cpp
    # ★ F4-a(2026-10-08):报警配置对话框(只读 + 草稿导出)
    ${HMI_SRC_DIR}/src/alarm/AlarmConfigDialog.cpp
    # ★ D.2(2026-09-20):历史曲线控件 + QCustomPlot
    ${HMI_SRC_DIR}/src/widgets/TrendWidget.cpp
    ${HMI_SRC_DIR}/3rdparty/qcustomplot/qcustomplot.cpp
    # ★ E.1(2026-09-20):控件基类 + LabelControl
    ${HMI_SRC_DIR}/src/widgets/base/ControlBase.cpp
    ${HMI_SRC_DIR}/src/widgets/LabelControl.cpp
    # ★ E.1a-2(2026-09-20):NumberDisplay + TextDisplay
    ${HMI_SRC_DIR}/src/widgets/NumberDisplay.cpp
    ${HMI_SRC_DIR}/src/widgets/TextDisplay.cpp
    # ★ E.1a-3(2026-09-20):Bar + Gauge + LED
    ${HMI_SRC_DIR}/src/widgets/BarControl.cpp
    ${HMI_SRC_DIR}/src/widgets/GaugeControl.cpp
    ${HMI_SRC_DIR}/src/widgets/LedControl.cpp
    # ★ E.1a-4(2026-09-20):Image + Rectangle + Line + Group
    ${HMI_SRC_DIR}/src/widgets/ImageControl.cpp
    ${HMI_SRC_DIR}/src/widgets/RectangleControl.cpp
    ${HMI_SRC_DIR}/src/widgets/LineControl.cpp
    ${HMI_SRC_DIR}/src/widgets/GroupControl.cpp
    # ★ E.1b(2026-09-20):Button + Toggle + Slider + InputEdit
    ${HMI_SRC_DIR}/src/widgets/ButtonControl.cpp
    ${HMI_SRC_DIR}/src/widgets/ToggleControl.cpp
    ${HMI_SRC_DIR}/src/widgets/SliderControl.cpp
    ${HMI_SRC_DIR}/src/widgets/InputEditControl.cpp
    # ★ E.1b-2(2026-09-20):Trend + Table + AlarmList
    ${HMI_SRC_DIR}/src/widgets/TrendControl.cpp
    ${HMI_SRC_DIR}/src/widgets/TableControl.cpp
    ${HMI_SRC_DIR}/src/widgets/AlarmListControl.cpp
    # ★ 2026-10-14:报警行配色。AlarmListControl 和 hmi.cpp 都调它,
    #   漏了这里会 LNK2019(三个未解析符号)—— 而 hmi/CMakeLists.txt 那份是另一份列表。
    ${HMI_SRC_DIR}/src/alarm/AlarmRowPalette.cpp
    # ★ 2026-10-24:报警【行】的呈现(行怎么造/怎么改状态/怎么上色/留多少行)。
    #   主画面 hmi.cpp 与运行时画布 AlarmListControl 现在都调它 ——
    #   原来两边各写一份,主画面那份【少写了状态列】,于是主画面报警表整张废了
    #   (状态列空白/确认无效/无配色/不闪烁/"确认"菜单恒灰)。
    ${HMI_SRC_DIR}/src/alarm/AlarmTablePresenter.cpp
    # ★ 2026-10-25:"报警→联动"这根接线的唯一出处。
    #   抽到共享模块是因为写在 hmi.cpp 里的接线只能被测试【复制一份】跑 ——
    #   测的是副本(hmi.cpp 不在 hmi_core 里)。两边调同一个函数,
    #   测试绿了才说明生产那根线也是通的。
    ${HMI_SRC_DIR}/src/alarm/ActionWiring.cpp
    # ★ G-26(2026-11-02):"这条报警要不要抢停机"的唯一出处。
    #   原来这条判定写在 hmi.cpp 里(而且是无条件抢停机),
    #   而 hmi.cpp 不在 hmi_core 里 ⇒ 没有任何单测能看见它。
    #   抽到共享模块之后,hmi.cpp 与测试调的是【同一个函数】。
    ${HMI_SRC_DIR}/src/alarm/AlarmTriggerPolicy.cpp
    # ★ G-28(2026-11-02):状态迁移表的唯一出处。
    #   那张表原来整张写在 hmi.h / hmi.cpp 里,而它们不在 hmi_core 里
    #   ⇒ 没有任何一条单测能看见它 ⇒ 它一直只是"设计",从来不是"钉子"。
    #   抽到共享模块之后,hmi.cpp 与测试调的是【同一个表】。
    ${HMI_SRC_DIR}/src/state/StateMachinePolicy.cpp
    # ★ E.1c(2026-09-28):5 个工业控件(储罐/管道/阀门/泵/电机)
    #   逐个加:写完一个接线一个,避免文件还不存在就编不过
    ${HMI_SRC_DIR}/src/widgets/TankControl.cpp
    ${HMI_SRC_DIR}/src/widgets/ValveControl.cpp
    ${HMI_SRC_DIR}/src/widgets/PipeControl.cpp
    ${HMI_SRC_DIR}/src/widgets/PumpControl.cpp
    ${HMI_SRC_DIR}/src/widgets/MotorControl.cpp
    # ★ E.1c:转子旋转动画(泵/电机共用,见 SpinAnimator.h 头注释)
    ${HMI_SRC_DIR}/src/widgets/base/SpinAnimator.cpp
    # ★ E.2(2026-09-21):属性面板 PropertySheet + PropertyChangeCommand
    ${HMI_SRC_DIR}/src/editor/PropertySheet.cpp
    ${HMI_SRC_DIR}/src/editor/PropertyChangeCommand.cpp
    # ★ E.4d-follow-8(2026-09-29):多控件几何 Undo
    ${HMI_SRC_DIR}/src/editor/GeometryChangeCommand.cpp
    # ★ E.4c(2026-09-22):QSizeF/QPointF 复合编辑器
    ${HMI_SRC_DIR}/src/editor/SizeEditor.cpp
    ${HMI_SRC_DIR}/src/editor/PositionEditor.cpp
    # ★ E.2 周 11:EditorMainWindow
    ${HMI_SRC_DIR}/src/editor/EditorMainWindow.cpp
    # ★ E.4a:PaletteWidget
    ${HMI_SRC_DIR}/src/editor/PaletteWidget.cpp
    # ★ E.4b:ResizeHandleItem
    ${HMI_SRC_DIR}/src/editor/ResizeHandleItem.cpp
    # ★ E.4d 续:选中态视觉统一
    ${HMI_SRC_DIR}/src/editor/SelectionFrameItem.cpp
    # ★ E.4d 续-3:多选组 handle 容器
    ${HMI_SRC_DIR}/src/editor/GroupHandleItem.cpp
    # ★ E.5(2026-09-29):运行时画布(主画面显示编辑器存的画面)
    ${HMI_SRC_DIR}/src/editor/RuntimeCanvas.cpp
    # ★ E.7(2026-09-30):复制/粘贴/删除的 Undo
    ${HMI_SRC_DIR}/src/editor/ControlListCommand.cpp
    # ★ 崩溃 dump(2026-10-14):此前【零测试覆盖】,pending.txt 静默失效 28 天没人发现。
    #   写 dump 和"崩了有人知道"是两回事,后者一直没被测过。详见 tst_CrashHandler.cpp 头注释。
    ${HMI_SRC_DIR}/src/crash/CrashHandler.cpp
    # ★ 2026-10-20:通讯帧监视的数据层(纯 QtCore,一行界面代码都没有)
    #   【为什么必须进这个列表】tst_CommTraceModel 调的是它的真实实现,
    #   不是副本。漏了它 = 链接期 LNK2019 undefined symbol,
    #   而报错点全在测试文件里,离病根(这一行没加)很远。
    #   同 WriteFailChecker / AlarmSoundPlayer 那两段注释说的同一个坑。
    ${HMI_SRC_DIR}/src/comm/CommTraceModel.cpp
    # ★ G-20(2026-10-30):调试面板请求解析。
    #   【必须进 hmi_core】hmi.cpp 不在里面,所以调试面板那一行的解析
    #   以前只能"抄一份跑"—— 而这份逻辑抄错了就是【广播写】。
    #   现在测试调的是生产用的同一个 parseRequestSpec。
    ${HMI_SRC_DIR}/src/plc/ModbusRequestParser.cpp
    # ★ F 阶段(2026-11-09):联动模板 —— "报警触发了要做什么"的判据。
    #   【必须进 hmi_core】ActionManager.cpp 已经在里面,而它现在调的是
    #   这个模块的 executeStep —— 漏了这一行 = 链接期 LNK2019,
    #   而报错点全在 hmi_core 的其它目标里,离病根(这一行没加)很远。
    ${HMI_SRC_DIR}/src/action/ActionTemplate.cpp
    # ★ 阶段 G(2026-11-13):变量写入闸 —— 所有写通道共用的唯一实现。
    #   漏了它 = ControlBase.cpp 链接不过(它现在调这个)。
    ${HMI_SRC_DIR}/src/plc/VariableWriteRequest.cpp
    # ★ 阶段 G(2026-11-13):API token 表(远程写的钥匙)
    ${HMI_SRC_DIR}/src/auth/ApiTokenStore.cpp
    # ★ 阶段 G(2026-11-13):REST 层。
    #   RestApi 链 VariableManager / AlarmManager / AlarmRecorder / UserManager,
    #   上面那些都已经在 hmi_core 里了。
    ${HMI_SRC_DIR}/src/rest/RestQuery.cpp
    ${HMI_SRC_DIR}/src/rest/TagDto.cpp
    ${HMI_SRC_DIR}/src/rest/AlarmDto.cpp
    ${HMI_SRC_DIR}/src/rest/RestAuth.cpp
    ${HMI_SRC_DIR}/src/rest/RestApi.cpp
    ${HMI_SRC_DIR}/src/rest/RestServer.cpp
    ${HMI_SRC_DIR}/src/rest/OpenApiDoc.cpp
    # ★ 阶段 G(2026-11-13):OPC UA 层。
    #   漏了它们 = tst_OpcUa* 链接不过(LNK2019),
    #   而报错点全在测试文件里,离病根(这三行)很远。
    ${HMI_SRC_DIR}/src/opcua/OpcUaValueMap.cpp
    ${HMI_SRC_DIR}/src/opcua/OpcUaTagBridge.cpp
    ${HMI_SRC_DIR}/src/opcua/OpcUaServer.cpp
)

# ============================================================
# ★★ 2026-10-14:核心源抽成静态库(解决 CI 编不完)
#
# 【问题】上面这 78 个源文件原本被【每一个】测试目标各编一遍。
#   72 个测试 × 78 个源 + AUTOMOC 产物 = 5904 个编译目标。
#   CI(2 核 runner)实测:编到 [4352/5904] = 74% 就撞上 120 分钟超时线,
#   日志末尾 "ninja: build stopped: interrupted by user"。
#   按实测吞吐(0.61 个/秒)推算,编完需 160 分钟 + 开销 ≈ 164 分钟。
#   ★ 注意:【换 Ninja 生成器没能解决这个问题】——
#     换完主程序编译从 4.5 分降到 2.6 分(确实更快),
#     但整体吞吐仍被 2 核 runner 的硬件差距锁死(CI 比本机慢 7 倍)。
#     详见 .github/workflows/build.yml 里那段实测记录。
#
# 【凭什么认为抽库能解决】—— 按【字节】实测(build_ninja,5762 obj / 3834 MB):
#     qcustomplot.cpp        72 份 × 13.5 MB = 973 MB  = 25.2%  ← 3rdparty,最重
#     核心源 moc 产物        72 份 ×  8.4 MB = 606 MB  = 15.6%
#     其余核心源             72 份 ×  ~1 MB = ~1725 MB = 44.3%
#     各测试自己的 tst_*.cpp 各 1 份                  =  1.5%  ← 这不是冗余
#   这三项都是【每份完全一样】的重复编译,静态库化后各只编 1 次。
#
# ★ 这里记一条我今天犯的错(免得下一个人重蹈):
#   我一度用"核心源占编译【次数】的 98.5%"推出"时间能省 98.5%,
#   CI 164 分钟能降到 3 分钟"—— 【那是拿次数当时间】,不成立。
#   次数和耗时权重完全不同(moc 和 qcustomplot 的体积能顶几十个普通源)。
#   要估时间必须按【字节】或【实测时长】,不能按出现次数。
#   上面这张表是按字节量的,可用;按次数算的那句不可用。
# ============================================================
add_library(hmi_core STATIC ${HMI_CORE_SOURCES})
target_compile_options(hmi_core PRIVATE /utf-8)
target_link_libraries(hmi_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets   # ★ B4:UIPermission.cpp 需要 QAbstractButton / QAction
    Qt6::Network   # ★ C.0:Project.cpp 间接 include QTcpSocket(TcpClient.h)
    Qt6::SerialBus  # ★ C.0:PollScheduler.h include QModbusDataUnit(ThresholdAlarmChecker 依赖)
    Qt6::Sql        # ★ D.1(2026-09-18):SQLite 历史库 + HistoryRecorder
    Qt6::PrintSupport  # ★ D.2(2026-09-20):QCustomPlot 需要 QPrinter
    Qt6::HttpServer   # ★ 阶段 G(2026-11-13):REST 层(QHttpServer)
    hmi_opcua         # ★ 阶段 G(2026-11-13):OPC UA 后端
)

function(add_hmi_test test_name)
    # ★ 现在只编这一个测试自己的源,核心源由 hmi_core 提供。
    #   Qt6::Test 仍要单独链(核心源不用它,但测试本身要)。
    add_executable(${test_name}
        ${test_name}.cpp
    )
    target_link_libraries(${test_name} PRIVATE
        hmi_core
        Qt6::Test
    )
    target_compile_options(${test_name} PRIVATE /utf-8)
    add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

# ★ 2026-10-10:把协议下拉框真的渲染出来存 PNG(见 tst_ProtocolComboShot.cpp 头注)
#   不用 add_hmi_test,因为它要额外的 UiTools 和两个路径宏。
add_executable(tst_ProtocolComboShot tst_ProtocolComboShot.cpp)
target_link_libraries(tst_ProtocolComboShot PRIVATE
    hmi_core
    Qt6::Core Qt6::Gui Qt6::Test Qt6::Widgets Qt6::UiTools
)
target_compile_options(tst_ProtocolComboShot PRIVATE /utf-8)
target_compile_definitions(tst_ProtocolComboShot PRIVATE
    HMI_SRC_DIR_STRING="${HMI_SRC_DIR}"
    HMI_SHOT_DIR="${CMAKE_BINARY_DIR}/shots"
)
# 故意【不进】 add_test / ctest:
#   它里面有 QVERIFY,但那一半是 tooltip 显示与否,依赖 QTipLabel 的显示延迟,
#   轮询 1.5 秒还不行就判红 —— 这正是 tst_Trend 那种偶发红的来源,不想再加一条。
#   字体字形那条断言倒是确定性的,可要拆出来单跑,目前不值得。
#   用法:直接跑 build_ninja\tst_ProtocolComboShot.exe,PNG 落在 shots\。

add_hmi_test(tst_Variable)
add_hmi_test(tst_VariableManager)
# ★ 2026-10-16:多 PLC 第一块砖 —— plc_id 存住/读回/老工程不受影响
#   不并进 tst_Serializer:那个是通用序列化测试,这里钉的是
#   "改这行不会弄坏任何一个已有工程",两者失败含义不同,分开好定位。
add_hmi_test(tst_VariablePlcId)
# ★ 2026-10-16:多 PLC 2a —— plcs[] 数组存得住,一台都不能被静默丢掉
add_hmi_test(tst_ProjectMultiPlc)
# ★ 2b(2026-10-19):plcs[] → 运行期真的在线的 N 台 driver
#   与 tst_ProjectMultiPlc 分开:那边钉"存得住",这边钉"建得对"。
#   两边失败含义完全不同 —— 2a 坏了是文件丢数据,2b 坏了是现场连错设备。
add_hmi_test(tst_PlcConnectionManager)
# ★ 2b(2026-10-19):写侧按 plcId 路由。
#   这是整套 2b 里最严重的一条 —— 改之前给 plc2 的变量写的值
#   从 plc1 的 socket 发出去,而且【零日志】。
add_hmi_test(tst_WriteSchedulerMultiPlc)
# ★ 2b(2026-10-19):3 台真 QTcpServer 的端到端。
#   前三个 2b 测试全都把 driver 换成了 mock —— 它们证明"调度器派得对",
#   证明不了"三个指针背后是三条真的连到三台不同机器的 socket"。
#   而"写错设备"这个 bug 恰恰发生在链路层,只有真 socket 才现形。
#   所以三台服务端各自把寄存器空间填成 0x1111/0x2222/0x3333 —— 值本身编码身份。
add_hmi_test(tst_PlcMultiServerE2E)
# ★ 2b(2026-10-19):PLC 配置对话框 —— 改现场设备的配置不再只能手改 JSON。
#   最要紧的两条在文件头:删被引用的 PLC【不许】自动改变量指向,
#   状态列【不许】把"driver 建出来了"说成"在线"。
add_hmi_test(tst_PlcConfigDialog)
# ★ 2026-10-19:变量配置对话框 —— 让变量 plcId 有 UI 入口。
#   最要紧的两条:删被引用的变量【拒删】并逐条列出引用者;
#   以及【画面绑定查不到】这句话必须一直在界面上。
add_hmi_test(tst_VariableConfigDialog)
# ★ 2026-10-16:菜单栏 —— 逐个菜单项验证它连到了【正确的那个槽】
#   本来这段 UI 逻辑写在 hmi.cpp 里,测试链不到主程序(hmi_core 不含 hmi.cpp),
#   只能复制一份跑 —— 那样测的是副本。抽成 MenuBuilder 后两边调同一个函数。
add_hmi_test(tst_MenuBar)
# ★ 2026-10-20:深色主题样式表。
#   【为什么它不能直接用 add_hmi_test】那函数只编 tst_Xxx.cpp 一个源文件,
#   而本测试要验证"qss 真的编进二进制了"—— 资源不进这个目标,
#   :/hmi/theme/... 在测试里就【根本不存在】,于是测试恒红。
#
#   ★★ 这里踩过两次,都记下来:
#     ① 把 hmi.qrc 直接列进 add_executable 的源文件列表 → CMake 【静默忽略】
#        (构建日志一行警告都没有,测试只是"读不到资源"这一条红,
#         看不出是构建系统压根没理它)。qrc 光列出来不会自动编,
#         必须显式 AUTORCC ON。
#     ② 改用 qt_add_resources(... FILES <绝对路径>) → CMake 直接 configure 报错:
#        "was specified with an absolute path and is used in a Qt resource",
#        要么补 QT_RESOURCE_ALIAS,要么继续用 qrc。
#     结论:继续用 qrc。它同时是主程序和本测试的资源清单 ——
#     【只有一份登记】,两处不可能读到不同的东西。
add_executable(tst_Theme tst_Theme.cpp)
set_source_files_properties(${HMI_SRC_DIR}/hmi.qrc PROPERTIES AUTORCC ON)
target_sources(tst_Theme PRIVATE ${HMI_SRC_DIR}/hmi.qrc)
target_link_libraries(tst_Theme PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_Theme PRIVATE /utf-8)
# 徽章字号的真实所在是 hmi.cpp(不是 qss —— inline 样式表会让 qss 失效),
# 要钉住它只能读源码文本,所以要 HMI_SRC_DIR。同 tst_MenuBar 的做法。
target_compile_definitions(tst_Theme PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_Theme COMMAND tst_Theme)
# ★ 2026-10-20:两条路径宏,给 tst_MenuBar 里那条"菜单槽必须在 slots: 段"的用例。
#   它现读 MenuBuilder.cpp(取槽名)和 hmi.h(查访问说明符段)——
#   不抄一份槽名表是关键:抄了就又变成"测副本",生产代码改了测试照样绿。
#   加宏而不是写死相对路径:cwd 由 ctest / 手跑 / CI 三处决定,写死必有一处错。
target_compile_definitions(tst_MenuBar PRIVATE
    HMI_SRC_DIR_STRING="${HMI_SRC_DIR}"
    MENU_SRC_DIR_STRING="${HMI_SRC_DIR}/src"
)
# ★ P1-d(2026-10-20):Modbus 调试行的【形状】。
#   不用 add_hmi_test —— 它要 HMI_SRC_DIR_STRING 读 hmi.ui 和 qss 源码文本。
#   (同 tst_Theme 的理由:hmi_core 不编 hmi.cpp,建不出主窗口那一排控件。)
#   这里【不要】把 hmi.qrc 加进来:本测试读的是磁盘上的文件,
#   不是 :/ 资源。加了反而让人以为测的是二进制里那份。
add_executable(tst_ModbusPanel tst_ModbusPanel.cpp)
target_link_libraries(tst_ModbusPanel PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_ModbusPanel PRIVATE /utf-8)
target_compile_definitions(tst_ModbusPanel PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_ModbusPanel COMMAND tst_ModbusPanel)

# ★ 2026-10-19:派生变量不许进轮询。
#   它 address=0(没有寄存器),而 onTick 原来没有 isDerived 过滤 ——
#   于是去读 plc1 的 0 号寄存器,回包把算出来的值覆盖掉。
add_hmi_test(tst_PollSchedulerDerived)
add_hmi_test(tst_Serializer)
# 阶段 B · B1
add_hmi_test(tst_PasswordHasher)
# 阶段 B · B1.2
add_hmi_test(tst_UserManager)
# 阶段 B · B1.3
add_hmi_test(tst_UserStore)
# 阶段 B · B2.2
add_hmi_test(tst_CurrentUser)
# ★ 2026-10-14:B2.2 InactivityWatcher 此前零覆盖,补上
#   (它被 --soak 改了生命周期,而它是安全特性)
add_hmi_test(tst_InactivityWatcher)
# 阶段 B · B3
add_hmi_test(tst_Permission)
# 阶段 B · B4
add_hmi_test(tst_UIPermission)
# ★ P0(2026-10-20):tst_UIPermission 要读 hmi.cpp / EditorMainWindow.cpp 的源码文本,
#   验"主画面那几个按钮到底绑没绑权限"(hmi_core 不编 hmi.cpp,链不到真实控件,
#   读源码是唯一能钉住"接线"的形状,同 tst_MenuBar / tst_Theme)。
target_compile_definitions(tst_UIPermission PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
# 阶段 B · B5
add_hmi_test(tst_AuditLog)
add_hmi_test(tst_AuditE2E)
# ★ 2026-11-10 (G-30):用户管理对话框 —— 此前【零测试覆盖】。
#   全仓体检(生产 .cpp 有没有在某个 tst_*.cpp 里出现过)发现 86 个生产 .cpp
#   里有 4 个一个测试都没提到过,UserManagementDialog.cpp 就在其中 ——
#   而"能不能禁用用户"这条判据当时正好只活在这个对话框里。
#   本文件验两件事:表填对了 + 判据是从公共层来的(读源码文本钉"接线",
#   同 tst_UIPermission —— 点按钮会弹模态框把测试卡死,所以不点)。
add_hmi_test(tst_UserManagementDialog)
target_compile_definitions(tst_UserManagementDialog PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
# 阶段 C · C.0
add_hmi_test(tst_ProjectSchema)
# 阶段 C · C.1 协议抽象层
add_hmi_test(tst_IPollDriver)
# ★ 2026-10-21:BUGFIX-C1 回归 —— "从站失败之后应用必须还能继续轮询"
#   2026-10-21 查"16.5 小时零轮询流量"查到的根因:协议级失败不发 readFinished,
#   而 PollScheduler 清 inFlight_ 的唯一入口就是 readFinished
#   ⇒ 一次失败,那台 PLC 就再也收不到任何读请求,而且日志里一声不吭。
#   改之前这条路径【一次都没被测过】(它压根不产生可观测信号),
#   现在用自己写的最小从站把它钉成断言。
add_hmi_test(tst_ModbusFailureRecovery)
# ★ 2026-11-11 (G-31-f):它要读仓库里的 scripts/soak_project.json。
#   以前那个路径是"从当前目录往上爬 6 层"猜出来的 —— 而构建目录的层级
#   各处不一样(本地 hmi/tests/build_ninja/ 往上 3 层,CI build-tests/ 往上 1 层)
#   ⇒ 换个层级就"找不到文件"而红,红的原因还跟它声称在测的东西无关。
#   ⇒ 路径由 CMake 钉死(同 tst_PollStatsFormat 的做法)。
target_compile_definitions(tst_ModbusFailureRecovery PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
# ★ 2026-10-21:写响应的 echo 地址必须真的跟请求比对。
#   改之前 ModbusMaster::handleWriteResponse 里那行是
#   `echoAddr != quint16(req->reply ? /*addr 通过 reply 拿*/0 : 0)` ——
#   三元两分支【都是 0】,占位从没填上,于是它判的其实是 "echoAddr != 0"。
#   后果:每一次正常的写都被报成"不一致"(内容是假的,qCDebug 默认还不落盘),
#   而"回包地址恰是 0"这种真的不一致反而一声不吭。
#   ★ 这个测试自己开一个按 Modbus 协议现写的从站(不跟被测代码共享逻辑),
#     回什么地址由用例显式指定 —— 免得变成"自己拿自己当参照"。
add_hmi_test(tst_ModbusEchoAddress)
# ★ 2026-10-26:写【排队】,不再跟读抢那个在途槽。
#   2026-10-26 短跑实测(soaks/sweep_m85)挖出来的:
#     604 次写尝试全部被拒、0 帧到达从站,而 547 次读全部成功;
#     写被拒到读回包到达平均只隔 2.18 ms(94.2% 在 5 ms 内)。
#     而同样配置的另外六轮写一次都没被拒 —— 决定成败的是两个 100ms
#     节拍的【启动相位差】,它一辈子不变 ⇒ 开机掷一次硬币,
#     掷到坏的那一面 24 小时一个字节都写不出去。
#   ★ 危险的地方在于:读照常成功 ⇒ 长跑的活体判据照样绿
#     ⇒ 只有【从站那侧收到的字节】才能抓住它,应用日志和读计数都抓不住。
add_hmi_test(tst_ModbusWriteQueue)
# ★ 2026-10-23:单 in-flight 限流【不得】被当成错误。
#   这条钉的是一个已经造成过 P0 的契约(2026-10-23 修的 G-11):
#   Modbus 协议串行,onTick 一个 tick 连发多帧时第 2 帧起必然撞上限流。
#   限流是【内部调度细节】不是错误 —— 它一旦 emit errorOccurred,
#   在 hmi.cpp 那边就变成「改状态 Failed + 弹模态 QMessageBox」,
#   于是任何【地址不连续】的工程第一次轮询之后永久停摆,而全程零告警。
#   ★ 为什么以前 92 条用例全绿也没抓到:调度器层的回滚是用【假 driver】测的,
#     假 driver 上方没有 hmi.cpp —— 没有任何一条用例穿过 errorOccurred 这根线。
#   不用 add_hmi_test:它要 HMI_SRC_DIR_STRING 读 hmi.cpp 源码文本
#   (UI 层的弹窗守卫没法在进程内断言 —— QMessageBox 是模态阻塞的,
#    弹出来测试自己就卡住了,跟现场同一个坑)。
add_executable(tst_ThrottleNotAnError tst_ThrottleNotAnError.cpp)
target_link_libraries(tst_ThrottleNotAnError PRIVATE
    hmi_core
    Qt6::Test
)
target_compile_options(tst_ThrottleNotAnError PRIVATE /utf-8)
target_compile_definitions(tst_ThrottleNotAnError PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_ThrottleNotAnError COMMAND tst_ThrottleNotAnError)
# ★ 2026-10-21:单实例键可指定 —— "不动上一轮长跑"方案的地基。
#   不用 add_hmi_test:SingleInstance.cpp 不在 hmi_core 里
#   (主工程那边是靠 GLOB 兜底捡进去的,测试工程是显式列表),
#   所以这个目标得自己带一份源文件 —— 跟 tst_Theme 一个路子。
add_executable(tst_SingleInstanceKey
    tst_SingleInstanceKey.cpp
    ${HMI_SRC_DIR}/src/instance/SingleInstance.cpp
)
target_link_libraries(tst_SingleInstanceKey PRIVATE
    hmi_core
    Qt6::Test
)
target_compile_options(tst_SingleInstanceKey PRIVATE /utf-8)
add_test(NAME tst_SingleInstanceKey COMMAND tst_SingleInstanceKey)
# ★ G-25(2026-10-30):单实例消息【只处理一次】。
#   共享内存里的消息以前【读完不记已读】⇒ 主实例每 500ms 把同一条消息
#   重放一遍 ⇒ 窗口每 0.5 秒被抢一次焦点 + 一天 60 万行日志。
#   同样不用 add_hmi_test:SingleInstance.cpp 不在 hmi_core 里。
add_executable(tst_SingleInstanceMessage
    tst_SingleInstanceMessage.cpp
    ${HMI_SRC_DIR}/src/instance/SingleInstance.cpp
)
target_link_libraries(tst_SingleInstanceMessage PRIVATE
    hmi_core
    Qt6::Test
)
target_compile_options(tst_SingleInstanceMessage PRIVATE /utf-8)
add_test(NAME tst_SingleInstanceMessage COMMAND tst_SingleInstanceMessage)
# ★ 2026-10-21:应用数据目录(HMI_DATA_DIR 覆盖)
#   长跑实例要与"已经在跑的实例"各写各的 —— 日志 / history.db / 审计日志 /
#   崩溃标记,任意一个共用都会互相写坏。
#   只测 util::appDataDir() 是弱测试:真正的风险是"某个调用方忘了跟着走",
#   那种漏网的调用方在【没设覆盖】时完全看不出来。
#   所以这条测试逐个点名 users.json / 审计日志 / 崩溃 dump / history.db / 日志目录。
add_hmi_test(tst_Paths)
# ★ 2026-10-21:轮询统计行的【两方契约】。
#   2026-10-21 实测:长跑的启动自检等满 120 秒一条统计行都没匹配上,
#   判成"没资格跑" —— 而那 120 秒里程序一直在正常轮询(成功 271 次、失败 0 次)。
#   根因:程序打的 "发出= 271"(QDebug 在相邻两项之间插了空格)与判据要的
#   "发出=271"对不上,而失配的表现是【判不出】,不是【判错】,最难发现。
#   ★ 这个测试把 scripts/long_run.ps1 里的 $rePollStats 【原样读出来】,
#     再去匹配程序【真的打出来的那一行】—— 一边改了另一边没改,这里立刻红。
#   单独钉程序那一侧没用:两边照样能各改各的、一起漂走。
#   (同 tst_MenuBar / tst_Theme 的理由:要路径宏读磁盘上的文件。)
add_executable(tst_PollStatsFormat tst_PollStatsFormat.cpp)
target_link_libraries(tst_PollStatsFormat PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_PollStatsFormat PRIVATE /utf-8)
target_compile_definitions(tst_PollStatsFormat PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_PollStatsFormat COMMAND tst_PollStatsFormat)
# ★ 2026-10-27:写侧统计行的【两方契约】。
#   SOAK-W(写侧闸)量的是程序自己报出来的写侧统计行 ——
#   读侧活着不代表写能落地:BUGFIX-E1 修之前是"读 547 次全成功、
#   写 604 次全被拒、0 帧到达从站",而当时的活体判据(SOAK-6)【只看读】。
#
#   ★ 这条比轮询统计那条【更要紧】,因为写侧统计有 17 个字段:
#     判据会把它们【分开算】(恒等式①用已发出/成功/失败/在途写,
#     恒等式②用排队/排队发出/排队作废/在队)——
#     取错一格 ⇒ 恒等式必然残差 ⇒ 判据【看着绿、其实在量错东西】。
#     而"看着绿"比"判红"危险得多。
#   ★ 所以这个测试除了"能不能匹配上",还要钉"取出来的数【逐个】对不对得上"。
#   ★ 方法同 tst_PollStatsFormat:把 scripts/long_run.ps1 里的 $reWriteStats
#     【原样读出来】,两边【物理上】就是同一份,漂不了。
add_executable(tst_WriteStatsFormat tst_WriteStatsFormat.cpp)
target_link_libraries(tst_WriteStatsFormat PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_WriteStatsFormat PRIVATE /utf-8)
target_compile_definitions(tst_WriteStatsFormat PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_WriteStatsFormat COMMAND tst_WriteStatsFormat)
# ★ 2026-10-25:报警联动的【写通路】端到端。
#   24 小时长跑实测(soaks/20261021_164804)挖出来的:
#     工程里配的"温度高 → 速度写 0"(也就是"停机")【24 小时一次都没执行过】。
#     根因:write_value 的类型跟变量声明类型对不上 → setValue 返 Rejected
#     → 不 markDirty → WriteScheduler 看不到它 → 从站 FC6/FC16 计数 = 0。
#   而"界面正常、报警正常响、审计正常记'已执行'"—— 从站那边一个字节没收到。
#
#   ★ 不用 add_hmi_test:它有一条用例要读 hmi.cpp 源码文本
#     (确认 hmi.cpp 真的调了共享接线函数),所以要 HMI_SRC_DIR_STRING。
#     同 tst_Theme / tst_ModbusPanel 的理由。
#   ★ 行为部分调的是【共享函数】qwhmi::alarm::bindActionToAlarms,
#     不是自己 connect 一份 —— 抄一份就是"测副本"(BUGFIX-C3 的形状)。
add_executable(tst_ActionWrite tst_ActionWrite.cpp)
target_link_libraries(tst_ActionWrite PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_ActionWrite PRIVATE /utf-8)
target_compile_definitions(tst_ActionWrite PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_ActionWrite COMMAND tst_ActionWrite)
# ★ G-26(2026-11-02):"这条报警要不要把机器打成 Fault"的判据。
#   Bug 现象:任何等级的报警都抢停机 —— 一条 Info 报警也能让整台机器停。
#   为什么它能活到今天:hmi.cpp 不在 hmi_core 里 ⇒ 没有任何单测能链接到主窗口。
#   现在判据在共享模块 qwhmi::alarm::shouldTripMachine 里,hmi.cpp 与测试同调一份。
#
#   ★ 不用 add_hmi_test:它有一条用例要读 hmi.cpp 源码文本
#     (确认 hmi.cpp 真的按等级过滤,而不是又变成无条件 tryTransition),
#     所以要 HMI_SRC_DIR_STRING。同 tst_Theme / tst_ModbusPanel / tst_ActionWrite 的理由。
add_executable(tst_AlarmTriggerPolicy tst_AlarmTriggerPolicy.cpp)
target_link_libraries(tst_AlarmTriggerPolicy PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_AlarmTriggerPolicy PRIVATE /utf-8)
target_compile_definitions(tst_AlarmTriggerPolicy PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_AlarmTriggerPolicy COMMAND tst_AlarmTriggerPolicy)
# ★ 2026-11-02:"当前支持的功能"对话框不许说假话。
#   那个对话框原来硬编码在 hmi.cpp 里,说了三句假话(多 PLC 那三句),
#   而 hmi.cpp 不在 hmi_core 里 ⇒ 没有一条测试能看见它。
#   ★ 不用 add_hmi_test:它有一条用例要读 hmi.cpp 源码文本,所以要 HMI_SRC_DIR_STRING。
add_executable(tst_CapabilityReport tst_CapabilityReport.cpp)
target_link_libraries(tst_CapabilityReport PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_CapabilityReport PRIVATE /utf-8)
target_compile_definitions(tst_CapabilityReport PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_CapabilityReport COMMAND tst_CapabilityReport)
# ★ 2026-11-02(G-28):业务状态机的判据不许变。
#   那张迁移表原来写在 hmi.h / hmi.cpp 里,没人能测 ⇒ G-26 就是在它旁边出的事。
#   现在 4 状态 × 6 触发源 = 24 种组合被整张钉死。
#   ★ 不用 add_hmi_test:它有一条用例要读 hmi.cpp / hmi.h 源码文本,所以要 HMI_SRC_DIR_STRING。
add_executable(tst_StateMachinePolicy tst_StateMachinePolicy.cpp)
target_link_libraries(tst_StateMachinePolicy PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_StateMachinePolicy PRIVATE /utf-8)
target_compile_definitions(tst_StateMachinePolicy PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_StateMachinePolicy COMMAND tst_StateMachinePolicy)
# ★ 2026-10-21:PowerShell 脚本里的【格式化占位符漏替换】静态检查。
#   这不是 C++ 测试,是一条跑脚本的 ctest 目标 —— 因为它要检的东西
#   本来就不在 C++ 里(在 .ps1 里)。
#   2026-10-21 实测踩到三处,全在 scripts/long_run.ps1 的 Get-LivenessVerdict:
#     · "★ 成功读 +{0} 次"          压根没写 -f
#     · "★ 发出 +{0} 次" + "在途变量 = {1}" -f …   ← -f 的优先级比 + 高,
#       于是只有最后一段被格式化,前面两段的 {0}/{1} 原样留着。
#   后果【不报错】:判据状态判对了,但给人看的那句话里的数字全缺。
#   而且后两处走的正是"真出问题时才走的那一支" —— 平时跑得再顺也发现不了。
#   ⇒ 静态扫一遍(几秒),比在报告里读到一个空数字便宜得多。
add_test(NAME tst_PsFormatLeak
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File ${HMI_SRC_DIR}/../scripts/check_ps_format_leak.ps1)
# ★ 2026-11-10 (G-29):判据的判据 —— 证明 check_ps_format_leak.ps1
#   扫的是【仓库的代码】,不是整个工作区。
#   2026-11-10 实测:那条判据把 .gitignore 掉的 .scratch/ 也扫了进去,
#   于是一条 ctest 的结论取决于本地垃圾 ⇒ 本地红、CI 绿,两边对不上。
#   这条测试在临时目录里造一个【假仓库】,把六种现场各造一遍:
#     正片有漏替换(红) / 正片干净(绿) / 被忽略的目录里有坏脚本(绿)
#     / 新写的未跟踪脚本有漏替换(红) / 根目录的 build.ps1 有漏替换(红)
#     / build 目录里的脚本(绿)
#   ★ 六种现场各自复位 —— 不复位的话,前一个场景留下的坏文件
#     会让后一个场景"红"的原因不对(2026-11-10 第一次写就踩了这个)。
add_test(NAME tst_PsFormatLeakScope
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File ${HMI_SRC_DIR}/../scripts/test_ps_format_leak_scope.ps1)
# ★ 2026-10-21:长跑看门狗(self_test)。
#   上一轮 24 小时验收批在 00:40 死了,58 个采样点之后没人知道,
#   README 还"跑批中"挂了两天 —— 那条记录自己写下的结论是
#   "跑批是 session-only,崩了无人发现"。
#   这一轮把 harness 改成了 detached 进程,还剩最后一层:
#   harness 中途死了要等到第二天才有人知道。
#   看门狗补的就是这一层,而且它盯的不只是"进程还在不在":
#   上一轮真正的死法是【进程活着但一次都没跟 PLC 说过话】,
#   光看进程存活抓不到它 —— 所以看门狗盯的是"成功读次数还在不在涨"。
#   它的自测造假现场,验的是"该报的报、不该报的不报":
#   健康/harness 死/verdict 停更/被测退/从站死/业务不涨/没统计行/
#   跑完了不报/状态异常/刚启动不误报/旧格式/连日志都没有。
add_test(NAME tst_SoakWatchdog
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File ${HMI_SRC_DIR}/../scripts/watch_soak.ps1 -SelfTest)
# ★ 2026-10-24:sync_vcxproj.py 的 Q_OBJECT 自动判据 + 负向对照
#   这不是 C++ 测试,是两条跑脚本的 ctest 目标 —— 因为它要检的东西
#   本来就不在 C++ 里(在 scripts/sync_vcxproj.py 里)。
#
#   【为什么必须有】
#     G-12 查出:Paths.cpp / Paths.h / IPlcDriverProvider.h 三个新文件
#     三个星期没进 hmi.vcxproj,MSBuild 链接期 LNK2001 × 5。
#     之所以没人发现,是因为 CMake 有 GLOB 兜底(CI 只跑 CMake),
#     而 sync_vcxproj.py 以前【判断不了 Q_OBJECT】,每次 dry-run 都刷
#     "可能缺 QtMoc,请 Wqian 手动确认" + 21 条噪声。
#     噪声的害处不是烦,是让人习惯性跳过这一段 —— 真缺的时候也跟着被跳过。
#     现在判据自动了(2026-10-24),那就得【被守】。
#
#   【这两条各守什么】
#     tst_QObjectDetection — 正向:判据在真仓库上是否正确
#       (探针覆盖假阳性/假阴性两个方向 + 全仓 vcxproj↔filters 对齐)
#     tst_QObjectNegCtl   — 反向:把守卫拆掉,断言测试【变红】
#       ★ 绿的测试不一定是有效的测试 ★
#         判据和仓库"同时错"的时候,正向测试也是绿的。
#         必须让它咬自己一次:拆守卫 → 期望红 → 装回去 → 期望绿。
if(Python3_Interpreter_FOUND)
    add_test(NAME tst_QObjectDetection
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_qobject_detection.py)
    add_test(NAME tst_QObjectNegCtl
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/negctl_qobject.py)
    # ★ 2026-11-11 (G-31-c):.ps1 的落盘形态判据。
    #   本仓库的硬规矩是"含中文的 .ps1 必须是 UTF-8+BOM+CRLF",
    #   而这条规矩【从来没有被任何东西执行过】——
    #   2026-11-11 实测:hmi/installer/package.ps1 是全仓唯一一个 LF 的 .ps1,
    #   没有一条判据会红。
    #   判据查的是【git 索引里的 blob】+【.gitattributes 的属性】,
    #   不是工作区文件 ⇒ 本地和 CI 必然一致。
    add_test(NAME tst_Ps1Encoding
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_ps1_encoding.py)
    # ★ 2026-11-11 (G-31-e):负向对照的【登记状态】判据。
    #   14 个 negctl_*.py 里只有 1 个登记进了 ctest ⇒ 其余 13 条
    #   在流水线上一次都没跑过,而文件躺在 scripts/ 里看着像"有保障"。
    #   ⇒ 这条判据要求:每个 negctl_*.py 要么登记进 ctest,
    #     要么在文件头写明"为什么只能手动跑"——不许【既不跑也不说】。
    add_test(NAME tst_NegctlRegistry
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_negctl_registry.py)
    # ★ 2026-11-11 (G-31-e):ctest 目标的运行环境判据。
    #   查【配置后的真实结果】(构建目录里的 CTestTestfile.cmake),
    #   不只查源 —— 源里写了循环,不代表每个目标都赶上了(循环在末尾)。
    add_test(NAME tst_CtestEnv
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_ctest_env.py
                --source ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt
                --generated ${CMAKE_CURRENT_BINARY_DIR}/CTestTestfile.cmake)
    # ★ 2026-11-12:vcxproj【写回路径】判据进 ctest。
    #   本项目被 vcxproj 写坏过两次,两次都是"脚本报告成功、文件其实坏了":
    #     ① fix_filters_entries.py 的 return 0 排在 write_filters() 前面
    #        ⇒ 打印"已补 2 条"、退出码 0,文件一个字节没动;
    #     ② sync_vcxproj.py 用 ElementTree 写回 ⇒ BOM 没了、CRLF 变 LF、
    #        整个文件重排(395 增 403 删),还把 <Project> 写成 <ns0:Project>
    #        并丢掉全部 68 条 XML 注释。
    #   这条判据逐条对着真实文件断言:写回必须是【纯增行、零删行】。
    #   ★ 它在 TEMP 的副本上跑,绝不碰真的 hmi.vcxproj ⇒ 可以进流水线 ★
    add_test(NAME tst_VcxprojWriteback
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_vcxproj_writeback.py)
    # ★ 2026-11-16 (阶段 G·G1):入库的 OPC UA 第三方件判据。
    #   阶段 G·G1 把 open62541 + mbedTLS 【vendor 进仓库】——
    #   于是仓库里躺着两份【别人家的】源码,而它们"坏掉"的现场极难查:
    #     · open62541 官方合并版是按 POSIX 编的(头文件第 50 行
    #       UA_ARCHITECTURE_POSIX ⇒ include <pthread.h> ⇒ MSVC 编不过);
    #       入库这份必须是打了 Windows 补丁的那一份(哈希为准)。
    #     · mbedTLS 的 PSA/TLS/Net 必须关掉(开着会引出强制依赖),
    #       而"关的那几项"必须是【那一份】配置。
    #     · ★ 最阴的一条:open62541 与 mbedTLS 必须用【同一个】
    #       MBEDTLS_USER_CONFIG_FILE ⇒ 不一致则结构体布局不同 ⇒
    #       【编译期完全无感、运行时炸】。
    #       而"两边一致"靠的是主工程与测试工程【共用同一份】cmake/OpcUa.cmake。
    #   这条判据纯静态(不编译、不起服务器),几毫秒跑完 ⇒ 可以进流水线。
    add_test(NAME tst_OpcUaVendor
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_opcua_vendor.py)
    # ★ 2026-11-17 (G-42):【独立裁判】的登记状态判据。
    #   阶段 G 收口后补了两个独立裁判(asyncua 打真程序 / openapi-spec-validator
    #   核对文档)—— 它们抓到过两个真 bug(G-39 / G-41)。
    #   ★ 但【抓得到】不等于【一直在跑】 ★
    #     它们要第三方包,CI 的"构建期零网络、零 Python"里本来没有它们的位置
    #     ⇒ 于是它们只存在于文档里 ⇒ 谁想得起就手动跑一次 ⇒ 会腐烂。
    #   ⇒ G-42 补了 scripts/run_independent_judges.ps1(一条命令跑完两个)
    #     并把它接进了 .github/workflows/build.yml。
    #   ★ 这条判据守的是"接进 CI"这句【承诺】别烂掉:
    #     裁判被 runner 调用了吗?runner 还在 workflow 里吗?
    #     workflow 还区分红(退出码 1 = 缺陷)与黄(2 = 环境没准备好)吗?
    #     新写的裁判忘了登记,有没有东西拦?
    #   纯静态(不装包、不起服务器),几毫秒跑完 ⇒ 可以进流水线。
    add_test(NAME tst_JudgeRegistry
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/check_judge_registry.py)
    # ★ 2026-11-17 (G-42):上面那条判据的【负向对照】。
    #   它把"独立裁判的登记状态"这条判据拆掉(拿一份【临时副本】当仓库),
    #   断言判据变红 —— 五组变异:去掉 runner 对一个裁判的引用 /
    #   去掉 workflow 对 runner 的引用 / 去掉 # JUDGE-CI 声明 /
    #   新加一个没写声明的裁判状脚本 / 去掉本判据自己的 ctest 登记。
    #   ★ 与别的 negctl 不同:它【不改工作区】(改的是临时副本)⇒ 可以进流水线。
    add_test(NAME tst_JudgeRegistryNegCtl
        COMMAND ${Python3_EXECUTABLE} ${HMI_SRC_DIR}/../scripts/negctl_judge_registry.py)
else()
    # 找不到 Python 就把这些【标掉】,而不是让 ctest 报失败 ——
    # 判据检查是守门,不是被测对象;守门缺席不该让整条流水线红。
    message(WARNING
        "没找到 Python3 解释器 —— tst_QObjectDetection / tst_QObjectNegCtl "
        "/ tst_Ps1Encoding / tst_NegctlRegistry / tst_CtestEnv "
        "/ tst_VcxprojWriteback / tst_OpcUaVendor / tst_JudgeRegistry "
        "/ tst_JudgeRegistryNegCtl "
        "被禁用(它们守的是 sync_vcxproj.py 的 Q_OBJECT 判据、"
        ".ps1 的落盘形态、负向对照的登记状态、ctest 目标的运行环境、"
        "vcxproj 写回路径、入库的 OPC UA 第三方件、"
        "独立裁判的登记状态、那条判据自己的负向对照)")
    add_test(NAME tst_QObjectDetection
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_QObjectDetection PROPERTIES DISABLED TRUE)
    add_test(NAME tst_QObjectNegCtl
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_QObjectNegCtl PROPERTIES DISABLED TRUE)
    add_test(NAME tst_Ps1Encoding
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_Ps1Encoding PROPERTIES DISABLED TRUE)
    add_test(NAME tst_NegctlRegistry
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_NegctlRegistry PROPERTIES DISABLED TRUE)
    add_test(NAME tst_CtestEnv
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_CtestEnv PROPERTIES DISABLED TRUE)
    # ★ 2026-11-16:这两条也是 Python 判据 ⇒ 同样要有"缺席"的占位。
    #   (原先只补了前五条,tst_VcxprojWriteback 漏了 ⇒ 没 Python 的机器上
    #    这个目标【根本不存在】而不是"被标掉"—— 两种情况的区别是
    #    前者让 ctest -N 的目标数对不上。)
    add_test(NAME tst_VcxprojWriteback
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_VcxprojWriteback PROPERTIES DISABLED TRUE)
    add_test(NAME tst_OpcUaVendor
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_OpcUaVendor PROPERTIES DISABLED TRUE)
    # ★ 2026-11-17 (G-42):同样要有"缺席"的占位(理由见上面 tst_VcxprojWriteback
    #   那段:【缺席】和【被标掉】不是一回事 —— 前者会让 ctest -N 的目标数对不上)。
    add_test(NAME tst_JudgeRegistry
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_JudgeRegistry PROPERTIES DISABLED TRUE)
    add_test(NAME tst_JudgeRegistryNegCtl
        COMMAND ${CMAKE_COMMAND} -E echo "SKIPPED: 没有 Python3 解释器")
    set_tests_properties(tst_JudgeRegistryNegCtl PROPERTIES DISABLED TRUE)
endif()
# ★ 2026-10-10:TcpClient 重连退避状态机(改善清单 #2/#10)
#   TcpClient 从阶段 1 就是核心类,但此前【一个测试都没有】。
add_hmi_test(tst_TcpClient)
# ★ 2026-10-14:ModbusMaster 帧组装基线(改善清单 #13)
#   ModbusMaster 从阶段 2 就是核心类,此前 69 个测试目标里【零个】
#   断言过它组出来的任何一个字节 —— 而清单把 #13 标成"零行为变化"。
#   没有这层钉子,"零行为变化"只是一句没人验证过的话。
add_hmi_test(tst_ModbusFrame)
# ★ 2026-10-16:日志分类的【可关闭性】(改善清单 #23)
#   把 54 处裸 qDebug 归进 8 个 QLoggingCategory 之后,只靠"编译绿+测试绿"
#   证明不了任何事 —— 类别写错名字编译就挂,写对了也可能因为 handler 没认出来
#   而什么也不做,且【没有任何报错】。这个测试钉住"按类别能关掉"这个唯一收益。
add_hmi_test(tst_LoggingCategory)
# ★ 2026-10-30:G-19 —— 日志目录打不开 ⇒ 每条日志都重试一次打开
#   (stderr 刷爆 + CPU 白烧 + 日志静默全丢)。
#   不用 add_hmi_test:它要自己带 TIMEOUT ——
#   万一哪天 handler 又被改成会卡住的形态,没有超时上限的话
#   ctest 会一直挂着,CI 上要等全局超时(120 分钟)才知道出了事。
#   60 秒足够区分"卡住"和"正常跑完"(本文件正常跑完 < 1 秒)。
add_executable(tst_LoggingFileUnavailable tst_LoggingFileUnavailable.cpp)
target_link_libraries(tst_LoggingFileUnavailable PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_LoggingFileUnavailable PRIVATE /utf-8)
add_test(NAME tst_LoggingFileUnavailable COMMAND tst_LoggingFileUnavailable)
set_tests_properties(tst_LoggingFileUnavailable PROPERTIES TIMEOUT 60)
# ★ 2026-10-30:Qt 消息处理器的【重入语义】基线。
#   G-19 那条"死锁"结论就是被这个探针推翻的 ——
#   Qt 6.8.3 不会重入自定义 handler(handler 内部再打一条日志,
#   Qt 会把它交给【默认 handler】)。
#   ★ 所以它必须留成【断言】,而不是一次性探针:
#     哪天 Qt 升级改了这条语义,这里会先红,提醒我们重新审视
#     Logging.cpp 里那把非递归 QMutex 和"重入保护"的定位,
#     而不是等到现场发现程序不动了。
add_executable(tst_QtReentryProbe tst_QtReentryProbe.cpp)
target_link_libraries(tst_QtReentryProbe PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_QtReentryProbe PRIVATE /utf-8)
add_test(NAME tst_QtReentryProbe COMMAND tst_QtReentryProbe)
# 阶段 C · C.4 协议选择 UX 锁(教训 1.5)
add_hmi_test(tst_ProtocolSwitch)
# ★ 2026-10-10:协议可用性(UI 置灰 S7/EIP 的查表)
add_hmi_test(tst_ProtocolAvailability)
# ★ 2026-10-10:协议下拉框置灰的【控件级】验证(逻辑对 ≠ 控件对)
add_hmi_test(tst_ProtocolComboGrey)
# 阶段 D · D.1 SQLite 历史库
add_hmi_test(tst_HistoryRecorder)
# 阶段 D · D.3 报警持久化
add_hmi_test(tst_AlarmRecorder)
# ★ F2(2026-09-30):报警抑制(滞回 + 状态机)
#   【为什么单独建】ThresholdAlarmChecker 是"报警该不该触发"的决策点,
#   全仓没有任何测试碰过它 —— minDurationMs 防抖从来没被一条用例守过。
add_hmi_test(tst_ThresholdAlarmChecker)
# ★ F2-c(2026-09-30):报警屏蔽(shelve)—— 必须可查、可撤销、可见
add_hmi_test(tst_AlarmShelve)
# ★ F5(2026-10-08):报警声音 —— 等级区分 / 确认即静音 / 静默时段
#   【这组测试测的是决策,不是耳朵】"响不响"能断言,声音有没有真的出来测不了。
#   绿灯之后仍然必须人耳验一次 —— 见 tst_AlarmSound.cpp 顶部。
add_hmi_test(tst_AlarmSound)
# ★ F4(2026-10-08):报警历史查询视图 —— 时间/等级过滤
#   【测的是"查得准",不是"画得出来"】界面能显示是一回事,
#   显示的是不是用户要的那几条是另一回事 —— 后者才是"能查事故"和"有个表格"的区别。
add_hmi_test(tst_AlarmHistoryView)
# ★ F4-a(2026-10-08):报警配置对话框
add_hmi_test(tst_AlarmConfigDialog)
# 阶段 D · D.4 CSV 导出
add_hmi_test(tst_CsvExporter)
# 阶段 D · D.6 派生表达式解析
add_hmi_test(tst_ExpressionParser)
# ★ G-24(2026-10-30):表达式解析安全闸 —— 深度/长度/节点数 + 非有限值
#   【为什么单独一个文件】体检 P1-6 和 P2-1 讲的是同一件事:
#   "一行人给的文本能把进程打爆 / 能算出没人拦的数"。
#   钉住它的用例必须和"正常表达式怎么算"分开写 ——
#   混在一起,后加的用例会稀释前一条的失败信号。
add_hmi_test(tst_ExpressionParserLimits)
# 阶段 D · D.7 标签导入(CSV-based,零三方依赖)
add_hmi_test(tst_TagImporter)
# 阶段 E · E.1a 第 1 个控件 LabelControl(测试需要 QApplication + offscreen)
add_hmi_test(tst_LabelControl)
add_hmi_test(tst_NumberDisplay)
add_hmi_test(tst_TextDisplay)
add_hmi_test(tst_BarControl)
add_hmi_test(tst_GaugeControl)
add_hmi_test(tst_LedControl)
add_hmi_test(tst_ImageControl)
add_hmi_test(tst_RectangleControl)
add_hmi_test(tst_LineControl)
add_hmi_test(tst_GroupControl)
add_hmi_test(tst_ButtonControl)
add_hmi_test(tst_ToggleControl)
add_hmi_test(tst_SliderControl)
add_hmi_test(tst_InputEditControl)
add_hmi_test(tst_TrendControl)
add_hmi_test(tst_TableControl)
add_hmi_test(tst_AlarmListControl)
# ★ 2026-10-14:报警行配色的唯一权威。纯函数测试,跑得极快,可以写密。
add_hmi_test(tst_AlarmRowPalette)
# ★ 2026-10-24:报警【行】的呈现(行怎么造/怎么改状态/怎么上色/留多少行)。
#   【为什么必须有】主画面 hmi.cpp 的报警表 2026-10-14 之后【整张是废的】:
#   状态列从来没被创建过 → 状态列空白 / 确认无效 / 无配色 / 不闪烁 /
#   "确认"菜单项恒灰。而当时 68 个测试全绿 —— 因为主画面那套【零测试覆盖】。
#   现在"行怎么造出来"本身成了可测的纯逻辑,两套 UI 共用。
add_hmi_test(tst_AlarmTablePresenter)
# ★ E.1c(2026-09-28):UI → PLC 反向写通道(ControlBase::writeToPlc)
#   修复前 ToggleControl 点一下只翻本地值,全仓库无人接 toggled 信号,
#   17 个控件全是只读显示器。详见 tst_ControlBaseWrite.cpp 头注释。
add_hmi_test(tst_ControlBaseWrite)
# ★ E.1c(2026-09-28):QColor 属性存读回归(alpha 通道静默丢失 + 非法值画没)
add_hmi_test(tst_ControlBaseColorJson)
# ★ E.1c(2026-09-28):5 个工业控件(补齐 E 阶段 22 控件的最后 5 个)
add_hmi_test(tst_TankControl)
add_hmi_test(tst_ValveControl)
add_hmi_test(tst_PipeControl)
add_hmi_test(tst_PumpControl)
add_hmi_test(tst_MotorControl)
add_hmi_test(tst_SpinAnimator)
# 阶段 E · E.2 属性面板 PropertySheet
add_hmi_test(tst_PropertySheet)
# 阶段 E · E.2 周 11 EditorMainWindow
add_hmi_test(tst_EditorMainWindow)
# ★ E.5(2026-09-29):运行时画布 —— 编辑器存的画面能不能在主画面显示、变量绑不绑得上。
#   重点测两件以前【零覆盖】的事:JSON 字符串 → Variable* 绑定,以及绑不上时能被看见。
add_hmi_test(tst_RuntimeCanvas)
# ★ G-20(2026-10-30):调试面板那一行的解析 —— 从站号 0 = 广播写。
#   纯逻辑,无界面,QTEST_GUILESS_MAIN 就够。
add_hmi_test(tst_ModbusRequestParser)
# ★ G-21 / G-22(2026-10-30):"写被拒"必须被看见 ——
#   ① 运行时画面上没接线的控件,点一下绝不能本地翻(画面直接骗人);
#   ② 编辑器里的本地预览必须保留(否则把一个静默失败换成另一个);
#   ③ writeRejected 信号在基类上,四个控件都发得出;
#   ④ RuntimeCanvas 是生产环境里唯一接这个信号的地方 —— 它必须让操作员看得见。
add_hmi_test(tst_ControlWriteRejection)
# ★ G-23(2026-10-30):派生变量 ——
#   ① 存得住:expression 必须进 JSON(不存的话,存盘再打开它就变成
#      一个 address=0 的普通变量,去读 plc1 的 0 号寄存器);
#   ② 算得出:源变量一变,派生量必须自己跟着变(以前一行 connect 都没有);
#   ③ 派生量不许冒充寄存器:外部写一律拒收(否则 WriteScheduler 会
#      把它发到 plc1 的 0 号寄存器 —— 那是真的现场寄存器)。
add_hmi_test(tst_DerivedVariable)
# ★ E.7(2026-09-30):复制 / 粘贴 / 删除 + 它们的 Undo(原为零覆盖)。
#   重点是"删→撤→删→撤"连环 —— 命令存 JSON 快照,撤销造的是新对象,
#   旧指针当场失效,残留一处在第二轮就会出事。
add_hmi_test(tst_ControlClipboard)
# ★ E.4d-follow-8(2026-09-29):对齐/等尺寸的 Undo(9 个动作,原为零覆盖)
add_hmi_test(tst_GeometryUndo)
# ★ E.4d-follow-9(2026-09-29):选中框【真的画出来了吗】—— 渲染到 QImage 数像素,
#   补上 tst_EditorMainWindow 那 4 个只断言几何、不看画面的用例的盲区
add_hmi_test(tst_SelectionFrameRender)
# ★ E.4d-follow-10(2026-09-29):旋转 —— 先量出真正坏的是哪几件事,
#   再决定改什么(QGraphicsItem 本来就有 rotation 属性,见文件头注释)
add_hmi_test(tst_Rotation)
# 阶段 E · E.4a 控件调色板 PaletteWidget
add_hmi_test(tst_PaletteWidget)
# 阶段 E · E.4b 8 handle 缩放 ResizeHandleItem
add_hmi_test(tst_ResizeHandle)
# handle 视觉对齐调试
add_hmi_test(tst_HandleVisualAlignment)
# 阶段 D · D.2 历史曲线控件(QCustomPlot)
add_hmi_test(tst_Trend)
# 调试 QGraphicsObject Q_PROPERTY 行为
add_hmi_test(tst_GraphicsObjectProperty)
# 端到端 AlarmList 缩小失效调试
add_hmi_test(tst_AlarmListShrinkE2E)
# ★ E.8(2026-09-30):控件自定义底图 —— 22 个控件手绘太丑,用户要能换自己的图。
#   底图下沉到 ControlBase,图走下层(矢量层的液位/动画/状态色仍在上层),
#   相对路径按工程目录解析,加载失败回退手绘矢量而不是画灰底。
add_hmi_test(tst_ControlBackgroundImage)
# ★ F3(2026-09-30):手工改 JSON 加变量 —— 加载诊断能力。
#   F3 卖点是"加新变量 = 改 JSON 一行",实测发现报错不含变量名/字段、
#   未知字段静默丢弃、失败留半个工程三件事。见 tst_JsonLoadDiagnostics.cpp 头注释。
add_hmi_test(tst_JsonLoadDiagnostics)

# ★ 覆盖体检(2026-11-02)补的缺口:util/ValueCoercion 此前【零专属测试】。
#   它是 G-15(联动 24h 一次都没写出去)的根因修复,只被 tst_ActionWrite 的
#   两条端到端用例间接覆盖 —— 一旦碰撞 bug 复发,通用规则矩阵没钉住。
#   逐条钉:已对类型原样返回 / Int→UInt16 必须适配(非误判) / LongLong→UInt16 /
#   Double→Float / 负数·溢出·字符串非法 → 非法。详见 tst_ValueCoercion.cpp 头注释。
add_hmi_test(tst_ValueCoercion)

# ★ F 阶段(2026-11-09):联动模板 —— 一条报警可以配【多步】、多种动作类型。
#   修的是 F 阶段最后一件事:原来一条报警只能配一个"写变量"动作
#   (addMapping 是覆盖),配第二个时第一个被【悄悄顶掉】。
#   ★ 不用 add_hmi_test:它有一条用例要读 Project.cpp 源码文本
#     (确认工程文件真的读 action_templates),所以要 HMI_SRC_DIR_STRING。
#     同 tst_Theme / tst_ModbusPanel / tst_ActionWrite 的理由。
add_executable(tst_ActionTemplate tst_ActionTemplate.cpp)
target_link_libraries(tst_ActionTemplate PRIVATE hmi_core Qt6::Test)
target_compile_options(tst_ActionTemplate PRIVATE /utf-8)
target_compile_definitions(tst_ActionTemplate PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")
add_test(NAME tst_ActionTemplate COMMAND tst_ActionTemplate)

# ★ 崩溃 dump 消费端(2026-10-14)。修的是"pending.txt 写了 28 天没人读"那条:
#   dumpDirectory() 依赖调用方先设好 org/app,而 main() 当时把元数据排在
#   install()/hasPendingDump()【后面】,于是写和读落在两个不同目录。
add_hmi_test(tst_CrashHandler)

# ★ 2026-10-20:通讯帧监视器(调试区第三页「通讯监视」)
#   两个测试分家:
#     tst_CommTraceModel —— 数据层(行淘汰/暂停/清空/统计算术)。
#       纯 QtCore,所以用 QTEST_GUILESS_MAIN,没有显示设备也能跑。
#     tst_CommTracePanel —— 页面形状(表格钉死 160/底下一行 40/
#       高度不写死在 .ui/信号接上了没)。
#       读 .ui 和 hmi.cpp 的【文本】,同 tst_ModbusPanel 的老问题:
#       hmi_core 不编 hmi.cpp,建不出主窗口那一排控件;
#       而 .ui 写错属性是静默的,读文本能把"写了但写歪了"变成"查得到"。
add_hmi_test(tst_CommTraceModel)
add_hmi_test(tst_CommTracePanel)
target_compile_definitions(tst_CommTracePanel PRIVATE HMI_SRC_DIR_STRING="${HMI_SRC_DIR}")

option(HMI_ENABLE_COVERAGE "Enable coverage build" OFF)

# ★★★ 阶段 G(2026-11-13):REST 层的判据 ★★★
#
# 【为什么这九个文件要分开】
#   REST 这一层从下到上有五层,每一层坏掉的现场表现【完全不同】:
#     TokenStore 坏 ⇒ token 找不到 ⇒ 全站 401
#     RestAuth  坏 ⇒ 401/403 判错 ⇒ 能写的人被拒,或不该能写的放行
#     RestQuery 坏 ⇒ 时间/等级/区域过滤错 ⇒ 报警查出来的不是要的
#     Dto       坏 ⇒ 字段缺失 ⇒ 客户端解析不到它要的东西
#     RestApi   坏 ⇒ 业务判断错 ⇒ 写越权/写只读点位的闸门失效
#     RestServer坏 ⇒ 路由/状态码/Content-Type 错 ⇒ 请求根本调不通
#   混在一个文件里,红的时候不知道是哪一层 ⇒ 现场排查成本极高。
#   而且——★ 写通道的闸门只有一个实现(qwhmi::plc::writeVariable),
#     ControlBase 和 REST 都调它。所以闸门本身要有独立的判据文件。
#
# 【为什么不用 add_hmi_test 的地方】
#   这九个都不读磁盘上的源码文本 ⇒ 直接 add_hmi_test 即可。
add_hmi_test(tst_VariableWriteRequest)   # 写闸门(所有写通道共用的唯一实现)
add_hmi_test(tst_RestQuery)              # 查询参数解析
add_hmi_test(tst_TagDto)                 # 点位 JSON
add_hmi_test(tst_AlarmDto)               # 报警 JSON(活动/历史两套字段)
add_hmi_test(tst_ApiTokenStore)          # token 表(哈希/吊销/过期/存盘)
add_hmi_test(tst_RestAuth)               # 鉴权(8 种拒绝原因 + 401/403 分界)
add_hmi_test(tst_RestApi)                # 业务层(健康/列表/写/token 全流程)
add_hmi_test(tst_RestServer)             # 端到端(真 socket:路由/状态码/Content-Type)
add_hmi_test(tst_OpenApiDoc)             # OpenAPI 文档(★ 跟真实路由逐条比对)

# ============================================================================
# ★★★ 阶段 G · G1:OPC UA 的判据 ★★★
# ============================================================================
#
# 【为什么分三个文件,而不是一个大文件】
#   OPC UA 这一层从下到上有三层,坏掉的现场表现【完全不同】:
#     类型映射坏 ⇒ 值悄悄变了(UInt16 回绕成 65535 —— 最危险的一种)
#     语义层坏 ⇒ 写闸失效(只读点位能被写 / 超范围能写进去)
#     服务器坏 ⇒ 客户端连不上 / 浏览不到 / 读不到
#   混在一起的话,红的时候分不清是哪一层 —— 而这三层的排查成本差着十倍。
#
# 【tst_OpcUaServer 为什么最要紧】
#   阶段 G 的两条验收标准("UaExpert 能浏览所有 Tag"、
#   "OPC UA 写一个 Tag,HMI UI 立即更新")只能靠【真客户端 + 真服务器】验。
#   前两个文件全绿也证明不了"网络上这一路通" ——
#   那种故障的现场表现是:语义全对,客户端就是连不上。
#   ★ 它起一个真的 OPC UA 服务器(随机端口) + 一个真的 open62541 客户端,
#     客户端跑在【另一个线程】(open62541 客户端的同步调用会阻塞在
#     自己的事件循环里等回包,而服务器只在主线程被 iterate ⇒ 同线程必死锁)。
add_hmi_test(tst_OpcUaValueMap)    # 类型映射(纯函数)
add_hmi_test(tst_OpcUaTagBridge)   # 点位桥(读写语义,不起服务器)
add_hmi_test(tst_OpcUaServer)      # 端到端(真客户端连真服务器)

# ============================================================================
# ★★★ 每个 ctest 目标的运行环境 —— 必须放在【本文件的最后】★★★
# ============================================================================
#
#  ① QT_QPA_PLATFORM=offscreen
#     --------------------------------------------------------------
#     以前 45 个测试各写一行 qputenv("QT_QPA_PLATFORM","offscreen"),
#     全都写在 initTestCase()/init() 里 —— 而那两处是 QTest::qExec
#     内部调的,也就是在 QApplication 构造【之后】⇒ 那 45 行【全是无效的】。
#     实测(2026-11-11):tst_BarControl(第 19 行就写着那行)在
#     QT_QPA_PLATFORM=bogusplatform 下【挂死 20 秒】(QPA 插件加载失败后
#     弹对话框等输入),offscreen 下才 EXIT=0 —— 证明那行什么也没做。
#
#     ⇒ 真正的开关在 CMake 的 ENVIRONMENT 属性上(进程起之前就有)。
#       本地不再依赖 build_tests.ps1 第 56 行那次 qputenv,
#       CI 也不再依赖 build.yml 里那个 env: —— 两边走同一条路。
#     ★ 这不是"给测试加限制",是【把测试的环境固定下来】:
#       以前本地(忘了跑 build_tests.ps1)跑的是"带真窗口的 windows 平台",
#       CI 跑的是 offscreen —— 同一份代码,两条渲染路径。
#
#  ② TIMEOUT 600
#     --------------------------------------------------------------
#     ctest 默认【不限时】。一个挂死的测试(比如 QPA 平台不对 ⇒ 弹框等输入)
#     会一路吃到 GitHub Actions 的 timeout-minutes: 120,
#     整条流水线被掐成 `cancelled` —— 而 `cancelled` 和"测试超时"
#     在界面上几乎长得一样,排查成本极高。
#     ⇒ 给挂死设一个上限,让它变成【一条红色的失败】,而不是掐掉整条流水线。
#     (tst_LoggingFileUnavailable 自己设了 60 秒 —— 日志文件打不开那个现场
#      本来就该快点红,不动它。)
#
#  ③ QT_ASSUME_STDERR_HAS_CONSOLE=1(2026-11-16 · G-39 收尾时发现)
#     --------------------------------------------------------------
#     ★ 为什么:在本机上 `ctest --output-on-failure` 对 Qt Test 目标
#       【看不到任何失败细节】—— 只印一行 "***Failed",一行原因都没有。
#     实测(2026-11-16):
#       直接跑 tst_TagDto.exe            ⇒ 控制台【一个字都没有】
#       cmd 重定向到文件                 ⇒ 文件【0 字节】
#       ctest --output-on-failure        ⇒ 失败时也只有 "***Failed"
#       加 QT_ASSUME_STDERR_HAS_CONSOLE=1 ⇒ 同样的重定向拿到 1195 字节
#                                        (完整的 PASS/FAIL/QDEBUG 逐行)
#     根因:Qt 6 在 Windows 上把 QtTest 的日志写到 stdout 时,要先确认
#       "stdout/stderr 是真控制台";被重定向到管道/文件时它改走
#       OutputDebugString ⇒ 【输出全部丢失】。
#       而 ctest 抓输出抓的就是管道 ⇒ 失败细节天然看不见。
#     ⇒ 这个变量就是告诉 Qt"别怀疑,按有控制台处理"。
#     ★ 为什么不是"把日志改成写文件":QtTest 的默认目的地是 stdout,
#       改目的地要改每个测试的代码(130 处)⇒ 而根因是一个环境变量。
#     ★ Linux(CI)上这个变量【没有作用】⇒ 只修 Windows 本地,不影响 CI。
#     ★ 落盘形态:CMake 的 ENVIRONMENT 属性里用 ";" 分隔多个变量。
#
#  ★★ 为什么必须放在【本文件最后】★★
#     属性是在【配置时】写进生成文件的;这个循环遍历的是
#     "到目前为止已经登记的目标"。循环后面再写 add_test,
#     那个目标就【没赶上】⇒ 生成文件里它没有 ENVIRONMENT。
#     (2026-11-11 就是这么差点漏的:循环当时写在文件倒数第三节,
#      后面还有三个 add_hmi_test。)
#     ⇒ ctest 目标 tst_CtestEnv 会查【生成出来的】CTestTestfile.cmake,
#       专门盯这件事:漏一个就红。
# ============================================================================
get_property(HMI_ALL_TESTS DIRECTORY PROPERTY TESTS)
foreach(HMI_T ${HMI_ALL_TESTS})
    if(HMI_T STREQUAL "tst_LoggingFileUnavailable")
        # 这条自己设了 60 秒超时(日志目录打不开那个现场本来就该快点红)——不动它
        set_tests_properties(${HMI_T} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_ASSUME_STDERR_HAS_CONSOLE=1")
    else()
        set_tests_properties(${HMI_T} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_ASSUME_STDERR_HAS_CONSOLE=1"
            TIMEOUT 600)
    endif()
endforeach()
list(LENGTH HMI_ALL_TESTS HMI_TEST_COUNT)
message(STATUS "G-31-e:已给 ${HMI_TEST_COUNT} 个 ctest 目标钉死 QT_QPA_PLATFORM=offscreen + QT_ASSUME_STDERR_HAS_CONSOLE=1 + TIMEOUT 600")

# CppMicroServicesDemo —— CppMicroServices 学习示范项目

一个对照源码自学 [CppMicroServices](https://github.com/CppMicroServices/CppMicroServices)（C++ 的 OSGi 式动态服务框架）的最小示范项目。

**核心看点：运行时热插拔与动态模块语义** —— 进程不退出，用命令行动态安装、启动、停止、卸载插件（Bundle），并亲眼看到服务随之出现、切换、消失。

- 框架版本：**v3.8.13**（release tag，源码内置于 `thirdparty/CppMicroServices`）
- 平台：Windows + Visual Studio 2022 + CMake（C++17）
- 全部注释与输出为中文

---

## 1. 这个项目能学到什么

| # | 插件（Bundle） | 演示的框架能力 | 关键 API | 源码 |
|---|---------------|---------------|----------|------|
| ① | GreeterProvider | **服务注册** + 服务属性 | `BundleContext::RegisterService<T>`、`ServiceProperties` | `bundles/GreeterProvider/Activator.cpp` |
| ② | GreeterProviderV2 | **热升级**：版本并存 + ranking 切换 | `Constants::SERVICE_RANKING` | `bundles/GreeterProviderV2/Activator.cpp` |
| ③ | GreeterClient | **服务查找 / LDAP 过滤 / ServiceTracker** | `GetServiceReference<T>`、`GetServiceReferences<T>(filter)`、`ServiceTracker<T>` | `bundles/GreeterClient/` |
| ④ | EventSpy | **事件监听**（三类事件） | `AddBundleListener`、`AddServiceListener`、`AddFrameworkListener` | `bundles/EventSpy/Activator.cpp` |
| ⑤ | ResourceDemo | **Bundle 内嵌资源** | `Bundle::GetResource`、`BundleResourceStream` | `bundles/ResourceDemo/Activator.cpp` |
| ⑥ | ConfiguredGreeter | **配置管理**（CM） | `cm::ManagedService::Updated`、`cm::ConfigurationAdmin::GetConfiguration` | `bundles/ConfiguredGreeter/Activator.cpp` |
| ⑦ | DSGreeter | **声明式服务**（DS/SCR） | manifest 的 `"scr"` 声明、SCRCodeGen 胶水代码 | `bundles/DSGreeter/` |
| ⑧ | ExtraCommands | **白板模式**：命令也是服务，跨 DLL 热插拔命令 | `ICommand` 接口 + `command.name` 属性 + LDAP 点名 | `bundles/ExtraCommands/`、`host/CommandCenter.cpp` |
| ⑨ | XLogService + xlog | **自定义 LogService**（spdlog 替代框架自带实现） | `logservice::LogService` 接口实现、服务路由 | `bundles/XLogService/`、`xlog/` |
| — | host | **框架生命周期 + 动态模块语义** | `FrameworkFactory::NewFramework`、`InstallBundles`、`Start/Stop/Uninstall` | `host/main.cpp` |

此外还有两条"隐藏"知识点：

- **Bundle 生命周期状态机**：`list` 命令展示的 INSTALLED → RESOLVED → STARTING → ACTIVE → STOPPING → UNINSTALLED，以及每次迁移触发的 `BundleActivator::Start/Stop` 回调时机。
- **框架自身日志可见**：框架内核会把内部日志路由给注册表里的 LogService 服务。本项目用自研的 **xlog**（spdlog 封装，见第 5.5 节）实现了该接口（`XLogService` 插件），框架/compendium 的一举一动全部汇入统一日志文件——这是对照源码学习时最重要的"X 光机"。

## 2. 目录结构

> 本项目**自包含、可整体打包分享**：框架源码与编译产物内置于 `thirdparty/`，
> 全项目无绝对路径，解压后零参数即可构建运行。

```
CppMicroServicesDemo/
├── CMakeLists.txt            # 顶层工程；含 add_demo_bundle() 构建辅助函数
├── common/                   # 共享接口：IGreeter.h（服务）、ICommand.h（白板命令）
├── host/                     # 交互式宿主（本身不是 Bundle，持有 Framework）
│   └── Platform*.cpp         # 平台实现按规范§14 拆分（CMake 选择编译）
├── bundles/
│   ├── GreeterProvider/      # plugins/     —— 启动时自动安装+启动
│   ├── GreeterClient/        # plugins/
│   ├── EventSpy/             # plugins/
│   ├── ResourceDemo/         # plugins/
│   ├── GreeterProviderV2/    # available/   —— "待安装区"，运行中手动 install
│   ├── ConfiguredGreeter/    # available/
│   ├── DSGreeter/            # available/
│   ├── ExtraCommands/        # available/   —— 白板模式：热插进 DLL 即新增 echo/greetall 命令
│   ├── XLogService/          # plugins/     —— xlog 版 LogService（替代框架自带日志实现）
│   └── NoPropsGreeter/       # available/   —— 回归测试专用（无属性服务）
├── xlog/                     # 统一日志库（spdlog 封装 DLL，host 与 XLogService 共用）
├── tools/scripts/            # 场景脚本（stdin 驱动 host）+ run_all.sh 回归（规范§16 目录约定）
├── docs/                     # 文档（原理图解、C++ 规范）
├── thirdparty/CppMicroServices/  # 框架源码（v3.8.13）+ build/ + install/（已编译 Debug）
└── build/                    # 本项目构建产物（不提交 git）
```

> **为什么分 `plugins/` 和 `available/` 两个目录？**
> `plugins/` 里的 DLL 在 host 启动时被自动安装并启动，构成"基线环境"；
> `available/` 里的（V2、可配置版、DS 版、命令插件）是专门留给热插拔实验的"演员"——
> 如果它们也被自动装载，实验的前提就不成立了。

> **命令中心（白板模式）**：host 不认识任何具体命令。所有命令——包括内建的
> `list`/`greet`/`install`——都是服务注册表里的 `ICommand` 服务
> （带 `command.name`/`command.usage` 属性）。`help` 是动态枚举注册表生成的，
> 所以 `install ExtraCommands.dll` 之后帮助里立刻多两条命令。

## 3. 构建

### 3.1 构建框架本体（一次性）

```bash
cd thirdparty/CppMicroServices
git fetch --depth 1 origin tag v3.8.13 && git checkout v3.8.13
git submodule update --init third_party/boost/nowide   # 顶层 CMake 无条件引用它

cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="<本项目根>/thirdparty/CppMicroServices/install" ^
  -DBUILD_SHARED_LIBS=ON -DUS_ENABLE_THREADING_SUPPORT=ON
cmake --build build --config Debug --target INSTALL
```

框架自身就是 VS2022 解决方案（`build/CppMicroServices.sln`），可直接打开单步。

### 3.2 构建示范项目

```bash
# 框架已内置，零参数即可配置（也可用 -DCMAKE_PREFIX_PATH 覆盖）
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
```

产物在 `build/bin/Debug/`：`host.exe` + 框架 DLL（构建时自动拷贝）+ `plugins/` + `available/`。
生成的是 VS2022 解决方案 `demo/build/CmsDemo.sln`，可在 VS 里打开开发调试。

## 4. 快速上手

```bash
cd build/bin/Debug
./host.exe
```

启动时会看到：框架启动 → 装载 compendium 运行时 Bundle（`configuration_admin`、`declarative_services`、`log_service`）→ 自动安装并启动 `plugins/` 下的 4 个演示插件，每个都打印 INSTALLED→ACTIVE 状态迁移。

**命令参考**（随时输入 `help`）：

| 命令                                   | 作用                                      |
| ------------------------------------ | --------------------------------------- |
| `list`                               | 列出所有 Bundle：ID、符号名、**生命周期状态**、文件位置      |
| `services`                           | 列出服务注册表：接口、service.id、ranking、来源 Bundle |
| `greet <名字>`                         | 调用当前最优（ranking 最高）的 IGreeter 实现         |
| `install <文件名>`                      | 安装并启动插件（自动在 plugins/、available/ 下找）     |
| `start / stop / uninstall <id\|符号名>` | 生命周期操作（**推荐用符号名**，ID 会随插件增删漂移）          |
| `config set <键> <值>`                 | 通过 ConfigurationAdmin 推送配置（运行时生效）       |
| `quit`                               | 停止框架并退出（观察所有 Bundle 的 Stop 回调）          |

## 5. 热插拔实验（场景脚本可直接重放）

每个实验对应 `tools/scripts/` 下的一个脚本，可以`./host.exe < tools/scripts/scenario_a.txt` 重放，
也可以照着脚本手动敲。脚本里每行一条命令。

### 场景 A：服务的出现与消失（`scenario_a.txt`）

```
greet 世界                        → [greet] 你好，世界！（来自 GreeterProvider V1）
stop GreeterProvider        → Activator::Stop 日志 + [事件] 停止中/已停止 + [GreeterClient] 服务下线
greet 世界                        → 未找到问候服务（IGreeter）——优雅降级
start GreeterProvider       → Activator::Start + 服务上线
greet 世界                        → 问候恢复
uninstall GreeterProvider   → 服务再次消失
install GreeterProvider.dll       → 一条命令看全 INSTALLED→RESOLVED→STARTING→ACTIVE
greet 世界                        → 问候再次恢复
```

**看点**：消费方（GreeterClient 的 ServiceTracker）不需要任何轮询，
服务上下线时回调自动触发；`greet` 对"服务不存在"做了降级处理——这就是动态模块语义。

### 场景 B：热升级（`scenario_b.txt`）⭐ 核心演示

```
greet 世界                        → V1 问候
install GreeterProviderV2.dll     → 运行中装入 V2（version=2, ranking=10）
greet 世界                        → 自动切换为 V2 问候（进程没有重启！）
uninstall GreeterProvider   → 卸掉 V1
greet 世界                        → 仍是 V2
uninstall GreeterProviderV2 / install GreeterProvider.dll → 回到 V1
```

**看点**：两个版本的实现**并存**在服务注册表里，消费方按 `service.ranking`
自动选择最优者。装上 V2 的瞬间，全进程的服务消费者一起"升级"。
这就是 OSGi 式热升级的标准姿势：**版本并存 + 优先级切换**，而不是替换文件。

### 场景 C：替换 DLL 文件的"原始 update"——⚠ Windows 上不可行（概念演示）

经典的热更新步骤是：`stop` → `uninstall` → 用新编译的 DLL 覆盖原文件 → `install` → `start`。

**请知悉：这条路在 Windows 上走不通。** CppMicroServices 从不调用
`SharedLibrary::Unload()`（即不 `FreeLibrary`），启动过的 Bundle 其 DLL
一直被进程占用到退出，文件无法覆盖（框架 3.8 也没有 OSGi 的 `Bundle::Update()` API）。
Linux 下 `.so` 文件可以"先替换、新进程生效"，该步骤在 Linux 上可行。

**Windows 上的生产做法就是场景 B**：新旧版本是不同的文件、不同的 Bundle，
靠 ranking 切换，旧版下线即完成升级。

### 场景 D：配置热更新（`scenario_d.txt`）

```
greet 世界                        → V1 问候
install ConfiguredGreeter.dll     → 装上"可配置问候"（ranking=5）
greet 世界                        → [可配置] 你好，世界！（默认配置）
config set greeting 晚上好         → ConfigurationAdmin 推送 → ManagedService::Updated 回调
greet 世界                        → [可配置] 晚上好，世界！
```

**看点**：配置由 CM（ConfigurationAdmin）异步推送——注意日志里 `Updated`
发生在 **CM 线程池的线程**上（所以组件内部状态要加锁，见源码注释）。
改配置不需要重启、重装、重新编译。

### 附加：事件风暴（`scenario_events.txt`）与声明式服务（`scenario_ds.txt`）

- `scenario_events.txt`：对一个 Bundle 做 stop/start/uninstall/install，
  观察 EventSpy 打印的完整事件序列（`停止中→已停止→服务注销中→已卸载→已安装→已解析→启动中→已启动→服务已注册`）——
  这是理解框架内部行为最好的"慢动作回放"。
- `scenario_ds.txt`：装入 DSGreeter 后观察：
  - SCR（`declarative_services` Bundle）解析 manifest 里的 `"scr"` 声明，**组件注册的是 ServiceFactory**（服务列表里接口显示 `org.cppmicroservices.factory,demo::IGreeter`），**第一次被使用时才真正实例化**（延迟激活）；
  - `stop DSGreeter` 后组件被 SCR 销毁、服务消失——全程没有 Activator 代码。
- `scenario_commands.txt`：白板模式——运行中 `install ExtraCommands.dll`，
  `help` 立刻多出 `echo`/`greetall` 两条命令（host 未重新编译、未重启）；
  `uninstall` 后命令立即消失。host 的命令中心只认 `ICommand` 服务接口。

### 一键回归

```bash
bash tools/scripts/run_all.sh     # 10 项断言（含日志文件内容），输出 PASS/FAIL 汇总
```

## 5.5 日志系统 xlog（spdlog 封装）

`xlog/` 是项目统一日志库，满足 `../docs/日志系统要求.txt` 全部 14 条。
产物：`build/bin/Debug/logs/cmsdemo.<主机名>.log`，一行一条，例如：

```
12 2026-12-02 16:21:54.898850 debug 44352 main CommandCenter.cpp:44 installing bundle file=...
│  └ 微秒时间戳（2）            │    │     └ 文件:行号（4，无全路径）
└ 全局递增序号（14）             │    └ 线程名（3，未命名则显示 tid）
                               └ 级别
```

需求对照：

| 需求 | 实现 |
|---|---|
| 1 文件名带主机名/归档带日期时间/定期清理/不压缩 | `xlog::Init`：当前名恒定 `app.host.log`；跨天归档 `app.host.pid.YYYYMMDD-HHMMSS.log`；启动清理超龄归档 |
| 2 微秒时间戳 | 调用线程上 `system_clock` 取微秒，手工格式化 |
| 3 线程 id/名 | `xlog::SetCurrentThreadName`（同时写 OS 线程名，VS 线程窗口可见） |
| 4 文件名:行号 | 宏捕获 `__FILE__`（取 basename）`+ __LINE__`，调用方无感 |
| 5 格式唯一 | 无任何样式配置；整行在 `xlog::Write` 一处拼好 |
| 6 流式接口 | `XLOG_INFO << "a=" << 1;`（LogLine RAII，析构落盘） |
| 7 动态级别 | host 命令 `loglevel debug/info/warn/error/off`，立即生效 |
| 8 异步高性能 | spdlog async_logger（队列 8192 + 独立写盘线程）；字段在调用线程预格式化 |
| 9 一行一条 | 见上 |
| 10 空格分隔无括号 | 见上 |
| 11 单一文件 | host 与框架/compendium 日志（经 XLogService 路由）进同一文件 |
| 12 骚接口 | `xlog::Hex(buf,len)`、`XLOG_EVERY(n,级别)`、`XLOG_CHANGE(cond)`、`XLOG_TIME_TAKE` |
| 13 日志只写英文 | 约定：日志走 xlog（英文），中文控制台交互走 std::cout（不进文件） |
| 14 全局序号 | `Write` 内原子自增，调用点顺序即序号顺序 |

动手：`logdemo` 命令现场演示全部接口；`loglevel error` 后跑 `logdemo` 再 `loglevel debug` 重跑，对比文件验证动态级别。

> **LogService 的替换原理**：框架内核用 ServiceTracker 盯着注册表里的
> `logservice::LogService` 服务——`XLogService` 插件（plugins/，自动装载）注册了
> xlog 实现后，SCR/CM 的调试日志自动改道。原 compendium 的 `log_service`
> （LogServiceImpl）不再装载。

## 6. 实现过程中的关键知识点（踩坑记录）

这些是本 demo 开发中实际踩到的坑，比文档更"活"：

1. **Bundle 符号名不能含点**：`CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR` 会把
   `US_BUNDLE_NAME` 拼进 C 函数名，所以符号名必须是合法 C 标识符
   （本项目用 `GreeterProvider` 风格，与框架自带的 `log_service` 一致）。
2. **`service.ranking` 必须是 int**：写成字符串会导致按 ranking 选服务失效。
3. **空 `Any` 不能调 `ToString()`**：服务没有某属性时 `GetProperty` 返回空 Any，
   直接 `ToString()` 抛异常（本项目的 `services` 命令曾因此崩溃，修复见 `PropToString`）。
4. **CM 接口在 `cppmicroservices::service::cm` 命名空间**（3.8 现状），
   CMake 侧用 `find_package(CppMicroServices COMPONENTS Framework usAsyncWorkService ConfigurationAdmin ServiceComponent)` 引入。
5. **DS 组件需要胶水代码**：没有 Activator 的 Bundle 靠 `SCRCodeGen`
   （构建时从 manifest.json 生成）反射实例化组件，见 `bundles/DSGreeter/CMakeLists.txt`。
6. **`InstallBundles` 只安装不启动**：安装（INSTALLED）与激活（ACTIVE）是两个独立阶段，
   host 的 `install` 命令是"安装 + 启动"两步，日志里能清楚看到两段迁移。
7. **监听器只能看到注册之后的事件**：EventSpy 看不到它自己启动前的事件。

## 7. 调试指引：单步进入框架源码

本机框架是 **Debug** 构建，DLL 内嵌的 pdb 路径指向
`thirdparty/CppMicroServices/build/bin/Debug/`，源码就在 `thirdparty/CppMicroServices/`：

1. VS2022 打开 `demo/build/CmsDemo.sln`；
2. 把 **host** 设为启动项目，在 `host/main.cpp` 的 `ctx.InstallBundles(path)` 上按 F9 下断点；
3. F5 启动，命中断点后按 **F11** 即可进入 `framework/src/bundle/BundleContext.cpp` 内部实现。
   （亦可直接打开 `thirdparty/CppMicroServices/build/CppMicroServices.sln` 浏览框架工程。）

推荐阅读顺序（框架公开头文件，`thirdparty/CppMicroServices/install/include/cppmicroservices3/cppmicroservices/`）：
`Bundle.h`（状态机）→ `BundleContext.h`（一切操作入口）→ `BundleActivator.h` →
`ServiceTracker.h` → `Constants.h`（标准服务属性名）→ `FrameworkFactory.h`。

## 8. 框架其余能力速查

| 能力                               | 在哪演示                                                         |
| -------------------------------- | ------------------------------------------------------------ |
| 动态安装/启动/停止/卸载（热插拔）               | host 命令 + 场景 A                                               |
| Bundle 状态机、Activator 回调          | `list` + 场景 A/events                                         |
| 服务注册/查找/属性/LDAP 过滤               | GreeterProvider / GreeterClient                              |
| ServiceTracker（服务追踪）             | GreeterClient                                                |
| 热升级（版本并存 + ranking）              | 场景 B                                                         |
| Bundle/Service/Framework 事件      | EventSpy                                                     |
| Bundle 内嵌资源                      | ResourceDemo                                                 |
| Configuration Admin（配置热更新）       | ConfiguredGreeter + 场景 D                                     |
| Declarative Services（声明式组件、延迟激活） | DSGreeter                                                    |
| LogService（框架日志）                 | host 启动时的 `log_service` + `NewFramework(config, &std::cout)` |

未纳入演示的次要能力（可自行探索）：`ServiceFactory`/`PrototypeServiceFactory`（服务工厂作用域）、
`ServiceObjects`、`BundleTracker`、`BundleFindHook` 等钩子、静态 Bundle（`BUILD_SHARED_LIBS=OFF`）。

## 9. 与 docs/C++规范.md 的对齐情况

本项目按 `docs/C++规范.md` 做了如下对齐（也是阅读源码时可以关注的设计点）：

| 规范条目 | 本项目的落实 |
|---|---|
| §2 命名空间 | 全部代码在 `demo`/`xlog` 命名空间内；不使用 `using namespace`（框架类型一律 `cppmicroservices::` 显式限定）；常量集中为 `constexpr`（如 `kCommandNameProp`） |
| §4 命名 | 类大驼峰、函数大驼峰、变量小驼峰、成员 `m_` 前缀；枚举值 `k` 前缀（`xlog::Level::kDebug` 等） |
| §14 跨平台拆文件 | Windows 专属代码集中在 `host/PlatformWindows.cpp` 与 `xlog/PlatformWindows.cpp`，其余源码零 `#ifdef`、零 `windows.h`；新增平台只需加实现文件 + CMake 一条 `elseif` |
| §16 目录组织 | 源码（host/bundles/xlog/common）、工具脚本（tools/scripts）、文档（docs）、第三方（thirdparty）、构建产物（build，不入库）分目录 |
| §6 值/对象语义 | `xlog::LogLine` 移动专属（禁拷贝）；服务对象一律 `std::shared_ptr` |
| §1 隐藏类 | 各 `.cpp` 内部辅助类/函数全部放匿名命名空间（Commands.cpp、EventSpy 等） |
| §12 回调纪律 | CM 回调线程与调用线程不同——ConfiguredGreeter 用 mutex 保护（源码注释标明） |
| §3 最小暴露 | `ICommand`/`IGreeter` 只有一个纯虚方法；host 只暴露 `RegisterBuiltinCommands` 等少数函数 |
| §19 日志 | xlog 完整实现全部 14 条（见 5.5 节对照表） |

## 10. 工业篇：车载 SOA 中间件（方案 B）

在 API 教学篇之上叠加的工业仿真：**模拟"软件定义汽车"的中央网关 + 分布式 ECU 架构**——
这正是 CppMicroServices 在商业世界的真实用法（车载/医疗设备）。

### 架构

```
┌─ 中央网关（CentralGateway，plugins/ 基线）──────────────────────────┐
│  聚合仪表盘 dashboard（消费方：查注册表 + 优雅降级）                   │
│  节点管理：ServiceTracker 感知车速 ECU 上下线                         │
│  车辆命令：dashboard / speed / lock / unlock / temp（白板模式注册）    │
└──────────────▲───────────────────────────────────────▲─────────────┘
               │ 服务调用（接口在 common/IVehicleServices.h）
┌──────────────┴───────┐   ┌──────────────┐   ┌──────────────────────┐
│ VehicleSpeedEcu      │   │ DoorLockEcu  │   │ ClimateEcu / V2      │
│ 车速 ECU（底盘域）     │   │ 门锁 ECU     │   │ 空调 ECU（座舱域）     │
│ IVehicleSpeedService │   │ IDoorLockSvc │   │ IClimateService      │
│ plugins/ 上电即在      │   │ plugins/     │   │ available/ OTA 升级目标 │
└──────────────────────┘   └──────────────┘   └──────────────────────┘
               │
┌──────────────┴─────────────────────────┐
│ OtaUpdater（OTA 服务，available/）       │ ota climate 命令 = 云端下发新固件
│ DsHealthMonitor（健康监测，DS 声明式）   │ 无 Activator，SCR 自动注册健康报告服务
└────────────────────────────────────────┘
```

### 三个工业场景（tools/scripts/ 可重放）

| 场景 | 脚本 | 演示的工程价值 |
|---|---|---|
| **故障降级** | `scenario_vehicle.txt` | `uninstall DoorLockEcu` 模拟 ECU 掉线：dashboard 显示"离线（降级运行）"，车辆继续行驶而非整车瘫痪；装回即恢复。DS 健康报告实时反映 |
| **OTA 在线升级** | `scenario_vehicle_ota.txt` | `install OtaUpdater.dll`（OTA 服务本身也是模块）→ `ota climate`：行驶中（进程不退出）刷入 ClimateEcuV2 新固件，ranking=10 自动接管服务，车辆零停机 |
| **云端配置下发** | `scenario_vehicle_config.txt` | `config set demo.climate target_temp 20`：CM 推送配置到空调 ECU 的 ManagedService，对应车联网的远程配置 |

### 工程能力对照（为什么这不止是玩具）

- **服务即整车网络节点**：ECU 上下线 = 服务注册/注销，节点管理 = ServiceTracker——SOA 架构的完整映射
- **OTA = 热插拔的工业形态**：版本并存（V1/V2 同接口共存）+ ranking 接管，是真实 OTA 的核心机制
- **配置下发 = CM**：云端配置经 ConfigurationAdmin 异步推送到 ECU，回调在 CM 线程（实现已按规范§12 加锁）
- **域控属性**：服务带 `domain` 属性（chassis/body/cockpit），可按 LDAP 过滤做区域管理
- **现场日志**：所有 ECU 事件写入 xlog（主机名文件名/微秒/线程名/序号）——满足 docs/日志系统要求.txt 全部 14 条
- **命令扩展零侵入**：车辆命令经白板模式注册，host 对"车载"领域一无所知

## 11. 常见疑问 Q&A（概念速查）

学习过程中自然产生的疑问与结论，每条一两句话，细节见对应章节。

### Bundle 与服务

- **Q: Service 和 Bundle 是什么关系？**
  A: Bundle 是部署/生命周期单元（DLL），Service 是功能/调用单元（对象）；Bundle 通过注册表发布 Service，消费方只认接口不知道 Bundle。Bundle:Service = 1:N。
- **Q: 一个 Bundle 能注册几个服务？**
  A: 任意多个；一次注册可挂多个接口（一条记录）；同一接口也能多次注册（各自独立 service.id）。
- **Q: 能只下线 Bundle 的某一个服务吗？**
  A: 能，`ServiceRegistration::Unregister()`——粒度是"单次注册"。但只有持有该句柄的一方（通常就是注册者自己）能调；host 拿不到别人的句柄。
- **Q: Bundle 能装别的 Bundle、调别的 Bundle 的服务吗？**
  A: 能，这正是网状架构：每个 Bundle 的 BundleContext 与 host 的 API 完全相同（参见 OtaUpdater 装 ClimateEcuV2）。

### 服务调用

- **Q: 服务方法运行在谁的线程？**
  A: **调用方的线程**——GetService 返回的是对象本体的 shared_ptr，调用就是普通虚函数调用，框架不做线程切换（CM/DS 的异步通知除外，它们自带线程池）。
- **Q: 只能被动接受 ranking 最高的服务吗？**
  A: 不是。`GetServiceReferences<T>()` 拿全部自己挑；LDAP 过滤可精确点名（如 `"(version=1)"`）；Tracker 也可带过滤器。ranking 只决定"不表态时的默认选择"。
- **Q: RegisterService 时框架做了什么？**
  A: 模板把接口名打包成 InterfaceMap → 合并自动属性（objectclass/service.id/service.scope）→ 写入四张表（全量/顺序/Bundle归账/接口索引）→ 同步广播 SERVICE_REGISTERED 事件 → 返回注销句柄 ServiceRegistrationU。（ServiceRegistry.cpp:98）
- **Q: BundleContext 被拷贝后，操作落到哪里？**
  A: 同一个框架。BundleContext 只是 `shared_ptr<BundleContextPrivate>` 句柄（BundleContext.h:1155），拷贝=复印"工牌"；注册表全进程唯一，工牌只决定归属记账和失效时机（Bundle 停止后抛 IllegalStateException）。

### 事件与日志

- **Q: ServiceTracker 和裸事件监听（EventSpy）什么区别？**
  A: 监听回答"发生了什么"（旁观）；Tracker 回答"我现在能用谁"（监听+缓存+初始补齐+引用计数+ranking 选优）。Tracker 内部就是用监听器实现的。
- **Q: GreeterTracker::AddingService 在哪被调用？**
  A: 框架服务注册表广播时：RegisterService → ServiceRegistry::ServiceChanged → tracker 内部监听器 → TrackedService → AddingService（Open 时也会为已在场的服务补调一遍）。
- **Q: XLOG_* 宏和 Bundle 有关系吗？**
  A: 没有。xlog 是普通共享库，前提只有两条：链接 xlog.dll + 有人调过 Init。XLogService 只是把框架日志接进 xlog 的桥，不是宏的依赖。
- **Q: XLogService 只能输出框架内部日志吗？**
  A: 不是。它注册了 LogService+LoggerFactory 接口，任何 Bundle 可从注册表取用；框架/compendium 的自动路由只是它的"被动"用法。

### 工程与架构

- **Q: 为什么插件里几乎没有头文件？**
  A: 头文件=物理接口，只有外部消费者存在时才需要。框架靠导出符号（`_us_create_activator_<名>`）+ manifest.json 找 Activator，不靠 C++ 头文件；消费方只认 common/ 的接口头。每个 Bundle 最小三件套：Activator.cpp + manifest.json + CMakeLists.txt。
- **Q: 为什么 VS 解决方案里看不到某个 .h？**
  A: CMake 源清单只列了 .cpp。头文件/manifest.json 已补列进目标源清单（不编译，只为 IDE 可见）。
- **Q: 和 Qt 插件系统（QPluginLoader）的区别？**
  A: Qt 是"宿主留插座"的星型扩展（无注册表/无状态机/无事件），CppMicroServices 是"服务注册表中介"的网状架构（生命周期+服务发现+事件+热插拔）。
- **Q: service.pid 是哪里定义的？**
  A: 属性名是框架/OSGi 标准常量（`Constants::SERVICE_PID` = "service.pid"）；属性值由注册方自己写进 ServiceProperties（本项目：`demo.climate`、`demo.configuredgreeter`）。它是 ManagedService 的"配置收件地址"，与 Bundle 名、接口名无关。
- **Q: service.pid 和 service.id 是一回事吗？**
  A: 不是。service.id 是框架给**每个**服务自动分配的递增序号（排序用）；service.pid 是**你主动写**的属性，只有想被 CM 配置的服务（ManagedService/DS 组件）才需要——不写能注册但收不到配置，普通服务写了也没人看。
- **Q: ConfigurationAdmin 怎么按 pid 找到 ManagedService？**
  A: 它**不找**。CM 内部有两张独立的表：`configurations_`（pid→配置，GetConfiguration 只管这张，所以错误 pid 静默建档）和 `trackedManagedServices_`（pid→服务，由 ServiceTracker 长期跟踪填充）。Update 时写左表、按 pid 在右表找收件人异步推送；服务下线配置不丢，重新上线时 CM 重放当前配置。
- **Q: config set 为什么"没效果"？**
  A: 三种常见原因：pid 拼错（CM 对未知 pid 静默创建空配置——config 命令现会警告）、目标方没注册 ManagedService、dashboard/消费方显示的是另一个 ranking 更高的实现。pid 是 `service.pid` 属性，不是 Bundle 名。
- **Q: BundleResource 只能读文本吗？**
  A: 不是，是字节流。manifest.json 本身就是用同一机制嵌进 DLL 的；任何文件都可嵌入。

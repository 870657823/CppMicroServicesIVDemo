# CppMicroServicesDemo —— 基于 CppMicroServices 的车载软件框架示范项目

## 一、声明与简介

### 框架声明

本项目基于 **CppMicroServices**（引用自 <https://github.com/CppMicroServices/CppMicroServices>，release tag **v3.8.13**）构建。框架源码与编译产物已内置于本项目的 `thirdparty/CppMicroServices/`，自包含、可整体打包分享。

### CppMicroServices 简介

CppMicroServices 是一个 C++ 的 **OSGi 式动态服务框架**（起源于德国癌症研究中心 DKFZ，应用于医疗、车载等领域），核心能力：

- **Bundle（动态模块）**：以共享库（DLL/.so）为单位的可插拔模块，框架管理其完整生命周期（INSTALLED → RESOLVED → STARTING → ACTIVE → STOPPING → UNINSTALLED），**运行时无需重启进程即可安装、启动、停止、卸载**——即"热插拔"；
- **Service Registry（服务注册表）**：Bundle 之间通过"接口 + 属性"发布/查找服务（支持 LDAP 过滤、ranking 优先级），实现提供方与消费方彻底解耦——即"动态模块语义"；
- **事件体系**：Bundle / Service / Framework 三类事件的发布订阅，以及 ServiceTracker 等服务追踪工具；
- **Compendium 服务**：声明式服务（DS/SCR）、配置管理（CM/ConfigurationAdmin）、日志服务（LogService）等标准组件。

### 本项目简介

本项目在 CppMicroServices 之上实现了一个**车载软件框架示范**：模拟"软件定义汽车"的**中央网关 + 分布式 ECU** SOA 架构——车速/门锁/空调 ECU 以 Bundle 形式提供车载服务，中央网关聚合消费，并仿真**故障降级、OTA 在线升级固件、云端配置下发**三个工业场景。同时附带完整的教学体系（场景脚本、回归断言、原理图解、操作手册、概念问答）。

## 二、在 CppMicroServices 基础上的增量内容

| 增量 | 内容 | 位置 |
|---|---|---|
| **交互式宿主 host** | 框架启动、compendium（CM + SCR）装载、plugins 目录自动扫描、热插拔命令循环 | `host/` |
| **命令中心（白板模式）** | 命令即 `ICommand` 服务，内建 list/services/install/start/stop/uninstall/config/help/loglevel/logdemo；业务插件可热插拔注册新命令 | `common/ICommand.h`、`host/CommandCenter.cpp` |
| **xlog 日志系统** | spdlog 封装 DLL：异步、微秒、线程名、文件：行号、全局序号、跨天归档、动态级别、Hex/EVERY/CHANGE/TIME_TAKE——满足《日志系统要求》全部 14 条 | `xlog/` |
| **XLogService** | xlog 版 `logservice::LogService` 实现，框架/compendium 内部日志自动汇入统一日志文件 | `bundles/XLogService/` |
| **车载 SOA 场景包** | VehicleSpeedEcu / DoorLockEcu / CentralGateway（基线 ECU+网关）、ClimateEcu/V2（OTA 固件）、OtaUpdater、DsHealthMonitor（DS 健康监测） | `bundles/` |
| **教学插件** | EventSpy（三类事件监听）、ResourceDemo（Bundle 内嵌资源）、ExtraCommands（白板命令样例） | `bundles/` |
| **场景与回归体系** | 9 个 stdin 场景脚本 + `run_all.sh`（10 项断言，含日志文件检查） | `tools/scripts/` |
| **文档体系** | 原理图解、车载 SOA 操作手册、概念 Q&A、C++ 规范及对齐说明 | `docs/` |
| **构建体系** | `add_demo_bundle()` 一条命令产出合法 Bundle；plugins/（自动装载基线）与 available/（手动安装演员）分区约定 | 顶层 `CMakeLists.txt` |

## 三、构建与测试

### 平台环境

- **操作系统**：Windows 10/11（Linux 移植参考姊妹项目 `CppMicroServicesFrame`）
- **编译器**：Visual Studio 2022（本机位于 `D:\VS\VS2022`）
- **构建工具**：CMake ≥ 3.17（本机 4.2 验证通过）、C++17
- **框架**：CppMicroServices v3.8.13，已内置编译（Debug，`thirdparty/CppMicroServices/install`）；如需自行重建见文末附录

### 构建

```bash
# 框架已内置，零参数配置（也可用 -DCMAKE_PREFIX_PATH 覆盖）
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
```

产物在 `build/bin/Debug/`：`host.exe` + 框架 DLL（自动拷贝）+ `plugins/` + `available/`。
VS2022 可直接打开生成的 `build/CppMicroServicesDemo.sln` 开发调试。

### 测试

```bash
# 交互式体验（推荐配合"车载 SOA 操作手册"走一遍）
cd build/bin/Debug
./host.exe

# 一键回归：10 项断言（含日志文件内容检查）
bash tools/scripts/run_all.sh
```

## 四、快速上手与场景实验

启动后 `plugins/` 下的基线 Bundle 自动装载（车速/门锁 ECU、中央网关、EventSpy、ResourceDemo、XLogService），`available/` 下是留给热插拔实验的"演员"（空调固件 V1/V2、OTA 服务、健康监测、echo 命令插件）。

核心场景（`tools/scripts/`，可 `./host.exe < <脚本>` 重放）：

| 场景 | 脚本 | 看点 |
|---|---|---|
| 故障降级 | `scenario_vehicle.txt` | ECU 掉线 → 仪表盘降级运行 → 装回恢复；DS 健康报告实时反映 |
| OTA 升级 | `scenario_vehicle_ota.txt` | `ota climate` 行驶中刷入 ClimateEcuV2，ranking=10 无缝接管 |
| 云端配置 | `scenario_vehicle_config.txt` | `config set demo.climate target_temp 20` 经 CM 推送到 ECU |
| 事件风暴 | `scenario_events.txt` | stop/start/uninstall/install 的完整事件序列慢动作 |
| 白板命令 | `scenario_commands.txt` | 运行中热插 `echo` 命令，help 动态更新 |

> ⚠ 热升级须知：Windows 上框架从不 FreeLibrary，已加载 DLL 不可被覆盖替换；
> "版本并存 + ranking 切换"（OTA 场景同款）才是 Windows 上的正确姿势。

## 五、文档导航

| 文档 | 内容 |
|---|---|
| `docs/CppMicroServices-运行时原理图解.md` | 热插拔/动态模块/事件/日志的实现原理（带源码坐标与 ASCII 图解） |
| `docs/车载SOA操作手册.md` | 车载场景的启动、逐项功能测试、观察点、FAQ |
| `docs/常见疑问QA.md` | 概念问答速查（Bundle/服务/事件/日志/CM/架构共 20 条） |
| `docs/C++规范.md` | 项目遵循的 C++ 编程规范（及下表对齐情况） |

### 与 C++ 规范的对齐（节选）

- §2 命名空间：全项目无 `using namespace`，框架类型一律 `cppmicroservices::` 显式限定；常量集中 `constexpr`
- §14 平台拆文件：Windows 专属代码集中在 `host/PlatformWindows.cpp`、`xlog/PlatformWindows.cpp`（含 OtaUpdater），业务代码零 `#ifdef`
- §4 命名：类/函数大驼峰、变量小驼峰、成员 `m_` 前缀、枚举 `k` 前缀（`xlog::Level::kDebug`）
- §6/§12：LogLine 移动专属；CM 回调在 CM 线程（ClimateEcu 已加锁）
- §19 日志：xlog 完整实现全部 14 条

### 踩坑记录（节选）

1. Bundle 符号名必须和 DLL 同名且为合法 C 标识符（导出宏拼接，不能含点）
2. `service.ranking` 必须是 int（字符串会静默失效）
3. 空 `Any` 不能调 `ToString()`（属性缺失先判 `Empty()`）
4. CM 接口在 `cppmicroservices::service::cm` 命名空间（3.8 现状）
5. `InstallBundles` 只安装不启动——安装与激活是两个独立阶段
6. 监听器只能收到注册之后的事件
7. pid 是 `service.pid` 属性，不是 Bundle 名（CM 对未知 pid 静默建档，config 命令已加警告）

### 调试指引

VS2022 打开 `build/CppMicroServicesDemo.sln`，host 设启动项目，在 `ctx.InstallBundles` 下断点 F11 即可进入框架源码（`thirdparty/CppMicroServices/framework/src/`，Debug pdb 已就位）。

## 附录：自行重建框架本体（可选）

```bash
cd thirdparty/CppMicroServices
git fetch --depth 1 origin tag v3.8.13 && git checkout v3.8.13
git submodule update --init third_party/boost/nowide
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="<本项目根>/thirdparty/CppMicroServices/install" ^
  -DBUILD_SHARED_LIBS=ON -DUS_ENABLE_THREADING_SUPPORT=ON
cmake --build build --config Debug --target INSTALL
```

## 姊妹项目

`CppMicroServicesFrame`（同级目录）：剥离全部场景代码的纯应用基座（host + xlog + XLogService + EventSpy + add_demo_bundle），支持 Linux 构建运行——新项目从它开始更轻。

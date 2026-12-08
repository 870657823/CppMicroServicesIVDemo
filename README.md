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

## 二、在 CppMicroServices 基础上增加内容

| 增量                 | 内容                                                                                                                  | 位置                                                   |
| ------------------ | ------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| **交互式宿主 host**     | 框架启动、compendium（CM + SCR）装载、plugins 目录自动扫描、热插拔命令循环                                                                  | `src/host/`                                          |
| **命令中心（白板模式）**     | 命令即 `ICommand` 服务，内建 list/services/install/start/stop/uninstall/config/help/loglevel/logdemo；业务插件可热插拔注册新命令          | `src/common/ICommand.h`、`src/host/CommandCenter.cpp` |
| **xlog 日志系统**      | spdlog 封装 DLL：异步、微秒、线程名、文件：行号、全局序号、跨天归档、动态级别                                                                        | `src/xlog/`                                          |
| **XLogService**    | xlog 版 `logservice::LogService` 实现，框架/compendium 内部日志自动汇入统一日志文件                                                     | `src/bundles/XLogService/`                           |
| **EventSpy 事件监视器** | 独立监听模块：监听并打印 Bundle / Service / Framework 三类事件，任何业务场景的动态行为（插件上下线、生命周期状态迁移、服务注册注销）都实时可见——是排查热插拔与模块动态问题的内置诊断设施        | `src/bundles/EventSpy/`                              |
| **车载 SOA 场景包**     | VehicleSpeedEcu / DoorLockEcu / CentralGateway（基线 ECU+网关）、ClimateEcu/V2（OTA 固件）、OtaUpdater、DsHealthMonitor（DS 健康监测） | `src/bundles/`                                       |
| **教学插件**           | ResourceDemo（Bundle 内嵌资源）、ExtraCommands（白板命令样例）                                                                     | `src/bundles/`                                       |
| **场景与回归体系**        | 8 个 stdin 场景脚本 + `run_all.sh`（9 项断言，含日志文件检查）                                                                        | `tools/scripts/`                                     |


## 三、构建与测试

### 平台环境

- **操作系统**：Windows 10/11（VS2022 验证）、Linux（Ubuntu + GCC 15.2 实机验证，含 WSL）
- **编译器**：Visual Studio 2022（Windows）/ GCC、Clang（Linux）；C++17
- **构建工具**：CMake ≥ 3.17（本机 Windows 4.2 验证通过）
- **框架**：CppMicroServices v3.8.13，已内置编译（Windows Debug，`thirdparty/CppMicroServices/install`）；Linux 首次构建会自动建到 `install-linux/`（两个平台产物分目录共存）

> 跨平台实现方式：平台差异全部收拢在 `src/{host,xlog,bundles/OtaUpdater}/platform/{windows,linux}/PlatformImpl.cpp`，
> 业务代码零 `#ifdef`（规范§14）。插件扫描/安装按平台后缀解析（`.dll`/`.so`），
> `install` 命令支持无扩展名写法（如 `install ClimateEcu` 两端通吃）。

### 构建

**Windows**：

```bash
# 框架已内置，零参数配置（也可用 -DCMAKE_PREFIX_PATH 覆盖）
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
```

**Linux**：

```bash
bash tools/scripts/build_linux.sh                  # 首次：框架（→ install-linux/）+ 项目
bash tools/scripts/build_linux.sh --skip-framework # 之后只建项目
```

产物在 `build/bin/Debug/`：`host.exe` + 框架 DLL（自动拷贝）+ `plugins/` + `available/`。
VS2022 可直接打开生成的 `build/CppMicroServicesDemo.sln` 开发调试。

> ⚠ 注意：请务必**全量构建**（不要只编 host 目标）。若启动后出现
> "（plugins 目录为空，可用 install 命令手动安装插件）"，说明 bundles 未编译——
> 此时所有插件命令（dashboard/speed 等）均不可用，重新执行完整构建即可。
> 结构变动（如 src 搬迁）后建议 `rm -rf build` 重建。

### 测试

```bash
# 交互式体验（推荐配合"车载 SOA 操作手册"走一遍）
cd build/bin/Debug
./host.exe

# 一键回归：9 项断言（含日志文件内容检查）
bash tools/scripts/run_all.sh    # 两个平台通用（自动探测 host/host.exe）
```

## 四、快速上手与场景实验

启动后 `plugins/` 下的基线 Bundle 自动装载（车速/门锁 ECU、中央网关、EventSpy、ResourceDemo、XLogService），`available/` 下是留给热插拔实验的"演员"（空调固件 V1/V2、OTA 服务、健康监测、echo 命令插件）。

核心场景（`tools/scripts/`，可 `./host.exe < <脚本>` 重放）：

| 场景 | 脚本 | 看点 |
|---|---|---|
| 故障降级 | `scenario_vehicle.txt` | ECU 掉线 → 仪表盘降级运行 → 装回恢复；DS 健康报告实时反映 |
| OTA 升级 | `scenario_vehicle_ota.txt` | `ota climate` 行驶中刷入 ClimateEcuV2，ranking=10 无缝接管 |
| 云端配置 | `scenario_vehicle_config.txt` | `config set demo.climate target_temp 20` 经 CM 推送到 ECU |
| 配置继承与 pid 警告 | `scenario_vehicle_config2.txt` | OTA 后 CM 向新固件重放配置；pid 输错时 config 命令警告 |
| 事件风暴 | `scenario_events.txt` | stop/start/uninstall/install 的完整事件序列慢动作 |
| 白板命令 | `scenario_commands.txt` | 运行中热插 `echo` 命令，help 动态更新 |

> ⚠ 热升级须知：Windows 上框架从不 FreeLibrary，已加载 DLL 不可被覆盖替换；
> "版本并存 + ranking 切换"（OTA 场景同款）才是 Windows 上的正确姿势。

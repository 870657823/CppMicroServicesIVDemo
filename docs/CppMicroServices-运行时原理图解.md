# CppMicroServices 运行时原理图解

> 热插拔、动态模块语义、事件监听、日志输出——这四个机制到底是怎么实现的。
> 本文基于你本机的框架源码（内置 `thirdparty/CppMicroServices`，v3.8.13）逐条核实，
> 每个关键结论都标注了源码位置，可以在 VS2022 里 F11 亲眼验证。
>
> 配套实验：文中所有现象都可以在 `CppMicroServicesDemo/` 项目里动手复现（场景脚本在 `tools/scripts/`）。

---

## 〇、全局图景：进程里到底有什么

一个 CppMicroServices 进程 = **一个框架实例 + 四张表 + 一堆 Bundle**：

```
┌─────────────────────────────── 一个进程 ───────────────────────────────┐
│                                                                        │
│   Framework（框架实例）                                                  │
│   ┌──────────────────────────────────────────────────────────────┐    │
│   │ CoreBundleContext（coreCtx）—— 框架的"总控制台"，持有四张表：    │    │
│   │                                                              │    │
│   │  ① BundleRegistry   Bundle 注册表：id/符号名 → BundlePrivate   │    │
│   │  ② ServiceRegistry  服务注册表：接口名 → (对象, 属性, 来源)      │    │
│   │  ③ ServiceListeners 事件调度器：谁订阅了什么事件               │    │
│   │  ④ logger           日志出口：包着一个 ostream*                │    │
│   └──────────────────────────────────────────────────────────────┘    │
│                                                                        │
│   Bundle A.dll     Bundle B.dll     Bundle C.dll      ……（动态进出）    │
│                                                                        │
└────────────────────────────────────────────────────────────────────────┘
```

**关键认知**：Bundle 之间从不直接说话，一切都经过这四张表。这正是热插拔可行的原因——
任何一个 DLL 的来去，只需要改表 + 发通知，其他模块不需要知道。

---

## 一、热插拔是怎么实现的

### 1.1 Bundle 到底是什么

一个 Bundle = **一个普通的 DLL 文件 + 缝在文件尾部的 zip 数据段**：

```
VehicleSpeedEcu.dll
┌────────────────────────────┐
│  正常的 PE 格式 DLL          │  ← Windows 加载器看到的就是普通 DLL
│  （代码段、数据段、导出表…）  │
├────────────────────────────┤
│  zip 数据段                  │  ← 框架的私有扩展：
│   ├─ manifest.json          │     元数据（符号名、版本、是否有 activator）
│   └─ （其它嵌入资源，如       │     和资源都藏在这里
│       ResourceDemo 的文本）   │
└────────────────────────────┘
```

Windows 完全不知道 zip 段的存在；框架读它用的是自带的小型 zip 库（`third_party/miniz.c`）。
**同一个文件，两种读法**——这就是"一个文件就是一个部署单元"的实现基础。

### 1.2 install：只登记，不加载

`ctx.InstallBundles("VehicleSpeedEcu.dll")` 做的事：

```
InstallBundles(path)
   │
   ├─ ① 打开 DLL 文件，读尾部 zip 段里的 manifest.json
   │     （只读文件内容，不加载代码！）
   │
   ├─ ② 创建 BundlePrivate 对象，登记进 BundleRegistry（表①）
   │
   ├─ ③ 状态 = INSTALLED，广播 BUNDLE_INSTALLED 事件
   │
   └─ ④ 尝试解析依赖，状态 → RESOLVED，广播 BUNDLE_RESOLVED
```

**重点：install 阶段 `LoadLibrary` 根本没被调用。** DLL 的代码此刻还躺在磁盘上，
进程里只有一份"档案"（BundlePrivate：符号名、版本、文件路径、状态）。
这解释了 demo 里 `[安装] ... 状态=已安装(INSTALLED)` 为什么瞬间完成——它只是登了个记。

### 1.3 start：这才真正加载代码

`bundle.Start()` 触发 `BundlePrivate::Start0()`（`framework/src/bundle/BundlePrivate.cpp:455`），
按顺序发生：

```
Start0()
   │
   ├─ ① 状态 = STARTING，广播 BUNDLE_STARTING 事件（BundlePrivate.cpp:460）
   │
   ├─ ② lib.Load() —— Windows 上是 LoadLibraryW（SharedLibrary.cpp:114）
   │     ★ DLL 的代码这一刻才真正进入进程内存 ★
   │
   ├─ ③ 在 DLL 导出表里找符号 "_us_create_activator_<符号名>"
   │     （BundlePrivate.cpp:556-559，GetSymbol = GetProcAddress）
   │     这个函数由 CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR 宏生成
   │     ——所以符号名不能含点号，否则拼不出合法的 C 函数名
   │
   ├─ ④ 调用它 → new 出你的 Activator → 调 Activator::Start(context)
   │     （你的 VehicleSpeedEcu 在这里 RegisterService）
   │
   └─ ⑤ 状态 = ACTIVE，广播 BUNDLE_STARTED 事件
```

把 1.2 和 1.3 连起来，就是热插拔的第一条核心语义：

> **"安装"和"激活"是两个独立阶段。** 安装只登记档案，激活才加载代码。
> 你可以先安装十个 Bundle（进程一点没变重），再按需逐个启动。

### 1.4 stop / uninstall：反向走一遍

```
Stop()  → Stop0/Stop1/Stop2（BundlePrivate.cpp:106/123/184）：
   状态 = STOPPING → Activator::Stop()（你在这里注销服务）
   → 框架兜底注销该 Bundle 的残余服务 → 状态 = RESOLVED
   ★ 注意：DLL 仍留在内存里（LoadLibrary 没有对应的 FreeLibrary！）

Uninstall() → 从 BundleRegistry（表①）除名 → 状态 = UNINSTALLED
   ★ 内存里的 DLL 依然不卸载 —— 框架从不调用 SharedLibrary::Unload()
```

**为什么框架故意不卸载 DLL？** 因为已加载的代码可能还有残留引用
（静态变量、线程、被别的模块持有的指针），贸然 FreeLibrary 是崩溃捷径。
框架的选择是：**逻辑上彻底除名，物理上留到进程退出**。
代价就是 Windows 上 DLL 文件被锁到进程结束——这正是 README 场景 C
"替换文件热更新不可行"的根本原因，也是场景 B（V1/V2 并存 + ranking 切换）
成为正确姿势的原因。

### 1.5 状态机全景

把上面的片段拼起来，就是 `list` 命令展示的状态机（`Bundle.h:109`）：

```
                InstallBundles()              bundle.Start()
                    │                             │
                    ▼                             ▼
              ┌───────────┐   解析依赖    ┌───────────┐   加载DLL/调    ┌────────┐
              │ INSTALLED │ ───────────► │ RESOLVED  │  Activator::  │ ACTIVE │
              │  (已登记)  │              │ (可启动)   │  Start()     │ (运行中)│
              └───────────┘              └───────────┘               └───┬────┘
                    ▲                                                     │
                    │              bundle.Stop()                          │
                    │              （调 Activator::Stop，                 │
                    └──────────────── 注销它的全部服务） ◄──────────────────┘

      任何状态 ──bundle.Uninstall()──► UNINSTALLED（逻辑死亡，DLL 物理残留）
```

每次状态变化都伴随一个 Bundle 事件——这就是下一节的入口。

---

## 二、动态模块语义：服务注册表

### 2.1 注册表长什么样

`ServiceRegistry`（表②，`framework/src/service/ServiceRegistry.cpp`）本质上是一张
**"接口名 → 服务条目"的多值映射**，每个条目带三样东西：

```
服务注册表（ServiceRegistry）
┌──────────────┬─────────────────┬──────────────────────┬───────────────┐
│ 接口          │ 服务对象          │ 属性                  │ 来源 Bundle    │
├──────────────┼─────────────────┼──────────────────────┼───────────────┤
│ IVehicleSpeedService     │ 车速服务实例   │ version=1, ranking=1 │ provider      │
│ IVehicleSpeedService     │ 空调V2固件实例   │ version=2, ranking=10│ provider_v2   │ ← 并存！
│ IVehicleSpeedService     │ (DS 工厂)        │ version=3, ranking=2 │ DsHealthMonitor    │
│ ConfigAdmin  │ CM 实现实例      │ （无）                │ compendium    │
└──────────────┴─────────────────┴──────────────────────┴───────────────┘
```

`demo` 里 `services` 命令打印的就是这张表。

### 2.2 注册与查找

```
提供方                              注册表                        消费方
────────                           ──────                       ──────
RegisterService<IVehicleSpeedService>(obj, 属性)
        │                            │
        ▼                            │
  写入条目 ──────────────────────────►│
        │                            │◄────────── GetServiceReference<IVehicleSpeedService>()
        │                            │            （自动选 ranking 最高者）
        │                            │◄────────── GetServiceReferences("...ldap...")
        │                            │            （按属性过滤，点名任选）
        ▼                            │
  广播 SERVICE_REGISTERED 事件 ──────┼──────────► 事件调度器 → 所有监听器
```

- **选优规则**：ranking（int）高者优先；平手时 service.id 小者（先注册的）优先。
- **LDAP 过滤**：`(version=1)`、`(&(domain=chassis)(!(service.ranking=10)))`——
  在属性上做的迷你查询语言（`LDAPFilter`）。
- **ranking 只是"默认推荐"**：谁都可以用 LDAP 点名低 ranking 的实现，
  这正是"老代码钉住 V1，新代码自动用 V2"能并存的原因。

### 2.3 ServiceTracker：监听器 + 缓存的成品工具

上一轮在源码里挖过调用链，这里补全它的构造（`detail/ServiceTracker.hpp`）：

```
tracker->Open()
   ├─ 注册一个内部服务监听器（ServiceTracker.hpp:115）
   │    → 之后每次服务注册/注销，框架回调它的 ServiceChanged
   │
   ├─ GetInitialReferences() —— 补齐"我来之前就在场"的服务
   │
   └─ 对每个匹配服务调 customizer->AddingService(ref)（TrackedService.hpp:143）
        → 你的 VehicleTracker::AddingService —— 取对象、缓存、打印"服务上线"

之后任意时刻：tracker->GetService() = 当前缓存里 ranking 最高者
服务消失时：RemovedService 回调 → 从缓存剔除
```

一句话：**注册表是"此刻的快照"，监听器是"变化的通知"，Tracker 是"持续维护好的答案"。**
消费方要第三种，前两种是它的零件。

---

## 三、事件监听：中央调度器

### 3.1 只有一个调度器

框架里**所有**事件的派发都汇聚到一个对象：`coreCtx->listeners`
（类型 `ServiceListeners`，`framework/src/service/ServiceListeners.h`）。
它既管服务事件（`ServiceChanged`，ServiceListeners.cpp:409）
又管 Bundle 事件（`BundleChanged`，ServiceListeners.h:186），还管 Framework 事件。

```
事件产生点（散落在框架各处）                中央调度器                  订阅者
─────────────────────────                ──────────                 ──────
ServiceRegistry  ── SERVICE_REGISTERED ─┐
BundlePrivate    ── BUNDLE_STARTING ────┤
BundlePrivate    ── BUNDLE_STOPPED ─────┼──► ServiceListeners ──► EventSpy 的 3 个 lambda
Framework        ── FRAMEWORK_STARTED ──┤    （按订阅时的过滤     ──► VehicleTracker 内部监听器
BundlePrivate    ── BUNDLE_UNINSTALLED ─┘     条件逐个同步调用）     ──► host 的监听
                                            ──► ……
```

### 3.2 同步派发：理解日志顺序的钥匙

**事件是在"触发动作的那个线程"里同步调用的**：你在主线程调 `bundle.Stop()`，
那么 STOPPING 事件、Activator::Stop、你的 EventSpy 打印，全部在主线程里按序发生，
`Stop()` 返回时所有监听者都已经收到通知。

这就是为什么 demo 的日志顺序永远整齐：
`[事件] 停止中 → [VehicleSpeedEcu] Stop → 服务注销中 → [事件] 已停止`。
（例外是 CM/DS 这种自己带线程池的 compendium——ClimateEcu 的 `Updated`
发生在 CM 线程上，所以源码里加了锁。）

### 3.3 订阅与退订

```cpp
auto token = ctx.AddServiceListener(回调, "(可选LDAP过滤)");   // 订阅
ctx.RemoveListener(std::move(token));                          // 退订（EventSpy::Stop 里演示过）
```

`ListenerToken` 是订阅凭证——移动语义，交给 `RemoveListener` 即失效。
EventSpy 演示了完整生命周期：Start 订、Stop 退。

---

## 四、日志输出：两条独立的通道

你的 demo 里其实同时跑着**两套日志机制**，它们的来源完全不同：

### 4.1 通道一：框架内部日志（极简主义）

框架自己的日志出口朴素得出奇（`detail/Log.h:40`）：

```cpp
class LogSink {
  std::ostream* const _sink;   // 就是一个 ostream 指针！
  bool _enable;
  void Log(std::string const& msg) { if (_enable) *_sink << msg; }
};
```

`NewFramework(FrameworkConfiguration(), &std::cout)` 的第二个参数就是往这里塞指针。
**不传 = `_enable=false` = 框架全程静默**；传了 `&std::cout`，框架内部的一举一动
（加载 DLL、解析 manifest、SCR 干活……）就全流到控制台。

设计意图：框架不替你做日志选型（不强制 spdlog/log4cxx/你的私有库），
只留一个"导管"，接什么由你。

### 4.2 通道二：LogService（compendium 的服务化日志）

`log_service` Bundle（`compendium/LogServiceImpl/`，内部用 **spdlog**）注册
`LogService`/`LoggerFactory` 服务。它是**给 Bundle 用的标准日志 API**：

```
你的 Bundle ──► GetService<logservice::LogService>() ──► logger->Log(级别, "消息")
                                                        │
框架内部日志也桥接进来（你看到的                             ▼
 [时间] [线程] LogService.log_service (debug): ...        spdlog → 控制台/文件/任意 sink
 就是这种格式）
```

demo 里启动时刷出的 `[15:31:45] [...] LogService.log_service (debug): ...`
就是框架内部日志经这条通道输出的样子——**框架自己的日志被路由进了 LogService**，
所以你装不装 log_service，看到的框架内部行为详细程度完全不同。

### 4.3 两条通道的分工

| | 框架内部日志（通道一） | LogService（通道二） |
|---|---|---|
| 谁产生 | 框架代码自己 | Bundle 应用代码 + 框架桥接 |
| 出口 | 你给的 ostream* | spdlog sink（可扩展文件/网络/界面） |
| 开关 | NewFramework 的第二参数 | 装不装 log_service Bundle |
| 定位 | 框架自诊断 | 应用的正式日志方案 |

学习期建议像 demo 一样两个都开：框架在做什么一览无余。

---

## 五、全部串起来：一次 `stop` 的完整解剖

把四大机制放进同一个动作里。在 demo 里输入 `stop VehicleSpeedEcu`，
框架内部实际发生的完整序列（每行都对应你能在日志里看到的一行）：

```
你在主线程输入 stop
  │
  ▼
BundlePrivate::Stop0()                          ← ① 热插拔/生命周期
  │ state = STOPPING
  ├─► BundleChanged(BUNDLE_STOPPING) ────────── ← ③ 事件：调度器同步派发
  │     └─► EventSpy 打印「[事件·Bundle] 停止中」
  │
  ▼ Stop1()
  ├─► VehicleSpeedEcuActivator::Stop()
  │     └─► m_registration.Unregister()
  │           └─► ServiceRegistry 删条目        ← ② 动态模块语义
  │                 └─► ServiceChanged(SERVICE_UNREGISTERING)
  │                       ├─► EventSpy 打印「[事件·Service] 服务注销中」
  │                       └─► VehicleTracker::RemovedService → 打印「服务下线」
  │     （此间框架内部日志也在输出）              ← ④ 日志：LogSink/LogService
  │
  ▼ Stop2()
  │ state = RESOLVED
  └─► BundleChanged(BUNDLE_STOPPED)
        └─► EventSpy 打印「[事件·Bundle] 已停止」

全程同步、单线程、顺序确定；DLL 仍在内存，但注册表已除名。
```

再跑一遍 `./host.exe < ../../tools/scripts/scenario_events.txt`，
对照上面的序列看输出——四张表、两条日志通道、一个调度器的协作就全在眼前了。

---

## 六、进一步阅读地图

| 想深入了解 | 源码位置（`thirdparty/CppMicroServices/`） |
|---|---|
| Bundle 状态机与 Activator 调用 | `framework/src/bundle/BundlePrivate.cpp`（Start0/Stop0/Stop1/Stop2） |
| DLL 加载/符号查找 | `framework/src/util/SharedLibrary.cpp`（LoadLibraryW/GetSymbol） |
| 服务注册表与选优 | `framework/src/service/ServiceRegistry.cpp` |
| 事件中央调度 | `framework/src/service/ServiceListeners.cpp/.h` |
| Tracker 的拼装 | `framework/include/cppmicroservices/detail/ServiceTracker.hpp` |
| 框架日志导管 | `framework/include/cppmicroservices/detail/Log.h` |
| spdlog 版 LogService | `compendium/LogServiceImpl/src/` |
| DS（声明式装配） | `compendium/DeclarativeServices/src/` |
| CM（配置推送） | `compendium/ConfigurationAdmin/src/` |

调试建议：VS2022 打开 `build/CppMicroServicesDemo.sln`，host 设启动项，
在 `host/main.cpp` 的 `bundle.Start()` 处 F11，一路跟进
`BundlePrivate::Start0()` —— 本文第一节的每一步都会在调试器里逐行上演。

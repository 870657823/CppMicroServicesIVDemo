# 常见疑问 Q&A（概念速查）

> 本文档整理自学习过程中的概念疑问与结论，每条一两句话。
> 相关项目：CppMicroServicesDemo（见 README.md）/ CppMicroServicesFrame。
> 框架源码：thirdparty/CppMicroServices（v3.8.13）。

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
  A: 不是。`GetServiceReferences<T>()` 拿全部自己挑；LDAP 过滤可精确点名（如按 `domain` 属性选某域 ECU）；Tracker 也可带过滤器。ranking 只决定"不表态时的默认选择"。
- **Q: RegisterService 时框架做了什么？**
  A: 模板把接口名打包成 InterfaceMap → 合并自动属性（objectclass/service.id/service.scope）→ 写入四张表（全量/顺序/Bundle归账/接口索引）→ 同步广播 SERVICE_REGISTERED 事件 → 返回注销句柄 ServiceRegistrationU。（ServiceRegistry.cpp:98）
- **Q: BundleContext 被拷贝后，操作落到哪里？**
  A: 同一个框架。BundleContext 只是 `shared_ptr<BundleContextPrivate>` 句柄（BundleContext.h:1155），拷贝=复印"工牌"；注册表全进程唯一，工牌只决定归属记账和失效时机（Bundle 停止后抛 IllegalStateException）。

### 事件与日志

- **Q: ServiceTracker 和裸事件监听（EventSpy）什么区别？**
  A: 监听回答"发生了什么"（旁观）；Tracker 回答"我现在能用谁"（监听+缓存+初始补齐+引用计数+ranking 选优）。Tracker 内部就是用监听器实现的。
- **Q: VehicleTracker::AddingService 在哪被调用？**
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
  A: 属性名是框架/OSGi 标准常量（`Constants::SERVICE_PID` = "service.pid"）；属性值由注册方自己写进 ServiceProperties（本项目：`demo.climate`）。它是 ManagedService 的"配置收件地址"，与 Bundle 名、接口名无关。
- **Q: service.pid 和 service.id 是一回事吗？**
  A: 不是。service.id 是框架给**每个**服务自动分配的递增序号（排序用）；service.pid 是**你主动写**的属性，只有想被 CM 配置的服务（ManagedService/DS 组件）才需要——不写能注册但收不到配置，普通服务写了也没人看。
- **Q: ConfigurationAdmin 怎么按 pid 找到 ManagedService？**
  A: 它**不找**。CM 内部有两张独立的表：`configurations_`（pid→配置，GetConfiguration 只管这张，所以错误 pid 静默建档）和 `trackedManagedServices_`（pid→服务，由 ServiceTracker 长期跟踪填充）。Update 时写左表、按 pid 在右表找收件人异步推送；服务下线配置不丢，重新上线时 CM 重放当前配置。
- **Q: config set 为什么"没效果"？**
  A: 三种常见原因：pid 拼错（CM 对未知 pid 静默创建空配置——config 命令现会警告）、目标方没注册 ManagedService、dashboard/消费方显示的是另一个 ranking 更高的实现。pid 是 `service.pid` 属性，不是 Bundle 名。
- **Q: BundleResource 只能读文本吗？**
  A: 不是，是字节流。manifest.json 本身就是用同一机制嵌进 DLL 的；任何文件都可嵌入。

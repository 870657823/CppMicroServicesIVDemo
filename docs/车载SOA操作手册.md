# 车载 SOA 场景操作手册

> 工业篇（README 第 10 节）的完整启动与测试指南。
> 全部命令可在 `host.exe` 交互控制台手动敲入，也可用 `tools/scripts/` 下的场景脚本一键重放。

---

## 一、启动

```bash
# 在项目根目录（CppMicroServicesDemo/）执行一次构建（框架已内置，零参数）
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug

# 启动宿主（车辆即"上电"）
cd build/bin/Debug
./host.exe
```

启动时 host 自动完成：框架启动 → 装载 compendium（CM 配置管理 + SCR 声明式服务运行时）→ 扫描 `plugins\` 目录自动安装并启动基线 Bundle。

## 二、初始状态：哪些 ECU 已经"上电"

| Bundle | 位置 | 启动时状态 | 角色 |
|---|---|---|---|
| `VehicleSpeedEcu` | plugins/ | **自动上电** | 车速 ECU（IVehicleSpeedService） |
| `DoorLockEcu` | plugins/ | **自动上电** | 门锁 ECU（IDoorLockService） |
| `CentralGateway` | plugins/ | **自动启动** | 中央网关（注册 dashboard 等 5 条车辆命令） |
| `ClimateEcu` | available/ | 未安装（手动 install） | 空调固件 v1.0 |
| `ClimateEcuV2` | available/ | 未安装 | 空调固件 v2.0（OTA 升级包） |
| `OtaUpdater` | available/ | 未安装 | OTA 服务（提供 ota 命令） |
| `DsHealthMonitor` | available/ | 未安装 | 健康监测 DS 组件 |

> plugins/ 与 available/ 的区别：`plugins/` 启动时自动装载（模拟上电即在的基线 ECU）；
> `available/` 是"待安装区"，专门留给热插拔实验（OTA、故障注入、按需扩展）。

用 `list` 可随时查看 Bundle 状态，用 `services` 查看当前服务注册表。

## 三、功能测试手册

### 3.1 整车仪表盘：dashboard

```
cms> dashboard
车辆状态仪表盘（聚合自服务注册表）
  车速 ECU  : 在线 | 当前车速 0.0 km/h
  门锁 ECU  : 在线 | 已解锁
  空调 ECU  : 离线（未安装/未启动）
  健康报告  : 健康监测 DS 组件未装载
```

要点：仪表盘是**消费方**——它不认识任何 ECU 的类，只查服务注册表；
某 ECU 离线时显示降级行而不是崩溃。

### 3.2 车速：speed

```
cms> speed 80
[speed] 车速已设定为 80.0 km/h
cms> dashboard
  车速 ECU  : 在线 | 当前车速 80.0 km/h
```

日志文件（`logs\cmsdemo.<主机名>.log`）同步出现：
`... info <tid> main Activator.cpp:30 speed changed 0 -> 80 km/h`

### 3.3 门锁：lock / unlock

```
cms> lock
[door] 已上锁
cms> unlock
[door] 已解锁
```

### 3.4 空调：先"安装"，再操作

空调 ECU 不在基线里（模拟选装件）：

```
cms> install ClimateEcu.dll
[空调ECU] 上电启动（固件 v1.0，手动模式），注册 IClimateService
cms> temp 24
[temp] 目标温度已设定为 24.0°C
cms> dashboard
  空调 ECU  : 在线 | 目标 24.0°C | 模式 manual | 固件 v1.0
```

### 3.5 故障注入与降级（核心演示）

```
cms> uninstall DoorLockEcu        ← 模拟门锁 ECU 掉线
[门锁ECU] 断电下线
cms> dashboard
  门锁 ECU  : 离线（降级运行）      ← 车辆继续行驶，不是整车瘫痪
cms> lock
[错误] 门锁 ECU 离线，命令失败（降级保护：维持现状）
cms> install DoorLockEcu.dll       ← ECU 恢复
[门锁ECU] 上电启动，注册 IDoorLockService
```

### 3.6 OTA 在线升级（核心演示）

```
cms> install ClimateEcu.dll      ← 先装 v1.0（手动模式）
cms> install OtaUpdater.dll      ← OTA 服务上线（它自己也是可插拔模块）
[OTA] 升级服务上线，注册命令: ota
cms> ota climate                 ← 触发 OTA
[OTA] 云端下发空调固件升级包...
[OTA] 校验签名通过，写入新固件并激活...
[空调ECU-V2] 新固件激活（v2.0，自动模式），ranking=10 接管服务
[OTA] 新固件已激活: ClimateEcuV2（ranking 更高，服务自动接管，无需重启车辆）
cms> dashboard
  空调 ECU  : 在线 | 目标 22.0°C | 模式 auto | 固件 v2.0   ← 车辆全程未停机
cms> uninstall ClimateEcu        ← 卸载旧固件 V1
cms> dashboard
  空调 ECU  : 在线 | 目标 22.0°C | 模式 auto | 固件 v2.0   ← 依然 V2
```

要点：V1/V2 并存于注册表，V2 ranking=10 更高自动接管——**版本并存 + 优先级切换**，
这就是 OTA 的工程本质（Windows 下 DLL 不能替换文件，并存是唯一正解）。

### 3.7 云端配置下发（核心演示）

```
cms> config set demo.climate target_temp 20
[config] 已向 pid=demo.climate 提交配置 target_temp = 20（等待 CM 异步推送...）
[空调ECU] 收到云端配置：target_temp = 20°C
cms> dashboard
  空调 ECU  : 在线 | 目标 20.0°C | 模式 manual | 固件 v1.0
```

要点：CM（ConfigurationAdmin）把配置推给 ClimateEcu 的 ManagedService 接口，
**回调发生在 CM 的线程池线程上**——log 里这条记录的 tid/线程名与 main 不同，可对照观察。

### 3.8 健康监测（DS 声明式组件）

```
cms> install DsHealthMonitor.dll
[健康监测] DS 组件激活（无 Activator，SCR 实例化）
cms> dashboard
  健康报告  : 车速=在线 门锁=在线 空调=离线
```

要点：这个组件没有任何注册代码，SCR 解析 manifest 的 scr 声明自动注册服务；
`stop DsHealthMonitor` 后组件被销毁、健康报告回到"未装载"。

## 四、场景脚本一键重放

```bash
cd build/bin/Debug

./host.exe < ../../tools/scripts/scenario_vehicle.txt         # 基础+故障降级
./host.exe < ../../tools/scripts/scenario_vehicle_ota.txt     # OTA 升级
./host.exe < ../../tools/scripts/scenario_vehicle_config.txt  # 配置下发
```

批量回归（含全部教学篇场景）：

```bash
cd <项目根>
bash tools/scripts/run_all.sh     # 13 项断言，全 PASS 为正常
```

## 五、观察点清单（测试时对照看）

| 观察点 | 位置 | 看什么 |
|---|---|---|
| 控制台中文输出 | host 终端 | ECU 上电/下线、OTA 流程、仪表盘降级行 |
| 日志文件 | `logs\cmsdemo.<主机名>.log` | 英文记录：速度变化、OTA、配置推送，带微秒时间/线程名/全局序号 |
| EventSpy 事件 | 控制台（自动装载） | 每次 install/stop/uninstall 的 Bundle/Service 事件序列 |
| 框架内部日志 | 日志文件 `logservice:0` 行 | SCR 解析组件、CM 推送配置的内部行为（经 XLogService 路由） |
| 服务注册表 | `services` 命令 | 接口/属性（domain/ranking/service.pid）/来源 Bundle |
| Bundle 状态机 | `list` 命令 | INSTALLED→RESOLVED→STARTING→ACTIVE 完整迁移 |

## 六、常见问题

- **`temp` 提示"空调 ECU 离线"**：ClimateEcu 在 available/ 区，先 `install ClimateEcu.dll`。
- **`ota climate` 提示升级包不存在**：确认构建过 ClimateEcuV2（`available\ClimateEcuV2.dll` 存在）。
- **config 配置没生效**：三种典型原因——①pid 拼错（如漏 `demo.` 前缀，或把 Bundle 名当 pid）：CM 对不存在的 pid 会静默创建空配置，无人接收（现在 config 命令会对这种情况打印警告）；②目标 ECU 没注册 ManagedService（配置体系够不着它）；③dashboard 显示的是 ranking 最高的服务，配置可能改到了低 ranking 的实现上。排查顺序：`services` 查 pid → 看警告 → 确认 dashboard 显示的是哪个实现。
- **OTA 后配置不继承**：V1/V2 已共用同一 service.pid（demo.climate），V2 激活时 CM 会把当前配置重放给它，升级后设定不丢。
- **日志文件里没有新内容**：`loglevel` 查看当前级别（可能被调成了 error 以上），`loglevel debug` 恢复。

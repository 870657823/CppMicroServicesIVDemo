// ============================================================================
// CentralGateway —— 车辆命令（白板模式 ICommand 实现）
//
// dashboard  <无参数>   整车状态仪表盘（聚合三个 ECU 服务 + DS 健康报告）
// speed <km/h>          设定车速
// lock / unlock         门锁上锁/解锁
// temp <°C>             设定空调目标温度
//
// 每条命令都演示"服务不在线时优雅降级"——ECU 掉线不是崩溃，是状态缺失。
// ============================================================================

#include "ICommand.h"
#include "IVehicleServices.h"
#include "VehicleCommands.h"
#include "xlog.h"

#include "cppmicroservices/BundleContext.h"

#include <iomanip>
#include <iostream>
#include <sstream>

using cppmicroservices::BundleContext;

namespace demo {
namespace {

/// 找单个服务（最优者）；返回 nullptr 表示该 ECU 离线
template <typename T>
std::shared_ptr<T> FindService(BundleContext ctx)
{
  auto ref = ctx.GetServiceReference<T>();
  return ref ? ctx.GetService(ref) : nullptr;
}

class DashboardCommand : public ICommand
{
public:
  explicit DashboardCommand(BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const&) override
  {
    std::cout << "车辆状态仪表盘（聚合自服务注册表）\n";

    if (auto speed = FindService<IVehicleSpeedService>(m_ctx)) {
      std::cout << "  车速 ECU  : 在线 | 当前车速 "
                << std::fixed << std::setprecision(1) << speed->GetSpeedKmh() << " km/h\n";
    } else {
      std::cout << "  车速 ECU  : 离线（降级运行）\n";
    }

    if (auto door = FindService<IDoorLockService>(m_ctx)) {
      std::cout << "  门锁 ECU  : 在线 | " << (door->IsLocked() ? "已上锁" : "已解锁") << "\n";
    } else {
      std::cout << "  门锁 ECU  : 离线（降级运行）\n";
    }

    if (auto climate = FindService<IClimateService>(m_ctx)) {
      std::cout << "  空调 ECU  : 在线 | 目标 " << std::fixed << std::setprecision(1)
                << climate->GetTargetTempC() << "°C | 模式 " << climate->GetMode()
                << " | 固件 " << climate->GetVersion() << "\n";
    } else {
      std::cout << "  空调 ECU  : 离线（未安装/未启动）\n";
    }

    if (auto health = FindService<IVehicleHealthService>(m_ctx)) {
      std::cout << "  健康报告  : " << health->Report() << "\n";
    } else {
      std::cout << "  健康报告  : 健康监测 DS 组件未装载\n";
    }
  }
private:
  BundleContext m_ctx;
};

class SpeedCommand : public ICommand
{
public:
  explicit SpeedCommand(BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    auto speed = FindService<IVehicleSpeedService>(m_ctx);
    if (!speed) {
      std::cout << "[错误] 车速 ECU 离线，无法设定车速\n";
      return;
    }
    try {
      double kmh = std::stod(args);
      speed->SetSpeedKmh(kmh);
      std::cout << "[speed] 车速已设定为 " << kmh << " km/h\n";
    } catch (...) {
      std::cout << "用法: speed <数字 km/h>\n";
    }
  }
private:
  BundleContext m_ctx;
};

class DoorCommand : public ICommand
{
public:
  DoorCommand(BundleContext ctx, bool locked) : m_ctx(ctx), m_locked(locked) {}
  void Execute(std::string const&) override
  {
    auto door = FindService<IDoorLockService>(m_ctx);
    if (!door) {
      std::cout << "[错误] 门锁 ECU 离线，命令失败（降级保护：维持现状）\n";
      return;
    }
    door->SetLocked(m_locked);
    std::cout << "[door] " << (m_locked ? "已上锁" : "已解锁") << "\n";
  }
private:
  BundleContext m_ctx;
  bool m_locked;
};

class TempCommand : public ICommand
{
public:
  explicit TempCommand(BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    auto climate = FindService<IClimateService>(m_ctx);
    if (!climate) {
      std::cout << "[错误] 空调 ECU 离线，无法设定温度\n";
      return;
    }
    try {
      double tempC = std::stod(args);
      climate->SetTargetTempC(tempC);
      std::cout << "[temp] 目标温度已设定为 " << tempC << "°C\n";
    } catch (...) {
      std::cout << "用法: temp <数字 °C>\n";
    }
  }
private:
  BundleContext m_ctx;
};

} // namespace

void RegisterVehicleCommands(BundleContext ctx, RegisterFn registerFn)
{
  registerFn(std::make_shared<DashboardCommand>(ctx),
             "dashboard", "dashboard —— 整车状态仪表盘（聚合各 ECU 服务）");
  registerFn(std::make_shared<SpeedCommand>(ctx),
             "speed", "speed <km/h> —— 设定车速（车速 ECU）");
  registerFn(std::make_shared<DoorCommand>(ctx, true),
             "lock", "lock —— 门锁上锁（门锁 ECU）");
  registerFn(std::make_shared<DoorCommand>(ctx, false),
             "unlock", "unlock —— 门锁解锁（门锁 ECU）");
  registerFn(std::make_shared<TempCommand>(ctx),
             "temp", "temp <°C> —— 设定空调目标温度（空调 ECU）");
}

} // namespace demo

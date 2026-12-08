// DsHealthMonitorImpl —— 整车健康报告（DS 声明式组件，无 Activator，SCR 自动注册）。

#include "DsHealthMonitorImpl.h"

#include "xlog.h"

#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/GetBundleContext.h"

#include <iostream>

namespace demo {

DsHealthMonitorImpl::DsHealthMonitorImpl()
{
  // 这行日志由 SCR 在"激活组件"时触发——无 Activator，声明驱动
  std::cout << "[健康监测] DS 组件激活（无 Activator，SCR 实例化）\n";
  XLOG_INFO << "ds health monitor activated";
}

DsHealthMonitorImpl::~DsHealthMonitorImpl()
{
  XLOG_INFO << "ds health monitor deactivated";
}

std::string DsHealthMonitorImpl::Report() const
{
  // DS 组件也能拿到 BundleContext（自由 API，拿本 Bundle 自己的上下文）
  auto ctx = cppmicroservices::GetBundleContext();

  // 逐个接口查在线状态（不存在 = 该 ECU 离线）
  bool speed = !ctx.GetServiceReferences<IVehicleSpeedService>().empty();
  bool door = !ctx.GetServiceReferences<IDoorLockService>().empty();
  bool climate = !ctx.GetServiceReferences<IClimateService>().empty();

  std::string report;
  report += std::string("车速=") + (speed ? "在线" : "离线");
  report += std::string(" 门锁=") + (door ? "在线" : "离线");
  report += std::string(" 空调=") + (climate ? "在线" : "离线");
  return report;
}

} // namespace demo

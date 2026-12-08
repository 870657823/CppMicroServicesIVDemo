// VehicleTracker —— 跟踪车速 ECU 上下线（网关节点管理）。

#include "VehicleTracker.h"

#include "xlog.h"

#include <iostream>

namespace demo {

VehicleTracker::VehicleTracker(cppmicroservices::BundleContext context)
  : ServiceTracker(context)
{}

std::shared_ptr<IVehicleSpeedService> VehicleTracker::AddingService(
  cppmicroservices::ServiceReference<IVehicleSpeedService> const& reference)
{
  std::cout << "[中央网关] 车速 ECU 上线\n";
  XLOG_INFO << "speed ecu online from " << reference.GetBundle().GetSymbolicName();
  return ServiceTracker::AddingService(reference);
}

void VehicleTracker::RemovedService(cppmicroservices::ServiceReference<IVehicleSpeedService> const& reference,
                                    std::shared_ptr<IVehicleSpeedService> const& tracked)
{
  std::cout << "[中央网关] 车速 ECU 离线，降级运行\n";
  XLOG_WARN << "speed ecu offline, degraded mode";
  ServiceTracker::RemovedService(reference, tracked);
}

} // namespace demo

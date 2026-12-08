#pragma once

#include "IVehicleServices.h"

#include "cppmicroservices/ServiceTracker.h"

#include <memory>

namespace demo {

/// 跟踪车速 ECU 的上线/下线（网关节点管理：掉线即感知、降级运行）。
class VehicleTracker : public cppmicroservices::ServiceTracker<IVehicleSpeedService>
{
public:
  explicit VehicleTracker(cppmicroservices::BundleContext context);

protected:
  std::shared_ptr<IVehicleSpeedService> AddingService(
    cppmicroservices::ServiceReference<IVehicleSpeedService> const& reference) override;
  void RemovedService(cppmicroservices::ServiceReference<IVehicleSpeedService> const& reference,
                      std::shared_ptr<IVehicleSpeedService> const& tracked) override;
};

} // namespace demo

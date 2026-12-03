#pragma once

#include "IVehicleServices.h"

#include "cppmicroservices/ServiceTracker.h"

#include <memory>

namespace demo {

/// 跟踪车速 ECU 的上线/下线——对应真实网关的"节点管理器"：
/// ECU 掉线不是异常退出，而是服务从整车网络消失，网关要能感知并降级。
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

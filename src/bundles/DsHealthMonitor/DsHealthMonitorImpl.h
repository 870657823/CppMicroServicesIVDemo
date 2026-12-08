#pragma once

#include "IVehicleServices.h"

namespace demo {

/// 整车健康监测（DS 声明式组件）：Report() 汇总各 ECU 在线状态。
class DsHealthMonitorImpl : public IVehicleHealthService
{
public:
  DsHealthMonitorImpl();
  ~DsHealthMonitorImpl() override;

  std::string Report() const override;
};

} // namespace demo

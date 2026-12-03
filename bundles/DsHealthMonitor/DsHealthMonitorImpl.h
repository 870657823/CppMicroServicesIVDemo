#pragma once

#include "IVehicleServices.h"

namespace demo {

/**
 * 整车健康监测（DS 声明式组件）。
 * 无 Activator：组件何时创建、注册、销毁全由 SCR 根据 manifest 声明驱动。
 * Report() 汇总整车 ECU 的在线状态，供中央网关的 dashboard 调用。
 */
class DsHealthMonitorImpl : public IVehicleHealthService
{
public:
  DsHealthMonitorImpl();
  ~DsHealthMonitorImpl() override;

  std::string Report() const override;
};

} // namespace demo

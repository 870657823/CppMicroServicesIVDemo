// ============================================================================
// ClimateEcu —— 空调 ECU（固件 v1.0，手动模式）
//
// OTA 演示的"被升级对象"。同时实现 cm::ManagedService：
// 云端配置（config set target_temp <值>）经 ConfigurationAdmin 推送生效，
// 对应真实车载场景的"远程配置下发"。
// ============================================================================

#include "IVehicleServices.h"
#include "xlog.h"

#include "cppmicroservices/AnyMap.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/ServiceProperties.h"
#include "cppmicroservices/ServiceRegistration.h"
#include "cppmicroservices/cm/ManagedService.hpp"

#include <iostream>
#include <memory>
#include <mutex>

namespace cm = cppmicroservices::service::cm;

namespace demo {

class ClimateEcuImpl : public IClimateService, public cm::ManagedService
{
public:
  double GetTargetTempC() const override
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_targetTempC;
  }
  void SetTargetTempC(double tempC) override
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    XLOG_INFO << "climate target temp " << m_targetTempC << " -> " << tempC;
    m_targetTempC = tempC;
  }
  std::string GetMode() const override { return "manual"; }
  std::string GetVersion() const override { return "v1.0"; }

  // CM 配置下发回调（注意：在 CM 线程池线程上执行——见规范§12，故加锁）
  void Updated(cppmicroservices::AnyMap const& properties) override
  {
    auto it = properties.find("target_temp");
    if (it == properties.end())
      return;
    try {
      double tempC = std::stod(cppmicroservices::any_cast<std::string>(it->second));
      SetTargetTempC(tempC);
      std::cout << "[空调ECU] 收到云端配置：target_temp = " << tempC << "°C\n";
      XLOG_INFO << "climate config pushed target_temp=" << tempC;
    } catch (...) {
      XLOG_WARN << "climate config ignored: target_temp not a number";
    }
  }

private:
  double m_targetTempC = 22.0; // 出厂默认目标温度
  mutable std::mutex m_mutex;
};

class ClimateEcuActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    cppmicroservices::ServiceProperties props;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 1; // V1，OTA V2 更高
    props[cppmicroservices::Constants::SERVICE_PID] = std::string("demo.climate");
    props["domain"] = std::string("cockpit"); // 座舱域

    m_registration =
      context.RegisterService<IClimateService, cm::ManagedService>(
        std::make_shared<ClimateEcuImpl>(), props);
    std::cout << "[空调ECU] 上电启动（固件 v1.0，手动模式），注册 IClimateService\n";
    XLOG_INFO << "ClimateEcu v1.0 started";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[空调ECU] 断电下线\n";
    XLOG_INFO << "ClimateEcu stopped";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ClimateEcuActivator)

// ============================================================================
// ClimateEcuV2 —— 空调 ECU（固件 v2.0，新增 auto 自动模式）
//
// OTA 演示的"新固件"：ranking=10 高于 V1 的 1。
// 装上 V2 的瞬间，中央网关自动切换到新固件提供的服务——
// 对应真实 OTA 的核心诉求：行驶中升级，功能无缝接管。
// ============================================================================

#include "IVehicleServices.h"
#include "xlog.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/ServiceProperties.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>
#include <mutex>

namespace demo {

class ClimateEcuV2Impl : public IClimateService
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
    XLOG_INFO << "climate(v2) target temp " << m_targetTempC << " -> " << tempC;
    m_targetTempC = tempC;
  }
  std::string GetMode() const override { return "auto"; }   // V2 新增：自动模式
  std::string GetVersion() const override { return "v2.0"; }

private:
  double m_targetTempC = 22.0;
  mutable std::mutex m_mutex;
};

class ClimateEcuV2Activator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    cppmicroservices::ServiceProperties props;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 10; // OTA 新固件优先接管
    props["domain"] = std::string("cockpit");

    m_registration =
      context.RegisterService<IClimateService>(
        std::make_shared<ClimateEcuV2Impl>(), props);
    std::cout << "[空调ECU-V2] 新固件激活（v2.0，自动模式），ranking=10 接管服务\n";
    XLOG_INFO << "ClimateEcu v2.0 firmware activated";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[空调ECU-V2] 断电下线\n";
    XLOG_INFO << "ClimateEcu v2.0 stopped";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ClimateEcuV2Activator)

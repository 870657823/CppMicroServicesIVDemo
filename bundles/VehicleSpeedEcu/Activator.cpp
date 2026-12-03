// ============================================================================
// VehicleSpeedEcu —— 车速 ECU（工业篇：车载 SOA）
//
// 模拟底盘域车速控制器：注册 IVehicleSpeedService 服务。
// 对照真实 SOA：ECU 上电（Bundle 启动）即对外提供能力，
// 掉电/故障（Bundle 停止/卸载）服务即刻从整车网络消失。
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

namespace demo {

/// 车速 ECU 实现。本 demo 的命令全部在 host 主线程执行，无并发访问，
/// 故无需加锁（生产代码请按服务可能被任意线程调用评估，见规范§12/§13）。
class VehicleSpeedEcuImpl : public IVehicleSpeedService
{
public:
  double GetSpeedKmh() const override { return m_speedKmh; }
  void SetSpeedKmh(double speedKmh) override
  {
    XLOG_INFO << "speed changed " << m_speedKmh << " -> " << speedKmh << " km/h";
    m_speedKmh = speedKmh;
  }

private:
  double m_speedKmh = 0.0;
};

class VehicleSpeedEcuActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    cppmicroservices::ServiceProperties props;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 1;
    props["domain"] = std::string("chassis"); // 域控属性：底盘域（供 LDAP 过滤演示）

    m_registration =
      context.RegisterService<IVehicleSpeedService>(
        std::make_shared<VehicleSpeedEcuImpl>(), props);
    std::cout << "[车速ECU] 上电启动，注册 IVehicleSpeedService\n";
    XLOG_INFO << "VehicleSpeedEcu started";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[车速ECU] 断电下线\n";
    XLOG_INFO << "VehicleSpeedEcu stopped";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::VehicleSpeedEcuActivator)

// ============================================================================
// DoorLockEcu —— 门锁 ECU（工业篇：车载 SOA）
//
// 模拟车身域门锁控制器。故障注入演示的主角：
// uninstall DoorLockEcu 模拟 ECU 掉线，网关降级运行；install 后恢复。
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

class DoorLockEcuImpl : public IDoorLockService
{
public:
  bool IsLocked() const override { return m_locked; }
  void SetLocked(bool locked) override
  {
    XLOG_INFO << "door lock " << (m_locked ? "locked" : "unlocked") << " -> "
              << (locked ? "locked" : "unlocked");
    m_locked = locked;
  }

private:
  bool m_locked = false; // 出厂默认解锁
};

class DoorLockEcuActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    cppmicroservices::ServiceProperties props;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 1;
    props["domain"] = std::string("body"); // 车身域

    m_registration =
      context.RegisterService<IDoorLockService>(
        std::make_shared<DoorLockEcuImpl>(), props);
    std::cout << "[门锁ECU] 上电启动，注册 IDoorLockService\n";
    XLOG_INFO << "DoorLockEcu started";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[门锁ECU] 断电下线\n";
    XLOG_WARN << "DoorLockEcu offline (fault injection)";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::DoorLockEcuActivator)

// ============================================================================
// CentralGateway —— 中央网关 Activator
//
// 职责：打开车速 ECU 追踪器（节点管理），注册车辆命令（白板模式）。
// 对应真实车载 SOA 中的"中央网关/区域控制器"角色。
// ============================================================================

#include "ICommand.h"
#include "VehicleCommands.h"
#include "VehicleTracker.h"
#include "xlog.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/ServiceProperties.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>
#include <vector>

namespace demo {

class CentralGatewayActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[中央网关] 启动——注册车辆命令，开始节点管理\n";
    XLOG_INFO << "central gateway started";

    // 节点管理：跟踪车速 ECU 的上下线（演示网关在动态网络中的感知能力）
    m_tracker = new VehicleTracker(context);
    m_tracker->Open();

    // 白板命令：与 host 内建命令同一通道；注册句柄保存下来，Stop 时逐个注销
    RegisterVehicleCommands(context,
      [this, &context](std::shared_ptr<ICommand> cmd, std::string const& name, std::string const& usage) {
        cppmicroservices::ServiceProperties props;
        props[kCommandNameProp] = name;
        props[kCommandUsageProp] = usage;
        m_registrations.push_back(context.RegisterService<ICommand>(cmd, props));
      });
  }

  void Stop(cppmicroservices::BundleContext context) override
  {
    std::cout << "[中央网关] 停止\n";
    XLOG_INFO << "central gateway stopped";
    m_tracker->Close();
    delete m_tracker;
    m_tracker = nullptr;
    for (auto& reg : m_registrations)
      reg.Unregister();
    m_registrations.clear();
  }

private:
  VehicleTracker* m_tracker = nullptr;
  std::vector<cppmicroservices::ServiceRegistrationU> m_registrations;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::CentralGatewayActivator)

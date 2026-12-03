// ============================================================================
// GreeterProviderV2 —— 知识点②：热升级的"新版实现"
//
// 与 V1 实现同一接口 IGreeter，但服务属性 version=2、service.ranking=10。
// 当 V1、V2 同时在服务注册表中时，消费方（ServiceTracker / GetServiceReference）
// 自动优先使用 ranking 更高的 V2 —— 不需要停掉 V1，也不需要重启进程。
// 这就是 OSGi 式"版本并存 + 按优先级切换"的热升级语义。
// ============================================================================

#include "IGreeter.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>

namespace demo {

/// IGreeter 的 V2 实现。问候语带 "V2" 标识，切换发生时肉眼可辨。
class GreeterV2 : public IGreeter
{
public:
  std::string Greet(std::string const& name) override
  {
    return "您好，" + name + "！（来自 GreeterProviderV2 · 全新实现）";
  }
};

class GreeterProviderV2Activator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[GreeterProviderV2] Activator::Start —— 注册 IGreeter 服务"
              << "（属性: version=2, service.ranking=10，高于 V1 的 1）\n";

    cppmicroservices::ServiceProperties props;
    props["version"] = 2;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 10;

    m_registration = context.RegisterService<IGreeter>(std::make_shared<GreeterV2>(), props);
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[GreeterProviderV2] Activator::Stop —— 注销 IGreeter 服务\n";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::GreeterProviderV2Activator)

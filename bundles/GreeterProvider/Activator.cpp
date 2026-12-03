// ============================================================================
// GreeterProvider —— 知识点①：服务注册
//
// 演示：
//   - BundleActivator 的 Start/Stop 回调时机（Bundle 状态机 ACTIVE/STOPPING 时触发）；
//   - BundleContext::RegisterService<T> 注册服务，并附带【服务属性】；
//   - 服务属性 version / service.ranking 是后续 LDAP 过滤与热升级演示的基础。
// ============================================================================

#include "IGreeter.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>

namespace demo {

/// IGreeter 的 V1 实现。问候语带 "V1" 标识，便于在热升级演示中区分版本。
class GreeterV1 : public IGreeter
{
public:
  std::string Greet(std::string const& name) override
  {
    return "你好，" + name + "！（来自 GreeterProvider V1）";
  }
};

class GreeterProviderActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[GreeterProvider] Activator::Start —— 注册 IGreeter 服务"
              << "（属性: version=1, service.ranking=1）\n";

    // 服务属性必须是具体类型：ranking 用 int（写成字符串会导致排序失效）。
    // 消费方可以用 LDAP 表达式按这些属性过滤，例如 "(version>=2)"。
    cppmicroservices::ServiceProperties props;
    props["version"] = 1;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 1;

    m_registration = context.RegisterService<IGreeter>(std::make_shared<GreeterV1>(), props);
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    // Bundle 停止时框架本来也会注销该 Bundle 的全部服务；
    // 这里显式 Unregister 是为了让"服务下线"的时刻与 Stop 回调在日志中严格对应。
    std::cout << "[GreeterProvider] Activator::Stop —— 注销 IGreeter 服务\n";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

// 每个带 Activator 的 Bundle 必须用此宏导出 Activator 类，
// 框架在 Start 时通过它创建 Activator 实例。
CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::GreeterProviderActivator)

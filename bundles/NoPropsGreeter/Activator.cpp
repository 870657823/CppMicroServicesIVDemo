// 回归测试专用 Bundle：故意注册一个不带任何服务属性的 IGreeter。
// 服务属性是可选的——消费方必须能容忍属性缺失（空 Any），
// 这个 Bundle 就是用来验证这一点的。
#include "IGreeter.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>

namespace demo {

class NoPropsGreeter : public IGreeter
{
public:
  std::string Greet(std::string const& name) override
  {
    return name + "，你好（无属性实现）";
  }
};

class NoPropsGreeterActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    // 注意：没有 version、没有 service.ranking —— 完全不带属性注册
    m_registration = context.RegisterService<IGreeter>(std::make_shared<NoPropsGreeter>());
    std::cout << "[NoPropsGreeter] 已注册不带任何属性的 IGreeter\n";
  }

  void Stop(cppmicroservices::BundleContext) override { m_registration.Unregister(); }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::NoPropsGreeterActivator)

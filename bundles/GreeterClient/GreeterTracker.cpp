#include "GreeterTracker.h"

#include "cppmicroservices/Constants.h"

#include <iostream>

namespace demo {

GreeterTracker::GreeterTracker(cppmicroservices::BundleContext context)
  : ServiceTracker(context)
{}

std::shared_ptr<IGreeter> GreeterTracker::AddingService(
  cppmicroservices::ServiceReference<IGreeter> const& reference)
{
  // 读取服务属性做展示：ranking 决定多个实现并存时谁被优先使用。
  auto ranking = reference.GetProperty(cppmicroservices::Constants::SERVICE_RANKING);
  auto version = reference.GetProperty("version");
  std::cout << "[GreeterClient] 服务上线：IGreeter (ranking=" << ranking.ToString()
            << ", version=" << version.ToString()
            << ")，来自 " << reference.GetBundle().GetSymbolicName() << "\n";

  // 调用基类实现完成真正的"取用服务"（内部即 GetService + 引用计数）。
  return ServiceTracker::AddingService(reference);
}

void GreeterTracker::RemovedService(cppmicroservices::ServiceReference<IGreeter> const& reference,
                                    std::shared_ptr<IGreeter> const& tracked)
{
  std::cout << "[GreeterClient] 服务下线：来自 "
            << reference.GetBundle().GetSymbolicName() << " 的 IGreeter\n";
  ServiceTracker::RemovedService(reference, tracked);
}

} // namespace demo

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
  // 注意：服务属性是可选的！属性缺失时 GetProperty 返回空 Any，
  // 空 Any 调 ToString() 会抛异常（异常会穿过框架的事件派发，变成 FrameworkError）——
  // 所以必须先判 Empty()。可用 bundles/NoPropsGreeter 复现该场景。
  auto ranking = reference.GetProperty(cppmicroservices::Constants::SERVICE_RANKING);
  auto version = reference.GetProperty("version");
  std::cout << "[GreeterClient] 服务上线：IGreeter (ranking="
            << (ranking.Empty() ? std::string("<无>") : ranking.ToString())
            << ", version=" << (version.Empty() ? std::string("<无>") : version.ToString())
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

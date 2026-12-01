#pragma once

#include "IGreeter.h"

#include "cppmicroservices/ServiceTracker.h"

#include <memory>

namespace demo {

/**
 * IGreeter 服务追踪器 —— 知识点③的核心。
 *
 * 为什么需要 ServiceTracker？
 *   直接 GetServiceReference/GetService 拿到的是"此刻"的快照，
 *   服务随时可能因 Bundle 停止/卸载而失效。ServiceTracker 持续监听
 *   服务注册表：服务出现 → AddingService 回调；消失 → RemovedService 回调。
 *   多个实现并存时，GetService() 自动返回 ranking 最高者（热升级的关键）。
 */
class GreeterTracker : public cppmicroservices::ServiceTracker<IGreeter>
{
public:
  explicit GreeterTracker(cppmicroservices::BundleContext context);

protected:
  /// 新的 IGreeter 服务上线时回调；返回值会被框架缓存为"被追踪对象"。
  std::shared_ptr<IGreeter> AddingService(
    cppmicroservices::ServiceReference<IGreeter> const& reference) override;

  /// 服务下线时回调（Bundle 停止/卸载都会触发）。
  void RemovedService(cppmicroservices::ServiceReference<IGreeter> const& reference,
                      std::shared_ptr<IGreeter> const& tracked) override;
};

} // namespace demo

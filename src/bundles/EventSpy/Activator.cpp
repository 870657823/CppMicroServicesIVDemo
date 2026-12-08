// EventSpy —— 事件监视器：监听并打印全部 Bundle/Service/Framework 事件。
// 注意：监听器只能收到注册之后的事件。

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/BundleEvent.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/FrameworkEvent.h"
#include "cppmicroservices/ListenerToken.h"
#include "cppmicroservices/ServiceEvent.h"

#include <iostream>
#include <vector>

namespace demo {

namespace {

std::string BundleEventToChinese(cppmicroservices::BundleEvent::Type t)
{
  using T = cppmicroservices::BundleEvent;
  switch (t) {
  case T::BUNDLE_INSTALLED:   return "已安装";
  case T::BUNDLE_RESOLVED:    return "已解析";
  case T::BUNDLE_STARTING:    return "启动中";      // Activator::Start 之前
  case T::BUNDLE_STARTED:     return "已启动";      // Activator::Start 之后
  case T::BUNDLE_STOPPING:    return "停止中";      // Activator::Stop 之前
  case T::BUNDLE_STOPPED:     return "已停止";
  case T::BUNDLE_UNRESOLVED:  return "解析失效";
  case T::BUNDLE_UPDATED:     return "已更新";
  case T::BUNDLE_UNINSTALLED: return "已卸载";
  case T::BUNDLE_LAZY_ACTIVATION: return "延迟激活";
  default:                    return "未知Bundle事件";
  }
}

std::string ServiceEventToChinese(cppmicroservices::ServiceEvent::Type t)
{
  using T = cppmicroservices::ServiceEvent;
  switch (t) {
  case T::SERVICE_REGISTERED:        return "服务已注册";
  case T::SERVICE_MODIFIED:          return "服务属性已修改";
  case T::SERVICE_UNREGISTERING:     return "服务注销中";   // 此时还能拿到服务
  case T::SERVICE_MODIFIED_ENDMATCH: return "服务修改后不再匹配过滤条件";
  default:                           return "未知服务事件";
  }
}

std::string FrameworkEventToChinese(cppmicroservices::FrameworkEvent::Type t)
{
  using T = cppmicroservices::FrameworkEvent;
  switch (t) {
  case T::FRAMEWORK_STARTED:        return "框架已启动";
  case T::FRAMEWORK_ERROR:          return "框架错误";
  case T::FRAMEWORK_WARNING:        return "框架警告";
  case T::FRAMEWORK_INFO:           return "框架信息";
  case T::FRAMEWORK_STOPPED:        return "框架已停止";
  case T::FRAMEWORK_STOPPED_UPDATE: return "框架已停止(等待更新)";
  case T::FRAMEWORK_WAIT_TIMEDOUT:  return "框架等待超时";
  default:                          return "未知框架事件";
  }
}

} // namespace

class EventSpyActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[EventSpy] 注册三类事件监听器\n";

    m_tokens.push_back(context.AddBundleListener([](cppmicroservices::BundleEvent const& e) {
      std::cout << "  [事件·Bundle] " << e.GetBundle().GetSymbolicName() << " -> "
                << BundleEventToChinese(e.GetType()) << "\n";
    }));

    m_tokens.push_back(context.AddServiceListener([](cppmicroservices::ServiceEvent const& e) {
      std::cout << "  [事件·Service] " << ServiceEventToChinese(e.GetType()) << "  接口="
                << e.GetServiceReference().GetProperty(cppmicroservices::Constants::OBJECTCLASS).ToString()
                << "  来自=" << e.GetServiceReference().GetBundle().GetSymbolicName() << "\n";
    }));

    m_tokens.push_back(context.AddFrameworkListener([](cppmicroservices::FrameworkEvent const& e) {
      std::cout << "  [事件·Framework] " << FrameworkEventToChinese(e.GetType()) << " 相关="
                << e.GetBundle().GetSymbolicName() << "\n";
    }));
  }

  void Stop(cppmicroservices::BundleContext context) override
  {
    for (auto& token : m_tokens)
      context.RemoveListener(std::move(token));
    m_tokens.clear();
  }

private:
  std::vector<cppmicroservices::ListenerToken> m_tokens;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::EventSpyActivator)

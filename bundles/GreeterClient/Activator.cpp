// ============================================================================
// GreeterClient —— 知识点③：服务消费
//
// 演示：
//   - ServiceTracker 持续跟踪 IGreeter 服务（见 GreeterTracker.h 注释）；
//   - GetServiceReferences<T>(ldapFilter) 用 LDAP 表达式按服务属性过滤。
// ============================================================================

#include "GreeterTracker.h"
#include "IGreeter.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"

#include <iostream>

namespace demo {

class GreeterClientActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[GreeterClient] Activator::Start —— 打开 ServiceTracker 跟踪 IGreeter\n";

    // ---- 演示：LDAP 过滤查询 ----
    // LDAP 过滤语法（OSGi 标准子集）：
    //   (version>=1)                属性比较
    //   (&(a=1)(b>=2))              与
    //   (|(a=1)(b=2))               或
    //   (!(a=1))                    非
    // 这里查所有 version>=1 的 IGreeter 实现（V1、V2、DS 版都会命中）。
    auto refs = context.GetServiceReferences<IGreeter>("(version>=1)");
    std::cout << "[GreeterClient] LDAP 查询 \"(version>=1)\" 命中 " << refs.size()
              << " 个 IGreeter 服务\n";

    // ---- 打开追踪器：此后服务上下线都会收到回调 ----
    m_tracker = new GreeterTracker(context);
    m_tracker->Open();
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[GreeterClient] Activator::Stop —— 关闭 ServiceTracker\n";
    m_tracker->Close();
    delete m_tracker;
    m_tracker = nullptr;
  }

private:
  GreeterTracker* m_tracker = nullptr;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::GreeterClientActivator)

// ============================================================================
// ConfiguredGreeter —— 知识点⑥：配置管理（Configuration Admin）
//
// OSGi 的配置模型（Cm 即 Configuration Management）：
//   - ManagedService：想接收配置的组件实现此接口，注册时带 service.pid 属性；
//   - ConfigurationAdmin：配置中心。任何 Bundle 通过它增删改配置，
//     配置变化后由 CM 运行时异步推送给对应 pid 的 ManagedService::Updated()。
//   - 效果：运行中改配置，业务组件即时生效——不重启、不重装、不重新编译。
//
// 本插件同时实现两个接口（IGreeter + cm::ManagedService），
// 用一次 RegisterService<IGreeter, cm::ManagedService> 注册同一个对象。
// ============================================================================

#include "IGreeter.h"

#include "cppmicroservices/AnyMap.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/ServiceRegistration.h"
#include "cppmicroservices/cm/ManagedService.hpp"

#include <iostream>
#include <memory>
#include <mutex>
#include <string>


// CM 接口实际位于 cppmicroservices::service::cm 命名空间（3.8 版本现状），
// 起个别名让代码更贴近文档中的 "cm::" 写法。
namespace cm = cppmicroservices::service::cm;

namespace demo {

class ConfigurableGreeterImpl : public IGreeter, public cm::ManagedService
{
public:
  // ---- IGreeter ----
  std::string Greet(std::string const& name) override
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return "[可配置] " + m_greeting + "，" + name + "！（问候语可在运行时用 config set 修改）";
  }

  // ---- cm::ManagedService ----
  // ConfigurationAdmin 推送配置时回调。注意：回调发生在 CM 的线程池线程上，
  // 与调用 config set 的线程不是同一个——所以成员变量需要加锁。
  void Updated(cppmicroservices::AnyMap const& properties) override
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = properties.find("greeting");
    if (it != properties.end()) {
      m_greeting = cppmicroservices::any_cast<std::string>(it->second);
      std::cout << "[ConfiguredGreeter] Updated 收到新配置：greeting = " << m_greeting << "\n";
    } else {
      std::cout << "[ConfiguredGreeter] Updated 收到配置，但没有 greeting 键，保持现状\n";
    }
  }

private:
  std::string m_greeting = "你好"; // 默认问候语（未被配置时使用）
  std::mutex m_mutex;
};

class ConfiguredGreeterActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    // 同一对象注册为两个接口：IGreeter（供 greet 调用）+
    // cm::ManagedService（供 ConfigurationAdmin 发现）。service.pid 是
    // ManagedService 的"配置地址"，host 的 config set 按它投递。
    cppmicroservices::ServiceProperties props;
    props[cppmicroservices::Constants::SERVICE_RANKING] = 5; // 高于 V1 的 1，装上后 greet 自动切换过来
    props[cppmicroservices::Constants::SERVICE_PID] = std::string("demo.configuredgreeter");
    props["version"] = 1;

    m_registration =
      context.RegisterService<IGreeter, cm::ManagedService>(
        std::make_shared<ConfigurableGreeterImpl>(), props);
    std::cout << "[ConfiguredGreeter] Activator::Start —— 已注册 IGreeter + "
                 "ManagedService（pid=demo.configuredgreeter）\n";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[ConfiguredGreeter] Activator::Stop —— 注销服务\n";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ConfiguredGreeterActivator)

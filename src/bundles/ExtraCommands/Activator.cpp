// ExtraCommands —— 白板模式样例：注册 echo 命令（命令即 ICommand 服务，可热插拔）。

#include "ICommand.h"

#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/ServiceProperties.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <iostream>
#include <memory>

namespace demo {
namespace {

/// echo <文本>：最简单的插件命令
class EchoCommand : public ICommand
{
public:
  void Execute(std::string const& args) override
  {
    std::cout << "[echo·来自插件] " << args << "\n";
  }
};

class ExtraCommandsActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    // 注册命令 = 注册带元数据属性的 ICommand 服务，与内建命令同一条通道
    cppmicroservices::ServiceProperties echoProps;
    echoProps[kCommandNameProp] = std::string("echo");
    echoProps[kCommandUsageProp] = std::string("echo <文本> —— 回显文本（来自 ExtraCommands 插件）");
    m_echo = context.RegisterService<ICommand>(std::make_shared<EchoCommand>(), echoProps);

    std::cout << "[ExtraCommands] 已注册命令: echo（输入 help 可见）\n";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[ExtraCommands] Activator::Stop —— 注销命令 echo\n";
    m_echo.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_echo;
};

} // namespace
} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ExtraCommandsActivator)

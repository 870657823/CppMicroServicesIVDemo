// ============================================================================
// ExtraCommands —— 知识点：白板模式（Whiteboard Pattern）
//
// host 的命令中心不认识任何具体命令，它只查服务注册表里的 ICommand 服务。
// 本插件注册 echo 命令：
//   echo <文本>      —— 原样回显
//
// 教学要点：把这个 DLL 在运行中 install 进 host，help 立刻多一条命令；
// uninstall 后命令立即消失。host 从头到尾不知道本插件的存在——
// 这就是"白板模式"：画板（服务注册表）在中间，谁都可以往上贴东西，
// 谁都可以读，贴上和撕下的瞬间所有人立即可见。
// ============================================================================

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

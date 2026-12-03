// ============================================================================
// ExtraCommands —— 知识点⑧：白板模式（Whiteboard Pattern）
//
// host 的命令中心不认识任何具体命令，它只查服务注册表里的 ICommand 服务。
// 本插件注册两个新命令：
//   echo <文本>      —— 原样回显
//   greetall <名字>  —— 调用【所有】 IGreeter 实现（对比 greet 只调最优者）
//
// 教学要点：把这个 DLL 在运行中 install 进 host，help 立刻多两条命令；
// uninstall 后命令立即消失。host 从头到尾不知道本插件的存在——
// 这就是"白板模式"：画板（服务注册表）在中间，谁都可以往上贴东西，
// 谁都可以读，贴上和撕下的瞬间所有人立即可见。
// ============================================================================

#include "ICommand.h"
#include "IGreeter.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/Constants.h"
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

/// greetall <名字>：调用所有 IGreeter 实现（演示复数版服务查询）
class GreetAllCommand : public ICommand
{
public:
  explicit GreetAllCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    std::string const name = args.empty() ? "世界" : args;
    // 复数版：拿到注册表里【全部】 IGreeter，不做任何筛选
    auto refs = m_ctx.GetServiceReferences<IGreeter>();
    if (refs.empty()) {
      std::cout << "[greetall] 当前没有任何 IGreeter 实现在场\n";
      return;
    }
    std::cout << "[greetall] 共找到 " << refs.size() << " 个 IGreeter 实现，逐个调用：\n";
    for (auto const& ref : refs) {
      auto greeter = m_ctx.GetService(ref);
      if (greeter) {
        auto ranking = ref.GetProperty(cppmicroservices::Constants::SERVICE_RANKING);
        std::cout << "  <- " << ref.GetBundle().GetSymbolicName()
                  << " (ranking=" << (ranking.Empty() ? std::string("<无>") : ranking.ToString())
                  << "): " << greeter->Greet(name) << "\n";
      }
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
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

    cppmicroservices::ServiceProperties greetAllProps;
    greetAllProps[kCommandNameProp] = std::string("greetall");
    greetAllProps[kCommandUsageProp] =
      std::string("greetall <名字> —— 调用所有 IGreeter 实现（来自 ExtraCommands 插件）");
    m_greetAll =
      context.RegisterService<ICommand>(std::make_shared<GreetAllCommand>(context), greetAllProps);

    std::cout << "[ExtraCommands] 已注册命令: echo, greetall（输入 help 可见）\n";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[ExtraCommands] Activator::Stop —— 注销命令 echo, greetall\n";
    m_echo.Unregister();
    m_greetAll.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_echo;
  cppmicroservices::ServiceRegistrationU m_greetAll;
};

} // namespace
} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ExtraCommandsActivator)

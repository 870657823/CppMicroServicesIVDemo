// ============================================================================
// host —— CppMicroServices 学习用交互式宿主程序
//
// 职责（对照框架概念）：
//   1. 创建并启动 Framework（整个进程只有一个框架实例，相当于 OSGi 的"系统"）；
//   2. 把 compendium 运行时 Bundle（配置管理、声明式服务、日志）装进框架；
//   3. 扫描 plugins 目录，自动安装并启动所有演示插件（Bundle）；
//   4. 注册内建命令，进入命令循环 —— 进程全程不退出，动态操作 Bundle（热插拔）。
//
// 注意：host 本身不认识任何具体命令！命令统一走"命令中心"，
// 即服务注册表里的 ICommand 服务（白板模式，见 Commands.cpp 与
// bundles/ExtraCommands —— 插件也能注册命令）。
//
// host 本身不是 Bundle：它通过框架（系统 Bundle）的 BundleContext 操作一切。
// ============================================================================

#include "CommandCenter.h"
#include "Commands.h"
#include "Console.h"
#include "Platform.h"
#include "xlog.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/BundleEvent.h"
#include "cppmicroservices/Framework.h"
#include "cppmicroservices/FrameworkEvent.h"
#include "cppmicroservices/FrameworkFactory.h"
#include "cppmicroservices/ServiceEvent.h"

#include <io.h>

#include <iostream>
#include <streambuf>
#include <string>


namespace {

/// 框架内部日志转发器：把 NewFramework 的 ostream 通道逐行转进 xlog，
/// 让框架日志也进入统一格式（微秒时间/线程名/全局序号/单一日志文件）。
/// 注意 file 字段固定为 "framework"——ostream 通道拿不到框架侧的真实源码位置。
class FrameworkLogBuf : public std::streambuf
{
protected:
  int overflow(int c) override
  {
    if (c == '\n') {
      if (!m_line.empty())
        xlog::Write(xlog::Level::kDebug, "framework", 0, m_line);
      m_line.clear();
    } else {
      m_line += static_cast<char>(c);
    }
    return c;
  }

private:
  std::string m_line;
};

} // namespace

int main()
{
  // 控制台切到 UTF-8，保证中文输出不乱码（平台实现见 PlatformWindows.cpp）
  demo::SetupConsoleUtf8();

  // 0. 先初始化日志系统（需求 1：logs/<app>.<hostname>.log），
  //    框架的内部日志经转发器也会进入这个文件（需求 11：单一文件）。
  xlog::Init("cmsdemo", demo::ExeDir() + "\\logs");
  xlog::SetCurrentThreadName("main");

  demo::PrintBanner();

  // 1. 创建框架。第二个参数是框架内部日志的 ostream 出口——
  //    这里接自定义 streambuf 转发进 xlog（替代原 compendium 的 LogService 方案）。
  FrameworkLogBuf fwLogBuf;
  std::ostream fwLog(&fwLogBuf);
  cppmicroservices::Framework framework = cppmicroservices::FrameworkFactory().NewFramework(cppmicroservices::FrameworkConfiguration(), &fwLog);
  try {
    framework.Start();
  } catch (std::exception const& e) {
    std::cerr << "框架启动失败: " << e.what() << "\n";
    xlog::Shutdown();
    return 1;
  }
  std::cout << "[框架] Framework 已启动（系统 Bundle: " << framework.GetSymbolicName() << "）\n";
  XLOG_INFO << "framework started";

  cppmicroservices::BundleContext ctx = framework.GetBundleContext();

  // 2. 安装 compendium 运行时 Bundle：配置管理(CM)、声明式服务(SCR)。
  //    注意：原日志服务（log_service/LogServiceImpl）已被本项目的 xlog 替代，不再装载。
  {
    demo::PrintSection("装载 compendium 运行时 Bundle");
    std::vector<std::string> runtimeDlls;
    for (auto const* prefix : { "ConfigurationAdmin", "DeclarativeServices" })
      for (auto& p : demo::FindDllsByPrefix(demo::ExeDir(), prefix))
        runtimeDlls.push_back(std::move(p));
    if (runtimeDlls.empty())
      std::cout << "[警告] 未找到 compendium 运行时 DLL，配置管理/声明式服务演示将不可用\n";
    demo::InstallAndStart(ctx, runtimeDlls);
  }

  // 3. 扫描 plugins 目录，自动安装并启动全部演示插件。
  {
    demo::PrintSection("扫描 plugins 目录");
    auto pluginDlls = demo::FindDllsByPrefix(demo::ExeDir() + "\\plugins", "");
    if (pluginDlls.empty())
      std::cout << "（plugins 目录为空，可用 install 命令手动安装插件）\n";
    demo::InstallAndStart(ctx, pluginDlls);
  }

  // 4. host 自带的一对简单事件监听（EventSpy 插件会做更完整的演示）。
  //    注意注册时机在初始装载之后——监听器只能看到注册之后发生的事件。
  ctx.AddBundleListener([](cppmicroservices::BundleEvent const& e) {
    std::cout << "[host监听] Bundle 事件: " << e.GetBundle().GetSymbolicName() << "\n";
  });
  ctx.AddServiceListener([](cppmicroservices::ServiceEvent const& e) {
    std::cout << "[host监听] Service 事件，来源 Bundle: "
              << e.GetServiceReference().GetBundle().GetSymbolicName() << "\n";
  });

  // 5. 注册内建命令（每个命令都是服务注册表里的一个 ICommand 服务），
  //    然后进入命令循环：DispatchCommand 按命令名查服务并执行。
  demo::RegisterBuiltinCommands(ctx);

  bool const interactive = _isatty(_fileno(stdin)) != 0;
  std::string line;
  for (;;) {
    std::cout << "\ncms> " << std::flush;
    if (!std::getline(std::cin, line))
      break;
    if (!interactive)
      std::cout << line << "\n"; // 管道/脚本模式回显命令，让输出可读、可断言
    if (!demo::DispatchCommand(ctx, line))
      break; // quit
  }

  std::cout << "\n[框架] 正在停止 Framework（所有 Bundle 将收到 Stop 回调）...\n";
  XLOG_INFO << "framework stopping";
  framework.Stop();
  framework.WaitForStop(std::chrono::milliseconds::zero());
  std::cout << "[框架] 已停止，再见。\n";
  XLOG_INFO << "framework stopped";
  xlog::Shutdown();
  return 0;
}

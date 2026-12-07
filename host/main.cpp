// host —— 交互式宿主：启动框架 → 装载 compendium（CM/SCR）→ 扫描 plugins → 命令循环。
// host 不是 Bundle，用系统 Bundle 的 BundleContext 操作一切；
// 命令全部走命令中心（ICommand 服务），host 不认识任何具体命令。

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

/// 框架内部日志（ostream 通道）逐行转发进 xlog。
/// file 字段固定为 "framework"——该通道拿不到框架侧的真实源码位置。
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
  // 控制台切 UTF-8（Windows 控制台默认 GBK 会乱码）
  demo::SetupConsoleUtf8();

  xlog::Init("cmsdemo", demo::ExeDir() + "\\logs");
  xlog::SetCurrentThreadName("main");

  demo::PrintBanner();

  // 框架内部日志的 ostream 出口接转发器进 xlog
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

  {
    demo::PrintSection("扫描 plugins 目录");
    auto pluginDlls = demo::FindDllsByPrefix(demo::ExeDir() + "\\plugins", "");
    if (pluginDlls.empty())
      std::cout << "（plugins 目录为空，可用 install 命令手动安装插件）\n";
    demo::InstallAndStart(ctx, pluginDlls);
  }

  // host 自带的简单事件监听（EventSpy 做完整演示）。
  // 监听器只能看到注册之后发生的事件。
  ctx.AddBundleListener([](cppmicroservices::BundleEvent const& e) {
    std::cout << "[host监听] Bundle 事件: " << e.GetBundle().GetSymbolicName() << "\n";
  });
  ctx.AddServiceListener([](cppmicroservices::ServiceEvent const& e) {
    std::cout << "[host监听] Service 事件，来源 Bundle: "
              << e.GetServiceReference().GetBundle().GetSymbolicName() << "\n";
  });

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

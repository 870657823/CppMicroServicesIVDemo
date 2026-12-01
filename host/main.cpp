// ============================================================================
// host —— CppMicroServices 学习用交互式宿主程序
//
// 职责（对照框架概念）：
//   1. 创建并启动 Framework（整个进程只有一个框架实例，相当于 OSGi 的"系统"）；
//   2. 把 compendium 运行时 Bundle（配置管理、声明式服务、日志）装进框架；
//   3. 扫描 plugins 目录，自动安装并启动所有演示插件（Bundle）；
//   4. 提供交互式命令行，在【进程不退出】的前提下动态操作 Bundle —— 热插拔。
//
// host 本身不是 Bundle：它通过框架（系统 Bundle）的 BundleContext 操作一切。
// ============================================================================

#include "Console.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/BundleEvent.h"
#include "cppmicroservices/Framework.h"
#include "cppmicroservices/FrameworkEvent.h"
#include "cppmicroservices/FrameworkFactory.h"
#include "cppmicroservices/ServiceEvent.h"

#include <windows.h>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace cppmicroservices;

namespace {

/// 取 host.exe 所在目录（不用相对路径，保证从任何工作目录启动都能找到插件）。
std::string ExeDir()
{
  char buf[MAX_PATH] = { 0 };
  GetModuleFileNameA(nullptr, buf, MAX_PATH);
  return fs::path(buf).parent_path().string();
}

/// 在目录中按文件名前缀查找 DLL（兼容 Debug 构建的 "d" 后缀与版本号，
/// 例如前缀 "ConfigurationAdmin" 能匹配 "ConfigurationAdmin1d.dll"）。
std::vector<std::string> FindDllsByPrefix(std::string const& dir, std::string const& prefix)
{
  std::vector<std::string> result;
  if (!fs::exists(dir))
    return result;
  for (auto const& entry : fs::directory_iterator(dir)) {
    auto const name = entry.path().filename().string();
    if (name.rfind(prefix, 0) == 0 && entry.path().extension() == ".dll")
      result.push_back(entry.path().string());
  }
  return result;
}

/// 安装一组 DLL 并逐个 Start，打印每个 Bundle 的状态迁移。
void InstallAndStart(BundleContext ctx, std::vector<std::string> const& dllPaths)
{
  for (auto const& path : dllPaths) {
    try {
      // InstallBundles 只"安装"（INSTALLED），不会自动启动——这是热插拔语义的关键：
      // 安装与激活是两个独立的生命周期阶段。
      auto bundles = ctx.InstallBundles(path);
      for (auto& bundle : bundles) {
        std::cout << "[安装] " << bundle.GetSymbolicName() << " (id=" << bundle.GetBundleId()
                  << ") 状态=" << demo::StateToChinese(bundle.GetState()) << "\n";
        bundle.Start();
        std::cout << "[启动] " << bundle.GetSymbolicName() << " 状态="
                  << demo::StateToChinese(bundle.GetState()) << "\n";
      }
    } catch (std::exception const& e) {
      std::cout << "[错误] 安装 " << path << " 失败: " << e.what() << "\n";
    }
  }
}

void PrintHelp()
{
  std::cout << "可用命令：\n"
            << "  list              列出所有 Bundle（ID/符号名/生命周期状态/文件位置）\n"
            << "  help              显示本帮助\n"
            << "  quit              停止框架并退出\n";
}

/// 交互式命令循环。后续任务在此函数中增加新命令分支。
void RunCommandLoop(BundleContext ctx)
{
  std::string line;
  for (;;) {
    std::cout << "\ncms> " << std::flush;
    if (!std::getline(std::cin, line))
      break;
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;
    if (cmd.empty())
      continue;

    if (cmd == "list") {
      demo::PrintSection("已安装的 Bundle");
      for (auto const& b : ctx.GetBundles()) {
        std::cout << "  id=" << b.GetBundleId() << "  " << b.GetSymbolicName()
                  << "  状态=" << demo::StateToChinese(b.GetState()) << "\n"
                  << "        位置: " << b.GetLocation() << "\n";
      }
    } else if (cmd == "help") {
      PrintHelp();
    } else if (cmd == "quit") {
      break;
    } else {
      std::cout << "未知命令: " << cmd << "（输入 help 查看可用命令）\n";
    }
  }
}

} // namespace

int main()
{
  // 控制台切到 UTF-8，保证中文输出不乱码（源文件与字面量由 CMake 的 /utf-8 保证）
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  demo::PrintBanner();

  // 1. 创建框架。第二个参数把框架内部日志导入 std::cout，
  //    学习时能直接看到框架在做什么（这就是本项目的"日志可见性"演示之一）。
  Framework framework = FrameworkFactory().NewFramework(FrameworkConfiguration(), &std::cout);
  try {
    framework.Start();
  } catch (std::exception const& e) {
    std::cerr << "框架启动失败: " << e.what() << "\n";
    return 1;
  }
  std::cout << "[框架] Framework 已启动（系统 Bundle: " << framework.GetSymbolicName() << "）\n";

  BundleContext ctx = framework.GetBundleContext();

  // 2. 安装 compendium 运行时 Bundle：配置管理(CM)、声明式服务(SCR)、日志服务。
  //    它们也是普通 Bundle——CppMicroServices 的高级能力本身就用 Bundle 机制实现。
  {
    demo::PrintSection("装载 compendium 运行时 Bundle");
    std::vector<std::string> runtimeDlls;
    for (auto const* prefix : { "ConfigurationAdmin", "DeclarativeServices", "LogService" })
      for (auto& p : FindDllsByPrefix(ExeDir(), prefix))
        runtimeDlls.push_back(std::move(p));
    if (runtimeDlls.empty())
      std::cout << "[警告] 未找到 compendium 运行时 DLL，配置管理/声明式服务演示将不可用\n";
    InstallAndStart(ctx, runtimeDlls);
  }

  // 3. 扫描 plugins 目录，自动安装并启动全部演示插件。
  {
    demo::PrintSection("扫描 plugins 目录");
    auto pluginDlls = FindDllsByPrefix(ExeDir() + "\\plugins", "");
    if (pluginDlls.empty())
      std::cout << "（plugins 目录为空，可用 install 命令手动安装插件）\n";
    InstallAndStart(ctx, pluginDlls);
  }

  // 4. host 自带的一对简单事件监听（EventSpy 插件会做更完整的演示）。
  //    注意注册时机在初始装载之后——监听器只能看到注册之后发生的事件。
  ctx.AddBundleListener([](BundleEvent const& e) {
    std::cout << "[host监听] Bundle 事件: " << e.GetBundle().GetSymbolicName() << "\n";
  });
  ctx.AddServiceListener([](ServiceEvent const& e) {
    std::cout << "[host监听] Service 事件，来源 Bundle: "
              << e.GetServiceReference().GetBundle().GetSymbolicName() << "\n";
  });

  // 5. 进入命令循环；quit 后停止框架（所有 Bundle 依序停止）。
  RunCommandLoop(ctx);

  std::cout << "\n[框架] 正在停止 Framework（所有 Bundle 将收到 Stop 回调）...\n";
  framework.Stop();
  framework.WaitForStop(std::chrono::milliseconds::zero());
  std::cout << "[框架] 已停止，再见。\n";
  return 0;
}

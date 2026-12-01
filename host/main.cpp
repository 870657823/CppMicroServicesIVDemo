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
#include "IGreeter.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/BundleEvent.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/Framework.h"
#include "cppmicroservices/FrameworkEvent.h"
#include "cppmicroservices/FrameworkFactory.h"
#include "cppmicroservices/ServiceEvent.h"
#include "cppmicroservices/AnyMap.h"
#include "cppmicroservices/cm/ConfigurationAdmin.hpp"

#include <windows.h>

#include <io.h>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace cppmicroservices;

// CM 接口实际位于 cppmicroservices::service::cm 命名空间（3.8 版本现状）
namespace cm = cppmicroservices::service::cm;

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
            << "  services          列出服务注册表（接口/属性/来源 Bundle）\n"
            << "  greet <名字>      通过服务注册表调用当前最优的 IGreeter 实现\n"
            << "  install <文件>    安装并启动插件（可写 DLL 全路径，或 plugins 目录下的文件名）\n"
            << "  start <id|符号名>     启动 Bundle（触发 Activator::Start）\n"
            << "  stop <id|符号名>      停止 Bundle（触发 Activator::Stop，服务随之注销）\n"
            << "  uninstall <id|符号名> 卸载 Bundle（注意：Windows 下已加载的 DLL 文件仍被进程占用）\n"
            << "  config set <键> <值> 通过 ConfigurationAdmin 修改 ConfiguredGreeter 的配置（运行时生效）\n"
            << "  help              显示本帮助\n"
            << "  quit              停止框架并退出\n";
}

/// 安全打印服务属性：空 Any（该服务没有此属性）不能调 ToString()，会抛异常。
std::string PropToString(Any const& prop)
{
  return prop.Empty() ? std::string("<无>") : prop.ToString();
}

/// 按"数字 ID 或符号名"查找 Bundle（符号名让脚本不受插件增删导致的 ID 漂移影响）。
/// 未找到返回无效 Bundle（默认构造）。
Bundle FindBundle(BundleContext ctx, std::string const& idOrName)
{
  long id = -1;
  try {
    id = std::stol(idOrName);
  } catch (...) {
    // 不是纯数字 → 按符号名匹配
  }
  for (auto const& b : ctx.GetBundles()) {
    if (id >= 0 ? (b.GetBundleId() == id) : (b.GetSymbolicName() == idOrName))
      return b;
  }
  return Bundle(); // 无效 Bundle
}

/// 对 start/stop/uninstall 三个命令的公共处理：解析参数、找 Bundle、执行、报状态。
void HandleBundleAction(BundleContext ctx, std::string const& action, std::string const& idOrName)
{
  auto bundle = FindBundle(ctx, idOrName);
  try {
    if (!bundle) { // Bundle::operator bool —— 无效 Bundle 判空的标准方式
      std::cout << "未找到 Bundle: " << idOrName << "（用 list 查看现有 ID 与符号名）\n";
      return;
    }
    if (action == "start")
      bundle.Start();
    else if (action == "stop")
      bundle.Stop();
    else if (action == "uninstall")
      bundle.Uninstall();
    std::cout << "[" << action << "] " << bundle.GetSymbolicName()
              << " 当前状态=" << demo::StateToChinese(bundle.GetState()) << "\n";
  } catch (std::exception const& e) {
    std::cout << "[错误] " << action << " 失败: " << e.what() << "\n";
  }
}

/// 交互式命令循环。后续任务在此函数中增加新命令分支。
void RunCommandLoop(BundleContext ctx)
{
  // 从脚本/管道读入时回显命令，让场景脚本的输出可读、可断言
  bool const interactive = _isatty(_fileno(stdin)) != 0;

  std::string line;
  for (;;) {
    std::cout << "\ncms> " << std::flush;
    if (!std::getline(std::cin, line))
      break;
    if (!interactive)
      std::cout << line << "\n";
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
    } else if (cmd == "services") {
      // 空接口名 + 空过滤器 = 查询全部已注册服务
      demo::PrintSection("服务注册表");
      for (auto const& ref : ctx.GetServiceReferences("", "")) {
        std::cout << "  接口: " << PropToString(ref.GetProperty(Constants::OBJECTCLASS)) << "\n"
                  << "        service.id=" << PropToString(ref.GetProperty(Constants::SERVICE_ID))
                  << "  ranking=" << PropToString(ref.GetProperty(Constants::SERVICE_RANKING))
                  << "  来自: " << ref.GetBundle().GetSymbolicName() << "\n";
      }
    } else if (cmd == "greet") {
      std::string name;
      std::getline(iss >> std::ws, name);
      if (name.empty())
        name = "世界";
      // GetServiceReference<T>() 返回"最优"服务：ranking 最高，其次 service.id 最小。
      auto ref = ctx.GetServiceReference<demo::IGreeter>();
      if (!ref) {
        std::cout << "未找到问候服务（IGreeter）——服务提供方可能已停止或卸载。\n";
      } else {
        // GetService 返回 shared_ptr，生命周期由引用计数管理，
        // 用完无需手动 UngetService（框架 3.x 也没有这个 API 了）。
        auto greeter = ctx.GetService(ref);
        if (greeter)
          std::cout << "[greet] " << greeter->Greet(name) << "\n";
      }
    } else if (cmd == "install") {
      std::string file;
      std::getline(iss >> std::ws, file);
      if (file.empty()) {
        std::cout << "用法: install <DLL路径或plugins目录下的文件名>\n";
      } else {
        // 先按原样找（全路径），找不到则依次回退到 plugins、available 目录找同名文件
        std::string path = file;
        for (auto const* dir : { "", "\\plugins\\", "\\available\\" }) {
          std::string candidate = fs::exists(path) ? path : ExeDir() + dir + file;
          if (fs::exists(candidate)) {
            path = candidate;
            break;
          }
        }
        if (!fs::exists(path)) {
          std::cout << "[错误] 文件不存在: " << file << "（已查找当前目录、plugins、available）\n";
        } else {
          InstallAndStart(ctx, { path });
        }
      }
    } else if (cmd == "config") {
      // config set <键> <值>：向 ConfigurationAdmin 投递新配置。
      // ConfigurationAdmin 是 compendium 的 CM Bundle 提供的服务；
      // 配置变化会被异步推送给 pid 匹配的 ManagedService（见 ConfiguredGreeter）。
      std::string sub, key;
      iss >> sub >> key;
      std::string value;
      std::getline(iss >> std::ws, value);
      if (sub != "set" || key.empty() || value.empty()) {
        std::cout << "用法: config set <键> <值>（例如: config set greeting 早上好）\n";
      } else {
        auto cmRef = ctx.GetServiceReference<cm::ConfigurationAdmin>();
        if (!cmRef) {
          std::cout << "[错误] ConfigurationAdmin 服务不可用（CM Bundle 未启动？）\n";
        } else {
          auto cm = ctx.GetService(cmRef);
          // pid 与 ConfiguredGreeter 注册 ManagedService 时的 service.pid 对应
          auto configuration = cm->GetConfiguration("demo.configuredgreeter");
          AnyMap props(AnyMap::UNORDERED_MAP);
          props[key] = value;
          std::cout << "[config] 已提交配置 " << key << " = " << value
                    << "（等待 CM 异步推送给 ManagedService...）\n";
          // Update 返回 future：等推送完成再继续，保证后续 greet 看到的是新配置
          configuration->Update(props).wait();
        }
      }
    } else if (cmd == "start" || cmd == "stop" || cmd == "uninstall") {
      std::string idStr;
      iss >> idStr;
      HandleBundleAction(ctx, cmd, idStr);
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

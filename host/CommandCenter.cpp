#include "CommandCenter.h"

#include "Console.h"
#include "ICommand.h"
#include "xlog.h"

#include <windows.h>

#include <filesystem>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;
using namespace cppmicroservices;

namespace demo {

std::string ExeDir()
{
  char buf[MAX_PATH] = { 0 };
  GetModuleFileNameA(nullptr, buf, MAX_PATH);
  return fs::path(buf).parent_path().string();
}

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

void InstallAndStart(BundleContext ctx, std::vector<std::string> const& dllPaths)
{
  for (auto const& path : dllPaths) {
    try {
      // InstallBundles 只"安装"（INSTALLED），不会自动启动——这是热插拔语义的关键：
      // 安装与激活是两个独立的生命周期阶段。
      XLOG_INFO << "installing bundle file=" << path;
      auto bundles = ctx.InstallBundles(path);
      for (auto& bundle : bundles) {
        std::cout << "[安装] " << bundle.GetSymbolicName() << " (id=" << bundle.GetBundleId()
                  << ") 状态=" << StateToChinese(bundle.GetState()) << "\n";
        XLOG_INFO << "bundle installed id=" << bundle.GetBundleId()
                  << " name=" << bundle.GetSymbolicName();
        bundle.Start();
        std::cout << "[启动] " << bundle.GetSymbolicName() << " 状态="
                  << StateToChinese(bundle.GetState()) << "\n";
        XLOG_INFO << "bundle started name=" << bundle.GetSymbolicName();
      }
    } catch (std::exception const& e) {
      std::cout << "[错误] 安装 " << path << " 失败: " << e.what() << "\n";
      XLOG_ERROR << "install failed file=" << path << " reason=" << e.what();
    }
  }
}

std::string PropToString(Any const& prop)
{
  return prop.Empty() ? std::string("<无>") : prop.ToString();
}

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

bool DispatchCommand(BundleContext ctx, std::string const& line)
{
  std::istringstream iss(line);
  std::string cmd;
  iss >> cmd;
  if (cmd.empty())
    return true;
  if (cmd == "quit") // quit 是循环自身的出口，不是一条服务命令
    return false;

  std::string args;
  std::getline(iss >> std::ws, args);

  // ★ 白板模式的核心：按 LDAP 属性在服务注册表里"点名"命令 ★
  // host 不知道这条命令是内建的还是某个插件刚热插进来的——不需要知道。
  // （演示程序未对 cmd 做 LDAP 转义，命令名请只用字母数字）
  auto refs = ctx.GetServiceReferences<ICommand>("(command.name=" + cmd + ")");
  if (refs.empty()) {
    std::cout << "未知命令: " << cmd << "（输入 help 查看可用命令）\n";
    return true;
  }
  auto command = ctx.GetService(refs.front());
  if (command)
    command->Execute(args);
  return true;
}

} // namespace demo

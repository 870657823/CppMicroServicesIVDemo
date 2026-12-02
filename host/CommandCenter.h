#pragma once

// ============================================================================
// CommandCenter —— 命令中心
//
// 命令不再是 host 里 if/else 写死的分支，而是服务注册表里的 ICommand 服务：
//   - host 启动时把内建命令（list/greet/install/...）注册为服务；
//   - 任何 Bundle 都能注册新命令服务（跨 DLL 扩展，见 bundles/ExtraCommands）；
//   - DispatchCommand 只负责"按名字查服务、调用"，不认识任何具体命令。
// ============================================================================

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleContext.h"

#include <string>
#include <vector>

namespace demo {

/// 取 host.exe 所在目录（不用相对路径，保证从任何工作目录启动都能找到插件）。
std::string ExeDir();

/// 在目录中按文件名前缀查找 DLL（兼容 Debug 构建的 "d" 后缀与版本号）。
std::vector<std::string> FindDllsByPrefix(std::string const& dir, std::string const& prefix);

/// 安装一组 DLL 并逐个 Start，打印每个 Bundle 的状态迁移。
void InstallAndStart(cppmicroservices::BundleContext ctx, std::vector<std::string> const& dllPaths);

/// 安全打印服务属性：空 Any（该服务没有此属性）不能调 ToString()，会抛异常。
std::string PropToString(cppmicroservices::Any const& prop);

/// 按"数字 ID 或符号名"查找 Bundle；未找到返回无效 Bundle。
cppmicroservices::Bundle FindBundle(cppmicroservices::BundleContext ctx, std::string const& idOrName);

/// 注册 host 的全部内建命令（每个命令是一个 ICommand 服务）。
void RegisterBuiltinCommands(cppmicroservices::BundleContext ctx);

/// 命令分发：解析一行输入，按命令名在服务注册表里查 ICommand 并执行。
/// 返回 false 表示用户请求退出（quit）。
bool DispatchCommand(cppmicroservices::BundleContext ctx, std::string const& line);

} // namespace demo

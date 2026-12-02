#pragma once

// ============================================================================
// Commands —— host 内建命令（每个都是 ICommand 服务的实现）
//
// 注意：这些类和插件里的命令没有任何区别——它们也被注册成服务，
// 走同一条服务注册表通道被命令中心发现和调用。
// "内建"只意味着它们由 host 在启动时注册而已。
// ============================================================================

#include "CommandCenter.h"
#include "ICommand.h"

#include "cppmicroservices/BundleContext.h"

namespace demo {

/// 注册 host 的全部内建命令。在框架启动后、进入命令循环前调用。
void RegisterBuiltinCommands(cppmicroservices::BundleContext ctx);

} // namespace demo

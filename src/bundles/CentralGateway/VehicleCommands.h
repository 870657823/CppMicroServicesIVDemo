#pragma once

#include "ICommand.h"

#include "cppmicroservices/BundleContext.h"

#include <functional>
#include <memory>
#include <string>

namespace demo {

/// 注册回调类型：宿主（Activator）注入"怎么注册一条命令"，
/// 命令实现文件不用关心服务属性细节。
using RegisterFn =
  std::function<void(std::shared_ptr<ICommand>, std::string const& name, std::string const& usage)>;

/// 注册全部车辆命令（dashboard/speed/lock/unlock/temp）
void RegisterVehicleCommands(cppmicroservices::BundleContext ctx, RegisterFn registerFn);

} // namespace demo

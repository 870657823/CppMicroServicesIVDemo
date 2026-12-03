#pragma once

#include <string>

namespace demo {

// 白板命令的元数据属性名（常量集中定义，避免散落的字符串字面量——规范§2）
constexpr const char* kCommandNameProp = "command.name";
constexpr const char* kCommandUsageProp = "command.usage";

/**
 * 白板模式（Whiteboard Pattern）的命令接口 —— 命令中心的基石。
 *
 * 设计要点：host 不认识任何具体命令，它只认这个接口。
 * 任何 Bundle（包括运行中热插进来的 DLL）都可以把自己的命令
 * 注册成一个 ICommand 服务，host 通过服务注册表发现并调用。
 *
 * 注册时必须带两个服务属性（见上面的 kCommandNameProp / kCommandUsageProp）：
 *   command.name  —— 命令名，如 "greet"（host 用 LDAP 按它精确点名）
 *   command.usage —— 帮助文本，help 命令遍历注册表自动生成帮助
 */
struct ICommand
{
  virtual ~ICommand() = default;

  /// 执行命令。args 是命令名之后的整行剩余文本（由各命令自行解析）。
  virtual void Execute(std::string const& args) = 0;
};

} // namespace demo

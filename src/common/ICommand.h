#pragma once

#include <string>

namespace demo {

// 白板命令的元数据属性名（常量集中定义，避免散落的字符串字面量——规范§2）
constexpr const char* kCommandNameProp = "command.name";
constexpr const char* kCommandUsageProp = "command.usage";

/** 白板模式的命令接口：host 不认识任何具体命令，只查注册表里的 ICommand 服务。
 *  注册时必须带 kCommandNameProp / kCommandUsageProp 两个属性（host 用 LDAP 按名点名）。 */
struct ICommand
{
  virtual ~ICommand() = default;

  /// 执行命令。args 是命令名之后的整行剩余文本（由各命令自行解析）。
  virtual void Execute(std::string const& args) = 0;
};

} // namespace demo

#pragma once

#include <string>

namespace demo {

/**
 * 问候服务接口 —— 本示范项目各插件之间演示"服务"的载体。
 *
 * 要点（对照 CppMicroServices 的服务模型）：
 *  - 接口是纯虚抽象类，提供方与消费方只共享这个头文件；
 *  - 运行时可能有 0 个、1 个或多个实现同时注册在服务注册表里，
 *    消费方通过 BundleContext 按接口（可加属性过滤）查找；
 *  - 接口不需要任何导出宏：DLL 边界传递的是抽象类指针，没有符号需要导出。
 */
struct IGreeter
{
  virtual ~IGreeter() = default;

  /// 返回一句问候语，例如 "你好，世界（来自 V1）"。
  virtual std::string Greet(std::string const& name) = 0;
};

} // namespace demo

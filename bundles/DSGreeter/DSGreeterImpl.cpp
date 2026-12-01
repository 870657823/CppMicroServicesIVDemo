#include "DSGreeterImpl.h"

#include <iostream>

namespace demo {

DSGreeterImpl::DSGreeterImpl()
{
  // 这行日志由 SCR 在"激活组件"时触发——没有 Activator，组件是被声明驱动的
  std::cout << "[DSGreeter] SCR 实例化了 DSGreeterImpl（声明式组件激活）\n";
}

DSGreeterImpl::~DSGreeterImpl()
{
  std::cout << "[DSGreeter] SCR 销毁了 DSGreeterImpl（声明式组件停用）\n";
}

std::string DSGreeterImpl::Greet(std::string const& name)
{
  return "[DS] " + name + "，你好！（来自声明式服务组件 DSGreeter，无需 Activator）";
}

} // namespace demo

#include "Console.h"

#include <iostream>

namespace demo {

void PrintBanner()
{
  std::cout << "============================================================\n"
            << "  CppMicroServices 热插拔与动态模块学习宿主\n"
            << "  输入 help 查看全部命令\n"
            << "============================================================\n";
}

void PrintSection(std::string const& title)
{
  std::cout << "\n----- " << title << " -----\n";
}

std::string StateToChinese(cppmicroservices::Bundle::State state)
{
  using State = cppmicroservices::Bundle::State;
  switch (state) {
  case State::STATE_UNINSTALLED:
    return "已卸载(UNINSTALLED)";
  case State::STATE_INSTALLED:
    return "已安装(INSTALLED)";
  case State::STATE_RESOLVED:
    return "已解析(RESOLVED)";
  case State::STATE_STARTING:
    return "启动中(STARTING)";
  case State::STATE_ACTIVE:
    return "活动(ACTIVE)";
  case State::STATE_STOPPING:
    return "停止中(STOPPING)";
  default:
    return "未知状态";
  }
}

} // namespace demo

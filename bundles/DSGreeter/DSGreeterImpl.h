#pragma once

#include "IGreeter.h"

namespace demo {

/**
 * 声明式服务（DS）组件实现。
 *
 * 与 Activator 方式的区别：这个类【没有任何注册代码】。
 * 它何时被创建、何时注册成 IGreeter 服务、何时销毁，
 * 全部由 SCR（DeclarativeServices 运行时 Bundle）根据 manifest.json
 * 里的 "scr" 声明自动完成——这就是"声明式"的含义：
 * 描述"我提供什么"，而不是手写"怎么去注册"。
 */
class DSGreeterImpl : public IGreeter
{
public:
  DSGreeterImpl();
  ~DSGreeterImpl() override;

  std::string Greet(std::string const& name) override;
};

} // namespace demo

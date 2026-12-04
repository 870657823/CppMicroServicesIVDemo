#include "Commands.h"

#include "Console.h"
#include "IGreeter.h"
#include "Platform.h"
#include "xlog.h"

#include "cppmicroservices/AnyMap.h"
#include "cppmicroservices/Constants.h"
#include "cppmicroservices/cm/ConfigurationAdmin.hpp"
#include "cppmicroservices/cm/ManagedService.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <thread>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

// CM 接口实际位于 cppmicroservices::service::cm 命名空间（3.8 版本现状）
namespace cm = cppmicroservices::service::cm;

namespace demo {
namespace {

// ---------------------------------------------------------------------------
// list：列出所有 Bundle 及其生命周期状态
// ---------------------------------------------------------------------------
class ListCommand : public ICommand
{
public:
  explicit ListCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const&) override
  {
    PrintSection("已安装的 Bundle");
    for (auto const& b : m_ctx.GetBundles()) {
      std::cout << "  id=" << b.GetBundleId() << "  " << b.GetSymbolicName()
                << "  状态=" << StateToChinese(b.GetState()) << "\n"
                << "        位置: " << b.GetLocation() << "\n";
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// services：列出服务注册表（接口/属性/来源 Bundle）
// ---------------------------------------------------------------------------
class ServicesCommand : public ICommand
{
public:
  explicit ServicesCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const&) override
  {
    PrintSection("服务注册表");
    for (auto const& ref : m_ctx.GetServiceReferences("", "")) {
      std::cout << "  接口: " << PropToString(ref.GetProperty(cppmicroservices::Constants::OBJECTCLASS)) << "\n"
                << "        service.id=" << PropToString(ref.GetProperty(cppmicroservices::Constants::SERVICE_ID))
                << "  ranking=" << PropToString(ref.GetProperty(cppmicroservices::Constants::SERVICE_RANKING))
                << "  来自: " << ref.GetBundle().GetSymbolicName() << "\n";
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// greet <名字>：调用当前最优（ranking 最高）的 IGreeter 实现
// ---------------------------------------------------------------------------
class GreetCommand : public ICommand
{
public:
  explicit GreetCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    std::string const name = args.empty() ? "世界" : args;
    // GetServiceReference<T>() 返回"最优"服务：ranking 最高，其次 service.id 最小。
    auto ref = m_ctx.GetServiceReference<IGreeter>();
    if (!ref) {
      std::cout << "未找到问候服务（IGreeter）——服务提供方可能已停止或卸载。\n";
      return;
    }
    // GetService 返回 shared_ptr，生命周期由引用计数管理，用完无需手动归还。
    auto greeter = m_ctx.GetService(ref);
    if (greeter)
      std::cout << "[greet] " << greeter->Greet(name) << "\n";
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// install <文件>：安装并启动插件（找不到时回退 plugins、available 目录）
// ---------------------------------------------------------------------------
class InstallCommand : public ICommand
{
public:
  explicit InstallCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    if (args.empty()) {
      std::cout << "用法: install <DLL路径或plugins/available目录下的文件名>\n";
      return;
    }
    // 先按原样找（全路径），找不到则依次回退到 plugins、available 目录找同名文件
    std::string path = args;
    for (auto const* dir : { "", "\\plugins\\", "\\available\\" }) {
      std::string candidate = fs::exists(path) ? path : ExeDir() + dir + args;
      if (fs::exists(candidate)) {
        path = candidate;
        break;
      }
    }
    if (!fs::exists(path)) {
      std::cout << "[错误] 文件不存在: " << args << "（已查找当前目录、plugins、available）\n";
      return;
    }
    InstallAndStart(m_ctx, { path });
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// start / stop / uninstall：Bundle 生命周期操作（同一实现注册三次）
// ---------------------------------------------------------------------------
class LifecycleCommand : public ICommand
{
public:
  LifecycleCommand(cppmicroservices::BundleContext ctx, std::string action) : m_ctx(ctx), m_action(std::move(action)) {}
  void Execute(std::string const& args) override
  {
    auto bundle = FindBundle(m_ctx, args);
    try {
      if (!bundle) {
        std::cout << "未找到 Bundle: " << args << "（用 list 查看现有 ID 与符号名）\n";
        return;
      }
      if (m_action == "start")
        bundle.Start();
      else if (m_action == "stop")
        bundle.Stop();
      else if (m_action == "uninstall")
        bundle.Uninstall();
      std::cout << "[" << m_action << "] " << bundle.GetSymbolicName()
                << " 当前状态=" << StateToChinese(bundle.GetState()) << "\n";
    } catch (std::exception const& e) {
      std::cout << "[错误] " << m_action << " 失败: " << e.what() << "\n";
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
  std::string m_action;
};

// ---------------------------------------------------------------------------
// config set <键> <值>：通过 ConfigurationAdmin 推送配置（运行时生效）
// ---------------------------------------------------------------------------
class ConfigCommand : public ICommand
{
public:
  explicit ConfigCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    std::istringstream iss(args);
    std::string sub, pid, key, value;
    iss >> sub >> pid >> key;
    std::getline(iss >> std::ws, value);
    if (sub != "set" || pid.empty() || key.empty() || value.empty()) {
      std::cout << "用法: config set <pid> <键> <值>（例如: config set demo.climate target_temp 20）\n";
      std::cout << "（pid 是被配置方注册 ManagedService 时的 service.pid，用 services 查看）\n";
      return;
    }
    auto cmRef = m_ctx.GetServiceReference<cm::ConfigurationAdmin>();
    if (!cmRef) {
      std::cout << "[错误] ConfigurationAdmin 服务不可用（CM Bundle 未启动？）\n";
      return;
    }
    auto cmSvc = m_ctx.GetService(cmRef);
    auto configuration = cmSvc->GetConfiguration(pid);
    cppmicroservices::AnyMap props(cppmicroservices::AnyMap::UNORDERED_MAP);
    props[key] = value;
    std::cout << "[config] 已向 pid=" << pid << " 提交配置 " << key << " = " << value
              << "（等待 CM 异步推送给 ManagedService...）\n";
    // Update 返回 future：等推送完成再继续，保证后续命令看到的是新配置
    configuration->Update(props).wait();

    // CM 的 GetConfiguration 对不存在的 pid 会静默创建配置——无人接收时给个警告，
    // 否则 pid 拼错（少了 demo. 前缀、或把 Bundle 名当 pid）完全无感。
    auto listeners = m_ctx.GetServiceReferences<cm::ManagedService>(
      "(" + std::string(cppmicroservices::Constants::SERVICE_PID) + "=" + pid + ")");
    if (listeners.empty()) {
      std::cout << "[警告] 没有 pid=" << pid << " 的 ManagedService 在场："
                << "配置已存储但无人接收（检查 pid 拼写，pid 是 service.pid 属性，不是 Bundle 名）\n";
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// help：遍历服务注册表里的全部 ICommand，自动生成帮助（热插进来的命令也在）
// ---------------------------------------------------------------------------
class HelpCommand : public ICommand
{
public:
  explicit HelpCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const&) override
  {
    std::cout << "可用命令（来自服务注册表，插件热插后自动更新）：\n";
    std::vector<std::pair<std::string, std::string>> entries;
    for (auto const& ref : m_ctx.GetServiceReferences<ICommand>()) {
      entries.emplace_back(PropToString(ref.GetProperty(kCommandNameProp)),
                           PropToString(ref.GetProperty(kCommandUsageProp)));
    }
    std::sort(entries.begin(), entries.end());
    for (auto const& [name, usage] : entries)
      std::cout << "  " << usage << "\n";
    std::cout << "  quit —— 停止框架并退出\n";
    std::cout << "（提示：同一个类的实例可注册多条命令，如 start/stop/uninstall）\n";
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

// ---------------------------------------------------------------------------
// loglevel [级别]：查看/运行时动态修改日志级别（需求 7，不重启）
// ---------------------------------------------------------------------------
class LogLevelCommand : public ICommand
{
public:
  void Execute(std::string const& args) override
  {
    if (args.empty()) {
      std::cout << "当前日志级别: " << xlog::LevelToString(xlog::GetLevel())
                << "（可选: debug info warn error off）\n";
      return;
    }
    xlog::SetLevel(xlog::LevelFromString(args));
    std::cout << "日志级别已切换为: " << xlog::LevelToString(xlog::GetLevel()) << "（立即生效）\n";
    XLOG_INFO << "log level changed to " << args;
  }
};

// ---------------------------------------------------------------------------
// logdemo：现场演示 xlog 的全部接口（需求 2/3/4/12/14），产物在 logs/ 目录
// ---------------------------------------------------------------------------
class LogDemoCommand : public ICommand
{
public:
  void Execute(std::string const&) override
  {
    // 基础分级 + 流式拼接
    XLOG_DEBUG << "logdemo debug message";
    XLOG_INFO << "logdemo info message";
    XLOG_WARN << "logdemo warn message";
    XLOG_ERROR << "logdemo error message";

    // 十六进制数据帧（需求 12）
    unsigned char frame[] = { 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x00, 0xFF, 0x10 };
    XLOG_INFO << "hex frame: " << xlog::Hex(frame, sizeof frame);

    // 每 2 次调用打一次（需求 12）：连敲几次 logdemo 观察
    XLOG_EVERY(2, ::xlog::Level::kInfo) << "XLOG_EVERY(2) fired";

    // 变化检测（需求 12）：静态值在奇偶间变化，变了打日志，没变打 "."
    static std::atomic<int> sensor{ 0 };
    int value = ++sensor % 2;
    XLOG_CHANGE(value) << "sensor parity changed to " << value;

    // 作用域耗时（需求 12）
    {
      XLOG_TIME_TAKE;
      std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }

    // 工作线程演示线程名（需求 3）
    std::thread([] {
      xlog::SetCurrentThreadName("logdemo-worker");
      XLOG_INFO << "hello from a named worker thread";
    }).join();

    std::cout << "已产生演示日志，请查看 logs\\cmsdemo.<主机名>.log（最新一条带全局序号）\n";
  }
};

/// 小工具：把命令对象注册为带元数据属性的 ICommand 服务
void Register(cppmicroservices::BundleContext ctx, std::shared_ptr<ICommand> cmd,
              std::string const& name, std::string const& usage)
{
  cppmicroservices::ServiceProperties props;
  props[kCommandNameProp] = name;
  props[kCommandUsageProp] = usage;
  ctx.RegisterService<ICommand>(cmd, props);
}

} // namespace

void RegisterBuiltinCommands(cppmicroservices::BundleContext ctx)
{
  Register(ctx, std::make_shared<ListCommand>(ctx),
           "list", "list —— 列出所有 Bundle（ID/符号名/生命周期状态/文件位置）");
  Register(ctx, std::make_shared<ServicesCommand>(ctx),
           "services", "services —— 列出服务注册表（接口/属性/来源 Bundle）");
  Register(ctx, std::make_shared<GreetCommand>(ctx),
           "greet", "greet <名字> —— 调用当前最优（ranking 最高）的 IGreeter 实现");
  Register(ctx, std::make_shared<InstallCommand>(ctx),
           "install", "install <文件名> —— 安装并启动插件（自动在 plugins/、available/ 下找）");
  // 同一个类、三个实例、三条命令名 —— 服务注册表对此毫无障碍
  Register(ctx, std::make_shared<LifecycleCommand>(ctx, "start"),
           "start", "start <id|符号名> —— 启动 Bundle（触发 Activator::Start）");
  Register(ctx, std::make_shared<LifecycleCommand>(ctx, "stop"),
           "stop", "stop <id|符号名> —— 停止 Bundle（触发 Activator::Stop，服务随之注销）");
  Register(ctx, std::make_shared<LifecycleCommand>(ctx, "uninstall"),
           "uninstall", "uninstall <id|符号名> —— 卸载 Bundle（Windows 下 DLL 文件仍被进程占用）");
  Register(ctx, std::make_shared<ConfigCommand>(ctx),
           "config", "config set <pid> <键> <值> —— 通过 ConfigurationAdmin 向指定 pid 推送配置（运行时生效）");
  Register(ctx, std::make_shared<HelpCommand>(ctx),
           "help", "help —— 显示本帮助（动态枚举服务注册表）");
  Register(ctx, std::make_shared<LogLevelCommand>(),
           "loglevel", "loglevel [debug|info|warn|error|off] —— 查看/动态修改日志级别（不重启）");
  Register(ctx, std::make_shared<LogDemoCommand>(),
           "logdemo", "logdemo —— 现场演示 xlog 全部接口（Hex/EVERY/CHANGE/耗时/线程名）");
}

} // namespace demo

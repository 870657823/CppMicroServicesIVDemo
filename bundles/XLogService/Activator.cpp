// ============================================================================
// XLogService —— 用 xlog（spdlog）实现的 LogService，替代框架自带 LogServiceImpl
//
// 机制：框架内核的日志器（CFRLogger）会用 ServiceTracker 盯着服务注册表——
// 一旦发现 LogService 服务，框架自身和 SCR/CM 等 compendium 的内部日志
// 就全部路由给它。所以我们只要注册一个 LogService 接口的实现，
// 整个框架的日志就自动改道进 xlog（统一文件/统一格式/微秒/线程名/序号）。
//
// 注意：logservice::LogService 继承自 logservice::LoggerFactory，
// 所以实现类还要提供 getLogger() —— 返回的 Logger 把日志转发进 xlog。
// 这也是"白板模式"的又一例证：框架定义接口，实现可以整体替换。
// ============================================================================

#include "xlog.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/ServiceRegistration.h"
#include "cppmicroservices/logservice/LogService.hpp"
#include "cppmicroservices/logservice/Logger.hpp"

#include <iostream>
#include <memory>
#include <vector>

using namespace cppmicroservices;

namespace demo {
namespace {

xlog::Level MapLevel(logservice::SeverityLevel level)
{
  switch (level) {
  case logservice::SeverityLevel::LOG_ERROR:   return xlog::Level::Error;
  case logservice::SeverityLevel::LOG_WARNING: return xlog::Level::Warn;
  case logservice::SeverityLevel::LOG_INFO:    return xlog::Level::Info;
  case logservice::SeverityLevel::LOG_DEBUG:
  default:                                     return xlog::Level::Debug;
  }
}

std::string ExceptionString(std::exception_ptr const& ex)
{
  if (!ex)
    return {};
  try {
    std::rethrow_exception(ex);
  } catch (std::exception const& e) {
    return std::string(" | exception: ") + e.what();
  } catch (...) {
    return " | exception: <unknown>";
  }
  return {};
}

std::string BundlePrefix(ServiceReferenceBase const& sr)
{
  return "from bundle " + sr.GetBundle().GetSymbolicName() + ": ";
}

/// Logger 接口的 format 重载使用 {} 占位符——做个朴素的顺序替换即可
std::string Fmt(std::string const& format, std::vector<std::string> const& args)
{
  std::string out = format;
  for (auto const& arg : args) {
    auto pos = out.find("{}");
    if (pos == std::string::npos)
      break;
    out.replace(pos, 2, arg);
  }
  return out;
}

// ---------------------------------------------------------------------------
// XLogger：logservice::Logger 的 xlog 转发实现。
// Logger 接口是 6 级别 × 6 重载 = 36 个方法，用宏批量生成。
// ---------------------------------------------------------------------------
class XLogger final : public logservice::Logger
{
public:
  explicit XLogger(std::string name) : m_name(std::move(name)) {}

  void Emit(xlog::Level level, std::string const& text)
  {
    xlog::Write(level, m_name.c_str(), 0, text);
  }

#define XLOG_LEVEL_METHODS(Name, Lvl) \
  void Name(std::string const& m) override { Emit(Lvl, m); } \
  void Name(std::string const& f, std::string const& a) override { Emit(Lvl, Fmt(f, { a })); } \
  void Name(std::string const& f, std::string const& a1, std::string const& a2) override \
  { Emit(Lvl, Fmt(f, { a1, a2 })); } \
  void Name(std::string const& m, std::exception_ptr const ex) override \
  { Emit(Lvl, m + ExceptionString(ex)); } \
  void Name(std::string const& m, ServiceReferenceBase const& sr) override \
  { Emit(Lvl, BundlePrefix(sr) + m); } \
  void Name(std::string const& m, ServiceReferenceBase const& sr, std::exception_ptr const ex) override \
  { Emit(Lvl, BundlePrefix(sr) + m + ExceptionString(ex)); }

  XLOG_LEVEL_METHODS(audit, xlog::Level::Info)
  XLOG_LEVEL_METHODS(trace, xlog::Level::Debug)
  XLOG_LEVEL_METHODS(debug, xlog::Level::Debug)
  XLOG_LEVEL_METHODS(info,  xlog::Level::Info)
  XLOG_LEVEL_METHODS(warn,  xlog::Level::Warn)
  XLOG_LEVEL_METHODS(error, xlog::Level::Error)

#undef XLOG_LEVEL_METHODS

private:
  std::string m_name;
};

// ---------------------------------------------------------------------------
// XLogServiceImpl：LogService（4 个 Log 重载）+ LoggerFactory（2 个 getLogger）
// ---------------------------------------------------------------------------
class XLogServiceImpl final : public logservice::LogService
{
public:
  // ---- LogService ----
  void Log(logservice::SeverityLevel level, std::string const& message) override
  {
    xlog::Write(MapLevel(level), "logservice", 0, message);
  }
  void Log(logservice::SeverityLevel level, std::string const& message,
           std::exception_ptr const ex) override
  {
    Log(level, message + ExceptionString(ex));
  }
  void Log(ServiceReferenceBase const& sr, logservice::SeverityLevel level,
           std::string const& message) override
  {
    Log(level, BundlePrefix(sr) + message);
  }
  void Log(ServiceReferenceBase const& sr, logservice::SeverityLevel level,
           std::string const& message, std::exception_ptr const ex) override
  {
    Log(level, BundlePrefix(sr) + message + ExceptionString(ex));
  }

  // ---- LoggerFactory ----
  std::shared_ptr<logservice::Logger> getLogger(std::string const& name) const override
  {
    return std::make_shared<XLogger>(name);
  }
  std::shared_ptr<logservice::Logger> getLogger(Bundle const& bundle,
                                                std::string const& name) const override
  {
    return std::make_shared<XLogger>(bundle.GetSymbolicName() + "/" + name);
  }
};

class XLogServiceActivator : public BundleActivator
{
public:
  void Start(BundleContext context) override
  {
    // 一次注册挂两个接口（LogService 继承 LoggerFactory，框架两侧路由都能发现）
    m_registration = context.RegisterService<logservice::LogService, logservice::LoggerFactory>(
      std::make_shared<XLogServiceImpl>());
    std::cout << "[XLogService] 已注册 xlog 版 LogService —— 框架/compendium 日志将汇入统一日志文件\n";
    XLOG_INFO << "xlog-backed LogService registered";
  }

  void Stop(BundleContext) override
  {
    m_registration.Unregister();
    XLOG_INFO << "xlog-backed LogService unregistered";
  }

private:
  ServiceRegistrationU m_registration;
};

} // namespace
} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::XLogServiceActivator)

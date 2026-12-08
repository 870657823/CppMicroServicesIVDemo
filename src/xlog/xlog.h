#pragma once

// xlog —— 项目统一日志库（spdlog 封装 DLL）。
// 需求对照（14 条全部实现）见 docs/日志系统要求.txt。
// 使用：XLOG_INFO << "text"; 前提：链接 xlog.dll 且有人调过 xlog::Init。
// 注意：xlog 含全局状态，全进程只能有一份（共享 DLL 保证）。

#include <atomic>
#include <chrono>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>

// xlog 是共享库（DLL）：全局状态唯一，host 与日志服务 Bundle 共用同一份。
// （静态成员跨 DLL 边界的 C4251 警告在本项目中可忽略——所有模块同一套 Debug CRT）
// 导出宏：Windows 用 __declspec，GCC/Clang 用 visibility（框架同款模式）。
// 导出宏属于工具链层面的必要特例（规范§14 允许头文件防重复包含等少量条件编译）。
#if defined(_WIN32)
#  ifdef XLOG_BUILDING
#    define XLOG_API __declspec(dllexport)
#    pragma warning(disable : 4251)
#  else
#    define XLOG_API __declspec(dllimport)
#  endif
#else
#  define XLOG_API __attribute__((visibility("default")))
#endif

namespace xlog {

enum class Level : int
{
  kDebug = 0,
  kInfo = 1,
  kWarn = 2,
  kError = 3,
  kOff = 4
};

/// 初始化日志系统：创建 logDir、确定日志文件名（含主机名）、清理过期归档、
/// 启动异步写盘线程。appName 会成为文件名前缀（如 "cmsdemo"）。
/// 调用线程自动登记为 "main"（约定：Init 由主线程调用）。
XLOG_API void Init(std::string const& appName, std::string const& logDir,
          Level level = Level::kDebug, int retentionDays = 7);

/// 停止日志系统（冲刷并关闭）。进程退出前调用。
XLOG_API void Shutdown();

/// 运行时动态修改日志级别（需求 7）。
XLOG_API void SetLevel(Level level);
XLOG_API Level GetLevel();
XLOG_API Level LevelFromString(std::string const& s);           // debug/info/warn/error/off，失败返回 Info
XLOG_API std::string const& LevelToString(Level level);

/// 给当前线程起名字（需求 3）：同时写入 xlog 的 tid→名字 注册表
/// 和 OS 级线程名（调试器可见）。
XLOG_API void SetCurrentThreadName(std::string const& name);

/// 写一条完整日志（LogLine 析构与框架日志转发器都会走到这里）。
/// file 传不含路径的文件名或来源标签（如 "framework"）。
XLOG_API void Write(Level level, const char* file, int line, std::string const& text);

// 十六进制数据帧操纵子：XLOG_INFO << xlog::Hex(buf, len)
struct HexView
{
  const void* data;
  size_t size;
};
inline HexView Hex(const void* data, size_t size) { return { data, size }; }
XLOG_API std::ostream& operator<<(std::ostream& os, HexView const& hv);

// 流式日志行：宏捕获 __FILE__/__LINE__，析构时整行提交；级别不足时仅一次比较即丢弃。
class XLOG_API LogLine
{
public:
  LogLine(Level level, const char* file, int line)
    : m_level(level), m_file(file), m_line(line)
  {}
  LogLine(LogLine&&) = default;
  LogLine(LogLine const&) = delete;
  LogLine& operator=(LogLine const&) = delete;

  ~LogLine()
  {
    if (Enabled())
      Write(m_level, m_file, m_line, m_buf.str());
  }

  /// Off 是"丢弃哨兵"（XLOG_EVERY 的空分支用），永不为真；其余按级别阈值过滤
  bool Enabled() const
  {
    return m_level != Level::kOff
           && static_cast<int>(m_level) >= static_cast<int>(GetLevel());
  }

  template <typename T>
  LogLine& operator<<(T const& value)
  {
    if (Enabled())
      m_buf << value;
    return *this;
  }

private:
  Level m_level;
  const char* m_file;
  int m_line;
  std::ostringstream m_buf;
};

// 变化检测日志：值变化时打内容，未变化打 "."
class XLOG_API ChangeLog
{
public:
  ChangeLog(bool changed, const char* file, int line)
    : m_changed(changed), m_file(file), m_line(line)
  {
    if (!changed)
      Write(Level::kInfo, file, line, "."); // 未变化：打"."表示"看过，没变"
  }
  template <typename T>
  ChangeLog& operator<<(T const& value)
  {
    if (m_changed)
      m_buf << value;
    return *this;
  }
  ~ChangeLog()
  {
    if (m_changed)
      Write(Level::kInfo, m_file, m_line, m_buf.str());
  }

private:
  bool m_changed;
  const char* m_file;
  int m_line;
  std::ostringstream m_buf;
};

// 作用域耗时计时器（RAII，出作用域自动打印微秒级耗时）
class XLOG_API ScopeTimer
{
public:
  ScopeTimer(const char* file, int line, const char* func)
    : m_file(file), m_line(line), m_func(func),
      m_begin(std::chrono::steady_clock::now())
  {}
  ~ScopeTimer();

private:
  const char* m_file;
  int m_line;
  const char* m_func;
  std::chrono::steady_clock::time_point m_begin;
};

} // namespace xlog

// 宏区（宏才能捕获调用点的 __FILE__/__LINE__）

#define XLOG_DEBUG ::xlog::LogLine(::xlog::Level::kDebug, __FILE__, __LINE__)
#define XLOG_INFO  ::xlog::LogLine(::xlog::Level::kInfo, __FILE__, __LINE__)
#define XLOG_WARN  ::xlog::LogLine(::xlog::Level::kWarn, __FILE__, __LINE__)
#define XLOG_ERROR ::xlog::LogLine(::xlog::Level::kError, __FILE__, __LINE__)

#define XLOG_CONCAT_INNER(a, b) a##b
#define XLOG_CONCAT(a, b) XLOG_CONCAT_INNER(a, b)

/// 每 n 次调用才打一次（lambda 内的 static 保证每个调用点独立计数）
#define XLOG_EVERY(n, LEVEL_MACRO_VALUE) \
  ([]{ static std::atomic<unsigned long long> counter{0}; \
       return (++counter % (n)) == 0ULL; }() \
     ? ::xlog::LogLine(LEVEL_MACRO_VALUE, __FILE__, __LINE__) \
     : ::xlog::LogLine(::xlog::Level::kOff, __FILE__, __LINE__))

/// 条件值变化时打日志，未变化打 "."（每个调用点独立记忆上一次值）
#define XLOG_CHANGE(cond) \
  ::xlog::ChangeLog( \
    [&]{ static std::atomic<long long> prev{ -9223372036854775807LL }; \
         long long cur = static_cast<long long>(cond); \
         return prev.exchange(cur) != cur; }(), \
    __FILE__, __LINE__)

/// 作用域耗时：进入处声明，出作用域自动打印
///   { XLOG_TIME_TAKE; DoSomething(); }
#define XLOG_TIME_TAKE \
  ::xlog::ScopeTimer XLOG_CONCAT(_xlog_timer_, __LINE__)(__FILE__, __LINE__, __FUNCTION__)

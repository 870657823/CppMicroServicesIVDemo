#pragma once

// ============================================================================
// xlog —— 项目统一日志库（spdlog 封装，满足 docs/日志系统要求.txt 全部 14 条）
//
// 设计决策（对应需求编号）：
//  1. 文件名 <app>.<hostname>.log 恒定（tail -f 友好）；跨天/启动归档为
//     <app>.<hostname>.<pid>.<YYYYMMDD-HHMMSS>.log；启动时清理过期归档；不压缩
//  2. 微秒时间戳（调用线程上捕获）
//  3. 线程 id + 线程名（SetCurrentThreadName 注册，未命名线程显示 tid）
//  4. 文件名（不含路径）+ 行号，宏自动捕获，调用方无感
//  5. 格式全库唯一，无任何样式配置项
//  6. 流式接口：XLOG_INFO << "a=" << 1;
//  7. 级别 + 运行时动态修改（xlog::SetLevel，host 有 loglevel 命令）
//  8. 异步：spdlog async_logger + 后台写盘线程；整行在调用线程格式化，
//     所以时间/线程名/序号都是真实调用点的值（不是写盘线程的）
//  9. 一条日志一行
// 10. 字段空格分隔，无 [] 之类符号（正则友好）
// 11. 全进程单一日志文件，靠关键字过滤
// 12. 骚接口：Hex(buf,len) / XLOG_EVERY / XLOG_CHANGE / XLOG_TIME_TAKE
// 13. 日志内容只写英文（中文控制台 UI 走 std::cout，不进日志）
// 14. 每条日志带全局递增序号（第 1 个字段）
//
// 注意：xlog 是静态库且含全局状态，只允许【host 一个模块】链接它；
// 若未来插件也要打日志，应把 xlog 改为共享 DLL（或做成日志服务 Bundle）。
// ============================================================================

#include <atomic>
#include <chrono>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>

// xlog 是共享库（DLL）：全局状态唯一，host 与日志服务 Bundle 共用同一份。
// （静态成员跨 DLL 边界的 C4251 警告在本项目中可忽略——所有模块同一套 Debug CRT）
#ifdef XLOG_BUILDING
#define XLOG_API __declspec(dllexport)
#else
#define XLOG_API __declspec(dllimport)
#endif
#ifdef _MSC_VER
#pragma warning(disable : 4251)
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

// ---------------------------------------------------------------------------
// 需求 12：十六进制数据帧操纵子
//   XLOG_INFO << "frame: " << xlog::Hex(buf, len);
// ---------------------------------------------------------------------------
struct HexView
{
  const void* data;
  size_t size;
};
inline HexView Hex(const void* data, size_t size) { return { data, size }; }
XLOG_API std::ostream& operator<<(std::ostream& os, HexView const& hv);

// ---------------------------------------------------------------------------
// 流式日志行（需求 6）。宏在调用点捕获 __FILE__/__LINE__（需求 4），
// 析构时整行交给 Write()。级别不足时直接丢弃（开销仅一次比较）。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// 需求 12：变化检测日志。条件值变化时打日志，未变化时打 "."。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// 需求 12：作用域耗时计时器（RAII，出作用域自动打印微秒级耗时）
// ---------------------------------------------------------------------------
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

// ---- 宏区（宏才能捕获调用点的 __FILE__/__LINE__）----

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

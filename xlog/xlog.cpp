#include "xlog.h"

#include <spdlog/async.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_sinks.h>
#include <spdlog/spdlog.h>

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace fs = std::filesystem;

namespace xlog {
namespace {

// ---- 全局状态（单例；xlog 只允许 host 链接，见头文件注释）----
struct State
{
  std::shared_ptr<spdlog::logger> logger;              // 异步 logger，pattern 仅 "%v"
  std::shared_ptr<spdlog::sinks::sink> fileSink;       // 当前日志文件的 sink（归档时要换掉）
  std::shared_ptr<spdlog::sinks::sink> consoleSink;
  std::atomic<int> level{ static_cast<int>(Level::Debug) };
  std::atomic<unsigned long long> seq{ 0 };            // 需求 14：全局递增序号
  std::string currentPath;                             // <app>.<hostname>.log
  std::string archivePrefix;                           // <app>.<hostname>.<pid>.
  int currentDate = -1;                                // 当前日志所属日期 yyyymmdd（跨天归档用）
  std::mutex rotateMutex;
  std::mutex tidMapMutex;
  std::unordered_map<std::string, std::string> tidNames; // tid字符串 → 线程名（需求 3）
};
std::unique_ptr<State> g;

std::string ThreadIdString()
{
  std::ostringstream oss;
  oss << std::this_thread::get_id();
  return oss.str();
}

std::string ThreadName(std::string const& tid)
{
  std::lock_guard<std::mutex> lock(g->tidMapMutex);
  auto it = g->tidNames.find(tid);
  return it == g->tidNames.end() ? tid : it->second;
}

/// 微秒级时间戳（需求 2）："YYYY-MM-DD HH:MM:SS.ffffff"，并输出日期整数
std::string Timestamp(int& dateOut)
{
  auto now = std::chrono::system_clock::now();
  auto us = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch());
  std::time_t secs = static_cast<std::time_t>(us.count() / 1000000);
  int frac = static_cast<int>(us.count() % 1000000);

  std::tm tm{};
  localtime_s(&tm, &secs);
  dateOut = (tm.tm_year + 1900) * 10000 + (tm.tm_mon + 1) * 100 + tm.tm_mday;

  char buf[40];
  std::snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d:%02d.%06d",
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                tm.tm_hour, tm.tm_min, tm.tm_sec, frac);
  return buf;
}

std::string Basename(const char* path)
{
  std::string s(path);
  auto pos = s.find_last_of("/\\");
  return pos == std::string::npos ? s : s.substr(pos + 1);
}

/// 需求 1：跨天归档。当前文件名恒定，跨天把旧文件改名成带日期时间的归档名。
/// Windows 下打开中的文件不能改名，所以要先把 file sink 从 logger 摘下来
/// （等 shared_ptr 析构、文件关闭）再改名，最后挂上新 sink。
void MaybeRotateLocked(int today)
{
  if (g->currentDate == today)
    return;
  g->currentDate = today;

  if (!fs::exists(g->currentPath))
    return;

  // 归档名：<app>.<hostname>.<pid>.<YYYYMMDD-HHMMSS>.log
  auto now = std::chrono::system_clock::now();
  std::time_t secs = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
  localtime_s(&tm, &secs);
  char stamp[24];
  std::snprintf(stamp, sizeof stamp, "%04d%02d%02d-%02d%02d%02d",
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                tm.tm_hour, tm.tm_min, tm.tm_sec);
  std::string archivePath = g->archivePrefix + stamp + ".log";

  // 摘下旧文件 sink（析构即关文件）→ 改名 → 挂新 sink
  g->logger->flush();
  g->logger->sinks().clear();
  g->logger->sinks().push_back(g->consoleSink);
  g->fileSink.reset();

  std::error_code ec;
  fs::rename(g->currentPath, archivePath, ec);

  g->fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(g->currentPath);
  g->logger->sinks().push_back(g->fileSink);
}

/// 需求 1：启动时清理过期归档（解析文件名中的 YYYYMMDD，过期即删；从不压缩，
/// 当天的归档保留为纯 .log——查问题不用解压）。
void CleanupOldArchives(std::string const& logDir, std::string const& archivePrefix,
                        int retentionDays, int today)
{
  std::string const filePrefix = fs::path(archivePrefix).filename().string();
  for (auto const& entry : fs::directory_iterator(logDir)) {
    auto const name = entry.path().filename().string();
    if (name.rfind(filePrefix, 0) != 0 || entry.path().extension() != ".log")
      continue;
    // 名字形如 <prefix>YYYYMMDD-HHMMSS.log，取日期段
    auto dateStr = name.substr(filePrefix.size(), 8);
    if (dateStr.size() != 8 || !std::all_of(dateStr.begin(), dateStr.end(), ::isdigit))
      continue;
    int fileDate = std::atoi(dateStr.c_str());
    // 用"日历天差"判断过期（近似：yyyymmdd 数值差按天粗略换算即可满足保留策略）
    std::tm a{}, b{};
    auto toTime = [](int yyyymmdd) {
      std::tm t{};
      t.tm_year = yyyymmdd / 10000 - 1900;
      t.tm_mon = (yyyymmdd / 100) % 100 - 1;
      t.tm_mday = yyyymmdd % 100;
      return std::mktime(&t);
    };
    double days = std::difftime(toTime(today), toTime(fileDate)) / 86400.0;
    if (days > retentionDays) {
      std::error_code ec;
      fs::remove(entry.path(), ec);
    }
  }
}

std::string Hostname()
{
  char buf[MAX_COMPUTERNAME_LENGTH + 1] = { 0 };
  DWORD size = sizeof buf;
  if (GetComputerNameA(buf, &size))
    return buf;
  return "unknown-host";
}

} // namespace

void Init(std::string const& appName, std::string const& logDir,
          Level level, int retentionDays)
{
  if (g)
    return;
  g = std::make_unique<State>();

  fs::create_directories(logDir);
  std::string const host = Hostname();
  unsigned long const pid = GetCurrentProcessId();

  g->currentPath = logDir + "\\" + appName + "." + host + ".log";
  g->archivePrefix = logDir + "\\" + appName + "." + host + "." + std::to_string(pid) + ".";

  int today = 0;
  Timestamp(today); // 只取日期
  CleanupOldArchives(logDir, g->archivePrefix, retentionDays, today);

  // 需求 8：异步（队列 8192，1 个写盘线程）
  spdlog::init_thread_pool(8192, 1);
  g->consoleSink = std::make_shared<spdlog::sinks::stdout_sink_mt>();
  g->fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(g->currentPath, /*truncate=*/false);
  g->logger = std::make_shared<spdlog::async_logger>(
    appName, spdlog::sinks_init_list{ g->consoleSink, g->fileSink },
    spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
  // 整行已在调用线程格式化好（需求 5：格式唯一），sink 只做搬运
  g->logger->set_pattern("%v");
  g->logger->set_level(spdlog::level::trace); // 级别由 xlog 自己把关（需求 7 动态调整）
  g->currentDate = today;
  g->level = static_cast<int>(level);

  SetCurrentThreadName("main"); // 约定：Init 由主线程调用
  Write(Level::Info, "xlog", 0,
        "log system ready file=" + g->currentPath);
}

void Shutdown()
{
  if (!g)
    return;
  Write(Level::Info, "xlog", 0, "log system shutdown");
  g->logger->flush();
  spdlog::shutdown();
  g.reset();
}

void SetLevel(Level level)
{
  if (g)
    g->level = static_cast<int>(level);
}

Level GetLevel()
{
  return g ? static_cast<Level>(g->level.load()) : Level::Info;
}

Level LevelFromString(std::string const& s)
{
  if (s == "debug") return Level::Debug;
  if (s == "info")  return Level::Info;
  if (s == "warn")  return Level::Warn;
  if (s == "error") return Level::Error;
  if (s == "off")   return Level::Off;
  return Level::Info;
}

std::string const& LevelToString(Level level)
{
  static const std::string names[] = { "debug", "info", "warn", "error", "off" };
  return names[static_cast<int>(level)];
}

void SetCurrentThreadName(std::string const& name)
{
  if (g) {
    std::lock_guard<std::mutex> lock(g->tidMapMutex);
    g->tidNames[ThreadIdString()] = name;
  }
  // 同时设置 OS 级线程名（VS 调试器"线程"窗口可见）
  std::wstring wname(name.begin(), name.end());
  SetThreadDescription(GetCurrentThread(), wname.c_str());
}

void Write(Level level, const char* file, int line, std::string const& text)
{
  if (!g || static_cast<int>(level) < g->level.load())
    return;

  // ★ 全部字段在调用线程上捕获并格式化（需求 2/3/4/14），
  //   异步队列里流转的只是这行成品字符串。
  int today = 0;
  std::string const ts = Timestamp(today);

  {
    std::lock_guard<std::mutex> lock(g->rotateMutex);
    MaybeRotateLocked(today);
  }

  std::string const tid = ThreadIdString();
  unsigned long long const seq = ++g->seq;

  std::ostringstream rec;
  // 字段空格分隔、无括号（需求 9/10）：
  // 序号 时间(微秒) 级别 线程id 线程名 文件:行号 内容
  rec << seq << ' ' << ts << ' ' << LevelToString(level) << ' '
      << tid << ' ' << ThreadName(tid) << ' '
      << Basename(file) << ':' << line << ' ' << text;

  g->logger->log(spdlog::level::info, rec.str());
}

std::ostream& operator<<(std::ostream& os, HexView const& hv)
{
  auto const* bytes = static_cast<const unsigned char*>(hv.data);
  os << std::hex;
  for (size_t i = 0; i < hv.size; ++i) {
    if (i)
      os << ' ';
    os.width(2);
    os.fill('0');
    os << static_cast<unsigned>(bytes[i]);
  }
  os << std::dec;
  return os;
}

ScopeTimer::~ScopeTimer()
{
  auto us = std::chrono::duration_cast<std::chrono::microseconds>(
              std::chrono::steady_clock::now() - m_begin)
              .count();
  Write(Level::Info, m_file, m_line,
        std::string(m_func) + " took " + std::to_string(us) + " us");
}

} // namespace xlog

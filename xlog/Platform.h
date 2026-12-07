#pragma once

// ============================================================================
// Platform —— xlog 平台相关代码的统一接口（规范§14：实现按平台拆文件）
// ============================================================================

#include <ctime>
#include <string>

namespace xlog {

/// 主机名（日志文件名组成之一）。
std::string Hostname();

/// 当前进程 id（归档文件名组成之一）。
unsigned long ProcessId();

/// 线程安全的时间分解（Windows: localtime_s / POSIX: localtime_r）。
void LocalTime(std::time_t secs, std::tm* out);

/// 设置 OS 级线程名（调试器可见；xlog 自己的线程名表是另一回事）。
void OsSetThreadName(std::string const& name);

} // namespace xlog

#pragma once

// ============================================================================
// Platform —— xlog 平台相关代码的统一接口（规范§14）
// ============================================================================

#include <string>

namespace xlog {

/// 主机名（日志文件名组成之一）。
std::string Hostname();

/// 当前进程 id（归档文件名组成之一）。
unsigned long ProcessId();

/// 设置 OS 级线程名（调试器"线程"窗口可见；xlog 自己的线程名表是另一回事）。
void OsSetThreadName(std::string const& name);

} // namespace xlog

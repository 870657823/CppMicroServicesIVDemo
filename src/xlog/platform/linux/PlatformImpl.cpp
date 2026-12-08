// ============================================================================
// PlatformLinux.cpp —— xlog Platform 接口的 Linux 实现（规范§14）
// ============================================================================

#include "../Platform.h"

#include <pthread.h>
#include <unistd.h>

#include <cstring>

namespace xlog {

std::string Hostname()
{
  char buf[256] = { 0 };
  if (gethostname(buf, sizeof buf - 1) == 0)
    return buf;
  return "unknown-host";
}

unsigned long ProcessId()
{
  return static_cast<unsigned long>(getpid());
}

void LocalTime(std::time_t secs, std::tm* out)
{
  localtime_r(&secs, out);
}

void OsSetThreadName(std::string const& name)
{
  // pthread 线程名上限 16 字节（含 '\0'）
  pthread_setname_np(pthread_self(), name.substr(0, 15).c_str());
}

} // namespace xlog

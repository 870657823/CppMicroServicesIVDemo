// ============================================================================
// PlatformWindows.cpp —— xlog Platform 接口的 Windows 实现（规范§14）
// ============================================================================

#include "../Platform.h"

#include <windows.h>

namespace xlog {

std::string Hostname()
{
  char buf[MAX_COMPUTERNAME_LENGTH + 1] = { 0 };
  DWORD size = sizeof buf;
  if (GetComputerNameA(buf, &size))
    return buf;
  return "unknown-host";
}

unsigned long ProcessId()
{
  return GetCurrentProcessId();
}

void LocalTime(std::time_t secs, std::tm* out)
{
  localtime_s(out, &secs);
}

void OsSetThreadName(std::string const& name)
{
  std::wstring wname(name.begin(), name.end());
  SetThreadDescription(GetCurrentThread(), wname.c_str());
}

} // namespace xlog

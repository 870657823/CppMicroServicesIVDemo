// ============================================================================
// PlatformLinux.cpp —— Platform 接口的 Linux 实现（规范§14：按平台拆文件）
//
// 所有 POSIX/Linux 专属调用集中在本文件；其余源码零平台宏。
// ============================================================================

#include "../Platform.h"

#include <limits.h>
#include <unistd.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace demo {

void SetupConsoleUtf8()
{
  // Linux 终端默认 UTF-8，无需设置
}

std::string ExeDir()
{
  char buf[PATH_MAX] = { 0 };
  // /proc/self/exe 是指向当前可执行文件的符号链接
  ssize_t len = readlink("/proc/self/exe", buf, sizeof buf - 1);
  if (len <= 0)
    return fs::current_path().string();
  buf[len] = '\0';
  return fs::path(buf).parent_path().string();
}

bool StdinIsInteractive()
{
  return isatty(fileno(stdin)) != 0;
}

const char* SharedLibSuffix()
{
  return ".so";
}

} // namespace demo

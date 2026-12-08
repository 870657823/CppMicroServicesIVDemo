// PlatformLinux.cpp —— OtaUpdater 平台接口的 Linux 实现
#include "../Platform.h"

#include <limits.h>
#include <unistd.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace demo {

const char* SharedLibSuffix()
{
  return ".so";
}

std::string ExeDir()
{
  char buf[PATH_MAX] = { 0 };
  ssize_t len = readlink("/proc/self/exe", buf, sizeof buf - 1);
  if (len <= 0)
    return fs::current_path().string();
  buf[len] = '\0';
  return fs::path(buf).parent_path().string();
}

} // namespace demo

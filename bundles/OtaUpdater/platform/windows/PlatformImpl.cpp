// PlatformWindows.cpp —— OtaUpdater 平台接口的 Windows 实现
#include "../Platform.h"

#include <windows.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace demo {

const char* SharedLibSuffix()
{
  return ".dll";
}

std::string ExeDir()
{
  // 注意：即使从 DLL 里调用，传 nullptr 取的也是【进程主 exe】的路径
  char buf[MAX_PATH] = { 0 };
  GetModuleFileNameA(nullptr, buf, MAX_PATH);
  return fs::path(buf).parent_path().string();
}

} // namespace demo

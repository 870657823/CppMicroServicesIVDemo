// ============================================================================
// PlatformWindows.cpp —— Platform 接口的 Windows 实现（规范§14：按平台拆文件）
//
// 所有 windows.h 依赖集中在本文件；其余源码零平台宏。
// ============================================================================

#include "../Platform.h"

#include <windows.h>

#include <io.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace demo {

void SetupConsoleUtf8()
{
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
}

std::string ExeDir()
{
  char buf[MAX_PATH] = { 0 };
  GetModuleFileNameA(nullptr, buf, MAX_PATH);
  return fs::path(buf).parent_path().string();
}

bool StdinIsInteractive()
{
  return _isatty(_fileno(stdin)) != 0;
}

const char* SharedLibSuffix()
{
  return ".dll";
}

} // namespace demo

#pragma once

// OtaUpdater 平台接口（规范§14：平台差异拆文件，由 CMake 选择编译）
#include <string>

namespace demo {

/// 取当前进程可执行文件所在目录（OTA 包存放的 available 目录相对它定位）。
std::string ExeDir();

} // namespace demo

#pragma once

// Platform —— 平台相关代码接口（实现按平台拆到 PlatformWindows.cpp 等独立文件）。

#include <string>

namespace demo {

/// 把控制台输入输出切到 UTF-8（Windows 控制台默认 GBK，会导致中文乱码）。
void SetupConsoleUtf8();

/// 取当前可执行文件所在目录（不用相对路径，保证从任何工作目录启动都正确）。
std::string ExeDir();

} // namespace demo

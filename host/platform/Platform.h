#pragma once

// ============================================================================
// Platform —— 平台相关代码的统一接口（规范§14：不写 #ifdef，拆文件交给构建系统）
//
// 这里只声明接口；实现按平台拆到独立源文件（Windows / Linux 各一份，
// 由 host/CMakeLists.txt 按平台选择编译）。
// ============================================================================

#include <string>

namespace demo {

/// 把控制台输入输出切到 UTF-8（Windows 控制台默认 GBK；Linux 终端默认 UTF-8，空实现）。
void SetupConsoleUtf8();

/// 取当前可执行文件所在目录（不用相对路径，保证从任何工作目录启动都正确）。
std::string ExeDir();

/// stdin 是否连接交互式终端（决定命令循环是否回显输入）。
bool StdinIsInteractive();

/// 平台动态库文件后缀（".dll" / ".so"），插件扫描与 install 回退使用。
const char* SharedLibSuffix();

} // namespace demo

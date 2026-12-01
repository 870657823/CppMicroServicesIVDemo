#pragma once

#include "cppmicroservices/Bundle.h"

#include <string>

namespace demo {

/// 打印程序启动横幅（中文标题 + 分隔线）。
void PrintBanner();

/// 打印一节的小标题（带分隔线，便于在滚动输出中定位）。
void PrintSection(std::string const& title);

/// 把 Bundle::State 枚举映射为中文（框架的 operator<< 输出英文枚举名）。
std::string StateToChinese(cppmicroservices::Bundle::State state);

} // namespace demo

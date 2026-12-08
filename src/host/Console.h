#pragma once

#include "cppmicroservices/Bundle.h"

#include <string>

namespace demo {

/// 打印程序启动横幅。
void PrintBanner();

/// 打印一节的小标题（带分隔线）。
void PrintSection(std::string const& title);

/// Bundle::State 枚举 → 中文（框架的 operator<< 输出英文枚举名）。
std::string StateToChinese(cppmicroservices::Bundle::State state);

} // namespace demo

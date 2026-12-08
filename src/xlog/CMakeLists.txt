# xlog —— 项目统一日志库（spdlog header-only 封装，共享库）
#
# 共享库的原因：xlog 含全局状态（序号/级别/线程名表/文件句柄），
# 必须全进程唯一一份——host 和 XLogService Bundle 都链接同一个 xlog.dll。
add_library(xlog SHARED xlog.cpp xlog.h platform/Platform.h)
target_compile_definitions(xlog PUBLIC SPDLOG_HEADER_ONLY PRIVATE XLOG_BUILDING)

# 平台实现拆分：新增平台时加一条 elseif 和对应实现文件
if(WIN32)
  target_sources(xlog PRIVATE platform/windows/PlatformImpl.cpp)
elseif(UNIX)
  target_sources(xlog PRIVATE platform/linux/PlatformImpl.cpp)
  find_package(Threads REQUIRED)
  target_link_libraries(xlog PUBLIC Threads::Threads)
endif()

# spdlog 头文件来自 CppMicroServices 源码树自带的 third_party（版本 1.15.x）
get_filename_component(CMS_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../thirdparty/CppMicroServices" ABSOLUTE)
set(SPDLOG_INCLUDE "${CMS_SRC}/third_party/spdlog/include")
if(NOT EXISTS "${SPDLOG_INCLUDE}/spdlog/spdlog.h")
  message(FATAL_ERROR "未找到 spdlog 头文件: ${SPDLOG_INCLUDE}")
endif()
target_include_directories(xlog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${SPDLOG_INCLUDE})

# xlog.dll 必须与 host.exe 同目录（插件 DLL 也要加载它）
set_target_properties(xlog PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

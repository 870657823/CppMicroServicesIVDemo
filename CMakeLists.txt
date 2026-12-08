# ============================================================================
# CppMicroServicesDemo —— CppMicroServices 学习示范项目（自包含、可整体分享）
# 用法（框架已内置在 thirdparty/，通常无需任何额外参数）：
#   cmake -B build -G "Visual Studio 17 2022" -A x64
#   cmake --build build --config Debug
# 若想使用别处的框架安装，可显式覆盖：
#   cmake -B build -DCMAKE_PREFIX_PATH="<其它 CppMicroServices 安装前缀>"
# ============================================================================
cmake_minimum_required(VERSION 3.17)
project(CppMicroServicesDemo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 默认用本地代码页解释窄字符串字面量，会导致中文乱码；
# /utf-8 让源文件与字面量都按 UTF-8 处理（配合 host 里的 SetConsoleOutputCP(CP_UTF8)）。
if(MSVC)
  add_compile_options(/utf-8)
endif()

# 框架默认内置在本项目的 thirdparty/ 里（相对路径，项目整体可移动、可打包分享）。
# 允许用户通过 CMAKE_PREFIX_PATH 显式指定其它安装前缀来覆盖。
if(NOT CMAKE_PREFIX_PATH)
  # Windows 与 Linux 的框架安装产物分目录存放，可共存于一份源码树
  if(WIN32)
    set(_cms_install_dir install)
  else()
    set(_cms_install_dir install-linux)
  endif()
  get_filename_component(CMS_BUNDLED_PREFIX
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/CppMicroServices/${_cms_install_dir}" ABSOLUTE)
  if(EXISTS "${CMS_BUNDLED_PREFIX}/share/cppmicroservices3/cmake/CppMicroServicesConfig.cmake")
    set(CMAKE_PREFIX_PATH "${CMS_BUNDLED_PREFIX}")
    message(STATUS "使用内置框架: ${CMAKE_PREFIX_PATH}")
  endif()
endif()

# 从 CppMicroServices 安装前缀找到框架（提供 usFunction* 系列辅助函数）。
# ConfigurationAdmin 组件：提供 cm 头文件与导入库（配置管理演示需要）；
# 它依赖 usAsyncWorkService（组件名带 us 前缀是框架包命名的现状），须按序声明。
find_package(CppMicroServices NO_MODULE REQUIRED
  COMPONENTS Framework usAsyncWorkService ConfigurationAdmin ServiceComponent)

# CppMicroServices_DIR 形如 <prefix>/share/cppmicroservices3/cmake，向上三级即安装前缀
get_filename_component(CMS_PREFIX "${CppMicroServices_DIR}/../../.." ABSOLUTE)
message(STATUS "CppMicroServices 安装前缀: ${CMS_PREFIX}")

# 所有可执行文件/DLL 统一输出到 build/bin（VS 多配置生成器会再加一层 Debug/Release）
# Linux：运行时按二进制自身位置找依赖（$ORIGIN；plugins/ 下的 Bundle 回退一级）
if(UNIX)
  set(CMAKE_BUILD_RPATH "$ORIGIN;$ORIGIN/..")
  set(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/..")
endif()

# $<CONFIG> 显式带上配置名：VS 多配置不再自动追加，单配置（Makefile/Ninja）也落到 bin/<配置>/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>)

# ----------------------------------------------------------------------------
# add_demo_bundle(<目标名> BUNDLE_NAME <bundle符号名> SRCS <源文件>...
#                 [RESOURCES <额外嵌入资源>...]
#                 [OUTPUT_DIR <输出子目录，默认 plugins>])
#
# OUTPUT_DIR 说明：默认输出到 plugins（host 启动时自动安装并启动）；
# 指定其它子目录（如 available）则构建到"待安装区"，启动时装不进去，
# 用于演示运行中手动 install 的热插拔场景（例如 GreeterProviderV2）。
#
# 封装每个演示 Bundle 的构建样板（注意：这只是 CMake 构建辅助，
# 框架 API 本身在各插件源码中保持原生写法，不做 C++ 层封装）：
#   1. usFunctionGetResourceSource   —— 让资源文件变动能触发重新链接
#   2. usFunctionGenerateBundleInit  —— 生成 Bundle 初始化代码（提供本 Bundle 的 BundleContext）
#   3. US_BUNDLE_NAME 编译定义       —— Bundle 的编译期唯一标识
#   4. usFunctionEmbedResources      —— 把 manifest.json 嵌入 DLL（框架靠它识别 Bundle）
#   5. 输出到 bin/plugins，且 DEBUG_POSTFIX 为空（Debug/Release 文件名一致）
# ----------------------------------------------------------------------------
function(add_demo_bundle _target)
  cmake_parse_arguments(_arg "" "BUNDLE_NAME;OUTPUT_DIR" "SRCS;RESOURCES" ${ARGN})
  if(NOT _arg_BUNDLE_NAME)
    message(FATAL_ERROR "add_demo_bundle: 缺少 BUNDLE_NAME 参数")
  endif()
  if(NOT _arg_OUTPUT_DIR)
    set(_arg_OUTPUT_DIR plugins)
  endif()

  set(_srcs ${_arg_SRCS})
  usFunctionGetResourceSource(TARGET ${_target} OUT _srcs)
  usFunctionGenerateBundleInit(TARGET ${_target} OUT _srcs)

  # manifest.json 也列进源清单：不会被编译，只是让它显示在 VS 解决方案资源管理器里
  add_library(${_target} SHARED ${_srcs} manifest.json)

  set_property(TARGET ${_target} APPEND PROPERTY COMPILE_DEFINITIONS US_BUNDLE_NAME=${_arg_BUNDLE_NAME})
  set_property(TARGET ${_target} PROPERTY US_BUNDLE_NAME ${_arg_BUNDLE_NAME})
  set_property(TARGET ${_target} PROPERTY DEBUG_POSTFIX "")
  # 去掉 Unix 默认的 "lib" 前缀：Bundle 文件名跨平台统一为 <符号名>.so/.dll
  set_property(TARGET ${_target} PROPERTY PREFIX "")

  # manifest.json 以及调用方声明的额外资源（如演示用文本文件）都嵌入 DLL
  usFunctionEmbedResources(TARGET ${_target}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    FILES manifest.json ${_arg_RESOURCES})

  target_link_libraries(${_target} ${CppMicroServices_LIBRARIES} demo-common)
  target_include_directories(${_target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

  # DLL 产物放进 host 同级的指定子目录。
  # 显式写 $<CONFIG> 是为了阻止 VS 多配置生成器再自动追加一层 Debug/Release。
  set_target_properties(${_target} PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${_arg_OUTPUT_DIR}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${_arg_OUTPUT_DIR})
endfunction()

add_subdirectory(src/common)
add_subdirectory(src/xlog)
add_subdirectory(src/host)

# 源码统一放在 src/ 下（规范§16）；插件由后续开发任务逐个 add_subdirectory 到 src/bundles/。
add_subdirectory(src/bundles/EventSpy)
add_subdirectory(src/bundles/ResourceDemo)
add_subdirectory(src/bundles/ExtraCommands)
add_subdirectory(src/bundles/XLogService)
# 工业篇：车载 SOA 中间件（方案 B）
add_subdirectory(src/bundles/VehicleSpeedEcu)
add_subdirectory(src/bundles/DoorLockEcu)
add_subdirectory(src/bundles/ClimateEcu)
add_subdirectory(src/bundles/ClimateEcuV2)
add_subdirectory(src/bundles/CentralGateway)
add_subdirectory(src/bundles/OtaUpdater)
add_subdirectory(src/bundles/DsHealthMonitor)

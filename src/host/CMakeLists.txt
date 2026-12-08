# host —— 交互式控制台宿主程序
#
# host 本身不是 Bundle：它持有 Framework 对象，
# 通过框架（系统 Bundle）的 BundleContext 完成安装/查询/调用等全部操作。

# 平台相关实现按拆文件：不写 #ifdef，由构建系统选择编译哪个。
set(_host_srcs main.cpp Console.cpp CommandCenter.cpp Commands.cpp
    Console.h CommandCenter.h Commands.h platform/Platform.h)
if(WIN32)
  list(APPEND _host_srcs platform/windows/PlatformImpl.cpp)
elseif(UNIX)
  list(APPEND _host_srcs platform/linux/PlatformImpl.cpp)
endif()

add_executable(host ${_host_srcs})
target_link_libraries(host ${CppMicroServices_LIBRARIES} demo-common xlog)

# 运行期依赖：把框架与 compendium 的 DLL 拷到 host 同目录，
# 这样直接运行 host.exe 不需要设置 PATH（其中 compendium 的
# ConfigurationAdmin/DeclarativeServices/LogService 三个 DLL 会被
# host 当作"运行时 Bundle"安装进框架，其余只是普通链接依赖）。
add_custom_command(TARGET host POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMS_PREFIX}/bin" "$<TARGET_FILE_DIR:host>"
  COMMENT "拷贝框架与 compendium 库文件到 host 输出目录")
# Linux 下框架的 .so 在 lib/ 而非 bin/
if(EXISTS "${CMS_PREFIX}/lib")
  add_custom_command(TARGET host POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMS_PREFIX}/lib" "$<TARGET_FILE_DIR:host>"
    COMMENT "拷贝框架与 compendium 库文件（lib/）到 host 输出目录")
endif()

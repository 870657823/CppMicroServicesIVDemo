# host —— 交互式控制台宿主程序
#
# host 本身不是 Bundle：它持有 Framework 对象，
# 通过框架（系统 Bundle）的 BundleContext 完成安装/查询/调用等全部操作。
add_executable(host main.cpp Console.cpp CommandCenter.cpp Commands.cpp)
target_link_libraries(host ${CppMicroServices_LIBRARIES} demo-common xlog)

# 运行期依赖：把框架与 compendium 的 DLL 拷到 host 同目录，
# 这样直接运行 host.exe 不需要设置 PATH（其中 compendium 的
# ConfigurationAdmin/DeclarativeServices/LogService 三个 DLL 会被
# host 当作"运行时 Bundle"安装进框架，其余只是普通链接依赖）。
add_custom_command(TARGET host POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMS_PREFIX}/bin" "$<TARGET_FILE_DIR:host>"
  COMMENT "拷贝框架与 compendium DLL 到 host 输出目录")

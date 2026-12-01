# common —— 各演示 Bundle 共享的服务接口（纯头文件 INTERFACE 库）
#
# 这里放"服务接口"：插件之间只通过接口头文件耦合，
# 提供方与消费方编译期互不依赖——这正是服务导向设计的要点。
add_library(demo-common INTERFACE)
target_include_directories(demo-common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

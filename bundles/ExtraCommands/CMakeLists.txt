# ExtraCommands —— 知识点⑧：白板模式 / 跨 DLL 命令扩展
# host 的命令中心只认 ICommand 接口；本插件演示【运行中热插进一个 DLL，
# 就给宿主程序增加了新命令】——host 不需要重新编译、不需要重启。
# OUTPUT_DIR available：不随启动自动装载，由 scenario_commands 脚本手动 install。
add_demo_bundle(ExtraCommands
  BUNDLE_NAME demo_extra_commands
  SRCS Activator.cpp
  OUTPUT_DIR available)

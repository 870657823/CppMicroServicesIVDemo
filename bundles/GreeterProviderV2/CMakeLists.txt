# GreeterProviderV2 —— 知识点②：热升级的"新版实现"
# OUTPUT_DIR available：构建到"待安装区"，host 启动时不会自动装载，
# 需要在运行中用 install 命令手动安装（场景 B 的主角）。
add_demo_bundle(GreeterProviderV2
  BUNDLE_NAME demo_greeter_provider_v2
  SRCS Activator.cpp
  OUTPUT_DIR available)

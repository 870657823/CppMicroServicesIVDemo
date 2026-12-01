# ConfiguredGreeter —— 知识点⑥：配置管理（ConfigurationAdmin + ManagedService）
# OUTPUT_DIR available：不随启动自动装载，避免它（ranking=5）抢走场景 A/B 的问候服务；
# 由场景 D 脚本在运行中手动 install。
add_demo_bundle(ConfiguredGreeter
  BUNDLE_NAME demo_greeter_configured
  SRCS Activator.cpp
  OUTPUT_DIR available)

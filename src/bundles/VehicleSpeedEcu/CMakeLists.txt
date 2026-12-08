# VehicleSpeedEcu —— 车速 ECU（车载 SOA·工业篇）
# 基线 ECU：随 host 启动自动装载（模拟"上电即在"的底盘域 ECU）。
add_demo_bundle(VehicleSpeedEcu
  BUNDLE_NAME VehicleSpeedEcu
  SRCS Activator.cpp)
target_link_libraries(VehicleSpeedEcu xlog)

# DoorLockEcu —— 门锁 ECU（车载 SOA·工业篇）
# 基线 ECU：随 host 启动自动装载。
add_demo_bundle(DoorLockEcu
  BUNDLE_NAME DoorLockEcu
  SRCS Activator.cpp)
target_link_libraries(DoorLockEcu xlog)

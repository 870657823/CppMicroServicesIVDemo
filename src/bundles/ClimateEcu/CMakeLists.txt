# ClimateEcu —— 空调 ECU V1 固件（车载 SOA·工业篇）
# OUTPUT_DIR available：由场景脚本手动 install（OTA 演示的"被升级对象"）。
add_demo_bundle(ClimateEcu
  BUNDLE_NAME ClimateEcu
  SRCS Activator.cpp
  OUTPUT_DIR available)
target_link_libraries(ClimateEcu xlog)

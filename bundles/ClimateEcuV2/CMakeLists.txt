# ClimateEcuV2 —— 空调 ECU V2 固件（OTA 升级包，自动模式）
# OUTPUT_DIR available：由 OtaUpdater 在运行中加载（OTA 演示的"新固件"）。
add_demo_bundle(ClimateEcuV2
  BUNDLE_NAME ClimateEcuV2
  SRCS Activator.cpp
  OUTPUT_DIR available)
target_link_libraries(ClimateEcuV2 xlog)

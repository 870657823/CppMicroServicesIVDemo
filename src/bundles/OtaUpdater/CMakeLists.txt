# OtaUpdater —— OTA 升级服务（车载 SOA·工业篇）
# 演示"OTA 服务本身也是可插拔模块"：装上它才有 ota 命令。
# ota climate —— 模拟云端下发空调 ECU 新固件（加载 ClimateEcuV2.dll）。
add_demo_bundle(OtaUpdater
  BUNDLE_NAME OtaUpdater
  SRCS Activator.cpp platform/Platform.h
  OUTPUT_DIR available)
target_link_libraries(OtaUpdater xlog)

# 平台实现拆分：取 exe 目录需要 OS API
if(WIN32)
  target_sources(OtaUpdater PRIVATE platform/windows/PlatformImpl.cpp)
elseif(UNIX)
  target_sources(OtaUpdater PRIVATE platform/linux/PlatformImpl.cpp)
endif()

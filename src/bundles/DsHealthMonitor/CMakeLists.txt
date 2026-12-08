# DsHealthMonitor —— 整车健康监测（DS 声明式组件，车载 SOA·工业篇）
# 无 Activator：SCR 解析 manifest 的 scr 声明自动注册 IVehicleHealthService。
# OUTPUT_DIR available：手动 install，演示 DS 组件的热插拔。
set(_glue ${CMAKE_CURRENT_BINARY_DIR}/autogen_DsHealthMonitor_Glue.cpp)
add_custom_command(
  OUTPUT ${_glue}
  COMMAND $<TARGET_FILE:SCRCodeGen>
          --manifest ${CMAKE_CURRENT_SOURCE_DIR}/manifest.json
          --out-file ${_glue}
          --include-headers ServiceComponents.hpp
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/manifest.json ServiceComponents.hpp
  COMMENT "为 DsHealthMonitor 生成 SCR 胶水代码"
  VERBATIM)

add_demo_bundle(DsHealthMonitor
  BUNDLE_NAME DsHealthMonitor
  SRCS DsHealthMonitorImpl.cpp DsHealthMonitorImpl.h ServiceComponents.hpp ${_glue}
  OUTPUT_DIR available)
target_link_libraries(DsHealthMonitor xlog)

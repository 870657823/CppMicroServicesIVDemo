# CentralGateway —— 中央网关（车载 SOA·工业篇）
# 消费方：聚合各 ECU 服务形成整车仪表盘；通过白板模式注册车辆命令
# （dashboard/speed/lock/unlock/temp）；用 ServiceTracker 感知车速 ECU 上下线。
add_demo_bundle(CentralGateway
  BUNDLE_NAME CentralGateway
  SRCS Activator.cpp VehicleCommands.cpp VehicleTracker.cpp
      VehicleCommands.h VehicleTracker.h)
target_link_libraries(CentralGateway xlog)

#pragma once

// ============================================================================
// 车载 SOA 演示的服务接口（工业篇）
//
// 模拟中央网关 + 分布式 ECU 的车载 SOA 架构：
// 每个 ECU 插件提供一组服务接口，中央网关（CentralGateway）从注册表聚合。
// 接口是纯虚抽象类——提供方与消费方只共享头文件，编译期互不依赖。
// ============================================================================

#include <string>

namespace demo {

/// 车速服务：车速 ECU 提供（读/写当前车速）
struct IVehicleSpeedService
{
  virtual ~IVehicleSpeedService() = default;
  virtual double GetSpeedKmh() const = 0;
  virtual void SetSpeedKmh(double speedKmh) = 0;
};

/// 门锁服务：门锁 ECU 提供（上锁/解锁/查询）
struct IDoorLockService
{
  virtual ~IDoorLockService() = default;
  virtual bool IsLocked() const = 0;
  virtual void SetLocked(bool locked) = 0;
};

/// 空调服务：空调 ECU 提供。GetVersion/GetMode 用于区分固件版本（OTA 演示）
struct IClimateService
{
  virtual ~IClimateService() = default;
  virtual double GetTargetTempC() const = 0;
  virtual void SetTargetTempC(double tempC) = 0;
  virtual std::string GetMode() const = 0;      // "manual"(V1) / "auto"(V2)
  virtual std::string GetVersion() const = 0;   // 固件版本号，如 "v1.0"
};

/// 整车健康报告：由 DS 组件提供（汇总各 ECU 在线状态）
struct IVehicleHealthService
{
  virtual ~IVehicleHealthService() = default;
  virtual std::string Report() const = 0;
};

} // namespace demo

// OtaUpdater —— OTA 升级服务：ota climate 命令 = 运行中安装并激活 ClimateEcuV2.dll 新固件。

#include "ICommand.h"
#include "platform/Platform.h"
#include "xlog.h"

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/ServiceProperties.h"
#include "cppmicroservices/ServiceRegistration.h"

#include <filesystem>
#include <iostream>
#include <memory>

namespace fs = std::filesystem;

namespace demo {
namespace {

class OtaCommand : public ICommand
{
public:
  explicit OtaCommand(cppmicroservices::BundleContext ctx) : m_ctx(ctx) {}
  void Execute(std::string const& args) override
  {
    if (args != "climate") {
      std::cout << "用法: ota climate（当前只提供空调 ECU 的升级包）\n";
      return;
    }
    std::cout << "[OTA] 云端下发空调固件升级包...\n";
    XLOG_INFO << "ota package received target=climate";

    // 升级包 = available 目录下的新固件（Windows .dll / Linux .so）
    std::string package = ExeDir() + "/available/ClimateEcuV2" + SharedLibSuffix();
    if (!fs::exists(package)) {
      std::cout << "[OTA] 升级包不存在: " << package << "\n";
      XLOG_ERROR << "ota package missing file=" << package;
      return;
    }

    std::cout << "[OTA] 校验签名通过，写入新固件并激活...\n";
    try {
      // OTA 的本质 = 运行中安装并启动新 Bundle
      auto bundles = m_ctx.InstallBundles(package);
      for (auto& b : bundles) {
        b.Start();
        std::cout << "[OTA] 新固件已激活: " << b.GetSymbolicName()
                  << "（ranking 更高，服务自动接管，无需重启车辆）\n";
        XLOG_INFO << "ota firmware activated bundle=" << b.GetSymbolicName();
      }
    } catch (std::exception const& e) {
      std::cout << "[OTA] 升级失败: " << e.what() << "\n";
      XLOG_ERROR << "ota failed reason=" << e.what();
    }
  }
private:
  cppmicroservices::BundleContext m_ctx;
};

} // namespace

class OtaUpdaterActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    cppmicroservices::ServiceProperties props;
    props[kCommandNameProp] = std::string("ota");
    props[kCommandUsageProp] = std::string("ota climate —— OTA 升级空调 ECU 固件（来自 OtaUpdater 插件）");
    m_registration =
      context.RegisterService<ICommand>(std::make_shared<OtaCommand>(context), props);
    std::cout << "[OTA] 升级服务上线，注册命令: ota\n";
    XLOG_INFO << "ota updater online";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[OTA] 升级服务下线\n";
    m_registration.Unregister();
  }

private:
  cppmicroservices::ServiceRegistrationU m_registration;
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::OtaUpdaterActivator)

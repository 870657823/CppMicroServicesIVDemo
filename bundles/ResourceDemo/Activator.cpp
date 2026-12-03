// ============================================================================
// ResourceDemo —— 知识点⑤：Bundle 内嵌资源读取
//
// CppMicroServices 可以把任意文件（manifest.json、配置、文本、图片...）
// 直接嵌入 DLL 二进制（构建期由 usFunctionEmbedResources 完成，
// Windows 下是在 DLL 里追加一个 zip 段）。
// 运行时用 Bundle::GetResource 读取——磁盘上根本不存在这个文件，
// 却依然能读到内容：部署单元 = 单个 DLL，这是"模块化"的完整性体现。
// ============================================================================

#include "cppmicroservices/Bundle.h"
#include "cppmicroservices/BundleActivator.h"
#include "cppmicroservices/BundleContext.h"
#include "cppmicroservices/BundleResource.h"
#include "cppmicroservices/BundleResourceStream.h"

#include <iostream>
#include <string>

namespace demo {

class ResourceDemoActivator : public cppmicroservices::BundleActivator
{
public:
  void Start(cppmicroservices::BundleContext context) override
  {
    std::cout << "[ResourceDemo] Activator::Start —— 读取本 Bundle 的内嵌资源\n";

    // GetBundle() 拿到"自己"这个 Bundle；资源名 = 嵌入时的相对路径
    cppmicroservices::BundleResource resource = context.GetBundle().GetResource("resources/hello.txt");
    if (!resource) {
      std::cout << "[ResourceDemo] 资源 resources/hello.txt 不存在！\n";
      return;
    }

    std::cout << "[ResourceDemo] 资源信息: 名称=" << resource.GetName()
              << "  大小=" << resource.GetSize() << " 字节"
              << "  （磁盘上并不存在，内容嵌在 DLL 里）\n";

    // BundleResourceStream 把资源包装成标准 istream
    cppmicroservices::BundleResourceStream stream(resource);
    std::string line;
    while (std::getline(stream, line))
      std::cout << "[ResourceDemo] 资源内容| " << line << "\n";
  }

  void Stop(cppmicroservices::BundleContext) override
  {
    std::cout << "[ResourceDemo] Activator::Stop\n";
  }
};

} // namespace demo

CPPMICROSERVICES_EXPORT_BUNDLE_ACTIVATOR(demo::ResourceDemoActivator)

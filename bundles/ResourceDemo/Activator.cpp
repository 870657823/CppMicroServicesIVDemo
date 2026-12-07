// ResourceDemo —— 读取嵌在 DLL 二进制内部的资源（构建期 usFunctionEmbedResources 嵌入）。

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

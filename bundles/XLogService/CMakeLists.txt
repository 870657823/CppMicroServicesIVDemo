# XLogService —— 知识点⑨：自定义 LogService 实现（xlog 替代框架自带 LogServiceImpl）
#
# 框架的日志是"服务化"的：coreCtx->logger 发现注册表里有 LogService 服务就路由过去。
# 本 Bundle 提供基于 xlog 的实现——于是 SCR/CM 等 compendium 的内部日志
# 全部汇入项目的统一日志文件（单一文件、统一格式、带微秒/线程名/序号）。
# 放 plugins/：作为基线设施自动装载（它就是"新的 log_service"）。
add_demo_bundle(XLogService
  BUNDLE_NAME demo_xlog_service
  SRCS Activator.cpp)
target_link_libraries(XLogService xlog)

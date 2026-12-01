# NoPropsGreeter —— 回归测试专用：注册一个【不带任何属性】的 IGreeter。
# 用于复现"消费方对空 Any 调 ToString() 崩溃"的问题（README 第 6 节踩坑 3）。
# 放 available/，只有 scripts/regression_noprobs.txt 会安装它。
add_demo_bundle(NoPropsGreeter
  BUNDLE_NAME demo_greeter_noprops
  SRCS Activator.cpp
  OUTPUT_DIR available)

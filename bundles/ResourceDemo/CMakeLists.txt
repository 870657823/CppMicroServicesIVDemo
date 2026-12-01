# ResourceDemo —— 知识点⑤：Bundle 内嵌资源读取
# RESOURCES 声明的 hello.txt 会和 manifest.json 一起被嵌进 DLL 内部
# （真正嵌入二进制，不是安装目录里的散文件）。
add_demo_bundle(ResourceDemo
  BUNDLE_NAME demo_resource_demo
  SRCS Activator.cpp
  RESOURCES resources/hello.txt)

# DSGreeter —— 知识点⑦：声明式服务（Declarative Services / SCR）
#
# 与普通 Bundle 的两点不同：
#   1. 没有 Activator —— manifest.json 里的 "scr" 声明描述组件；
#   2. 需要 SCRCodeGen 生成的胶水代码：SCR 是独立运行时 Bundle，
#      它通过这段胶水代码里的函数反射式创建/销毁组件实例。
# OUTPUT_DIR available：手动 install 演示（ranking=2，避免抢走基线场景）。
set(_glue ${CMAKE_CURRENT_BINARY_DIR}/autogen_DSGreeter_Glue.cpp)
add_custom_command(
  OUTPUT ${_glue}
  COMMAND $<TARGET_FILE:SCRCodeGen>
          --manifest ${CMAKE_CURRENT_SOURCE_DIR}/manifest.json
          --out-file ${_glue}
          --include-headers ServiceComponents.hpp
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/manifest.json ServiceComponents.hpp
  COMMENT "为 DSGreeter 生成 SCR 胶水代码"
  VERBATIM)

add_demo_bundle(DSGreeter
  BUNDLE_NAME DSGreeter
  SRCS DSGreeterImpl.cpp DSGreeterImpl.h ServiceComponents.hpp ${_glue}
  OUTPUT_DIR available)

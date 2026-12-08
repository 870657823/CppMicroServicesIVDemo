#!/usr/bin/env bash
# ============================================================================
# build_linux.sh —— Linux 下一键构建（框架 + 基座项目）
#
# 用法：
#   bash tools/scripts/build_linux.sh [--skip-framework]
#
# 首次运行构建框架本体（thirdparty/CppMicroServices → install-linux/），
# 之后可用 --skip-framework 只构建基座项目。
# 要求：g++ (>=7.5) 或 clang++、cmake (>=3.17)、make/ninja
# ============================================================================
set -euo pipefail
cd "$(dirname "$0")/../.."

CMS_DIR="thirdparty/CppMicroServices"
BUILD_TYPE="${BUILD_TYPE:-Debug}"

# ---- 1. 构建框架本体（一次性）----
if [ "${1:-}" != "--skip-framework" ]; then
  echo "==> [1/2] 构建 CppMicroServices 框架（$BUILD_TYPE）"
  if [ ! -f "$CMS_DIR/third_party/boost/nowide/CMakeLists.txt" ]; then
    # 完整项目包已内置该子模块；仅在源码树为 git 克隆且子模块为空时才需要 git
    if command -v git >/dev/null 2>&1 && [ -d "$CMS_DIR/.git" ]; then
      git -C "$CMS_DIR" submodule update --init third_party/boost/nowide
    else
      echo "错误：缺少 third_party/boost/nowide（框架必需的子模块）。"
      echo "请使用含 thirdparty 的完整项目包，或自行获取 boost/nowide 源码放入该目录。"
      exit 1
    fi
  fi
  cmake -S "$CMS_DIR" -B "$CMS_DIR/build-linux" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_INSTALL_PREFIX="$PWD/$CMS_DIR/install-linux" \
    -DBUILD_SHARED_LIBS=ON -DUS_ENABLE_THREADING_SUPPORT=ON \
    -DUS_BUILD_TESTING=OFF -DUS_BUILD_EXAMPLES=OFF
  cmake --build "$CMS_DIR/build-linux" -j"$(nproc)"
  cmake --install "$CMS_DIR/build-linux"
else
  echo "==> [1/2] 跳过框架构建（--skip-framework）"
fi

# ---- 2. 构建基座项目 ----
echo "==> [2/2] 构建 CppMicroServicesDemo（$BUILD_TYPE）"
cmake -B build -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build build -j"$(nproc)"

echo ""
echo "构建完成。运行："
echo "  ./build/bin/$BUILD_TYPE/host"
echo "回归："
echo "  bash tools/scripts/run_all.sh"

#!/usr/bin/env bash
# ============================================================================
# build_linux.sh —— Linux 下一键构建（框架 + 基座项目）
#
# 用法：
#   bash tools/scripts/build_linux.sh [--skip-framework]
#
# 首次运行构建框架本体（thirdparty/CppMicroServices → install-linux/），
# 之后可用 --skip-framework 只构建基座项目。
# 要求：g++ (>=7.5) 或 clang++、cmake (>=3.17)、make/ninja、git
# ============================================================================
set -euo pipefail
cd "$(dirname "$0")/../.."

CMS_DIR="thirdparty/CppMicroServices"
BUILD_TYPE="${BUILD_TYPE:-Debug}"

# ---- 1. 构建框架本体（一次性）----
if [ "${1:-}" != "--skip-framework" ]; then
  echo "==> [1/2] 构建 CppMicroServices 框架（$BUILD_TYPE）"
  if [ ! -d "$CMS_DIR/third_party/boost/nowide/.git" ] && [ ! -f "$CMS_DIR/third_party/boost/nowide/CMakeLists.txt" ]; then
    git -C "$CMS_DIR" submodule update --init third_party/boost/nowide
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

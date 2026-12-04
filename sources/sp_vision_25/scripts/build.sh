#!/bin/bash
# 本机（Ubuntu 20.04）一键编译脚本
# 说明：本机内存约 7.3G，必须限制并行度，默认 -j2；
#       可用 JOBS=3 bash scripts/build.sh 覆盖（不建议更高，会 OOM 卡死）。
set -euo pipefail

cd "$(dirname "$0")/.."

JOBS="${JOBS:-2}"

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DEigen3_DIR=/usr/local/share/eigen3/cmake \
  -Dfmt_DIR=/usr/local/lib/cmake/fmt \
  -Dspdlog_DIR=/usr/local/lib/cmake/spdlog \
  -DOpenVINO_DIR=/opt/intel/openvino_2024.6.0/runtime/cmake

make -C build -j"$JOBS"

echo
echo "编译完成，产物位于 build/（共 $(find build -maxdepth 1 -type f -executable | wc -l) 个可执行文件）"

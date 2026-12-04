#!/usr/bin/env bash
# sp_vision_25 依赖安装脚本 —— Ubuntu 20.04 (focal) 适配版
#
# 与 bootstrap_ubuntu22.sh 的差异：
#   1. OpenVINO 使用 ubuntu20 官方构建（glibc 2.31 无法运行 ubuntu22 构建）
#   2. 其余 apt 依赖、海康 MVS SDK、udev 规则、环境变量保持一致

set -Eeuo pipefail

if [[ ${EUID:-$(id -u)} -ne 0 ]]; then
  echo "Please run this script with sudo:"
  echo "  sudo bash scripts/bootstrap_ubuntu20.sh"
  exit 1
fi

readonly OV_VERSION="2024.6.0"
readonly OV_ROOT="/opt/intel/openvino_${OV_VERSION}"
readonly OV_ARCHIVE="l_openvino_toolkit_ubuntu20_${OV_VERSION}.17404.4c0f47d2335_x86_64.tgz"
readonly OV_URL="https://storage.openvinotoolkit.org/repositories/openvino/packages/2024.6/linux/${OV_ARCHIVE}"
readonly OV_SHA256="5b20f4810d1961aa72b80949a10fa50e78dff81802828f75eb7540078b671e5a"
readonly OV_CACHE="/var/cache/sp_vision"
readonly MVS_ARCHIVE="MVS-5.1.0_Linux_x86_64_20260909.zip"
readonly MVS_DEB="MVS-5.1.0_x86_64_20260909.deb"
readonly MVS_URL="https://www.hikrobotics.com/cn2/source/support/software/${MVS_ARCHIVE}"
readonly MVS_SHA256="257f94ffe9fc86e6bc57bedbff41e6c24673484f8f38e22475aced2431116c8a"
readonly MVS_CACHE="/var/cache/sp_vision/mvs"

fix_openvino_permissions() {
  if [[ -d "${OV_ROOT}" ]]; then
    chown -R root:root "${OV_ROOT}"
    chmod -R u+rwX,go+rX "${OV_ROOT}"
  fi
}

apt-get update

DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
  ca-certificates \
  can-utils \
  cmake \
  curl \
  libceres-dev \
  libeigen3-dev \
  libfmt-dev \
  libopencv-dev \
  libspdlog-dev \
  libusb-1.0-0-dev \
  libyaml-cpp-dev \
  nlohmann-json3-dev \
  pkg-config \
  screen \
  unzip

# 海康相机 USB 权限
cat > /etc/udev/rules.d/99-hikrobot-usb.rules <<'EOF'
SUBSYSTEM=="usb", ATTR{idVendor}=="2bdf", MODE="0660", GROUP="plugdev"
EOF
chmod 0644 /etc/udev/rules.d/99-hikrobot-usb.rules

# USB-CAN 上电自动 up（若使用 socketcan）
cat > /etc/udev/rules.d/99-can-up.rules <<'EOF'
ACTION=="add", KERNEL=="can0", RUN+="/sbin/ip link set can0 up type can bitrate 1000000"
ACTION=="add", KERNEL=="can1", RUN+="/sbin/ip link set can1 up type can bitrate 1000000"
EOF
chmod 0644 /etc/udev/rules.d/99-can-up.rules

if command -v udevadm >/dev/null 2>&1; then
  udevadm control --reload-rules
  udevadm trigger --subsystem-match=usb --attr-match=idVendor=2bdf || true
fi

# 海康 MVS SDK
if [[ ! -f "/opt/MVS/lib/64/libMvUsb3vTL.so" ]]; then
  install -d -m 0755 "${MVS_CACHE}"

  if [[ ! -f "${MVS_CACHE}/${MVS_ARCHIVE}" && -f "/tmp/${MVS_ARCHIVE}" ]]; then
    install -m 0644 "/tmp/${MVS_ARCHIVE}" "${MVS_CACHE}/${MVS_ARCHIVE}"
  fi

  if [[ ! -f "${MVS_CACHE}/${MVS_ARCHIVE}" ]]; then
    curl -fL --retry 3 --connect-timeout 20 \
      -A "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 Chrome/120 Safari/537.36" \
      -e "https://www.hikrobotics.com/cn/machinevision/service/download?module=0" \
      -o "${MVS_CACHE}/${MVS_ARCHIVE}" \
      "${MVS_URL}"
  fi

  echo "${MVS_SHA256}  ${MVS_CACHE}/${MVS_ARCHIVE}" | sha256sum -c -
  unzip -o "${MVS_CACHE}/${MVS_ARCHIVE}" "${MVS_DEB}" -d "${MVS_CACHE}"
  DEBIAN_FRONTEND=noninteractive apt-get install -y "${MVS_CACHE}/${MVS_DEB}"
fi

cat > /etc/profile.d/mvs.sh <<'EOF'
export MVCAM_SDK_PATH="/opt/MVS"
export MVCAM_COMMON_RUNENV="/opt/MVS/lib"
export MVCAM_SOFTWARE_LIBENV="/opt/MVS/lib"
export MVCAM_GENICAM_CLPROTOCOL="/opt/MVS/lib/CLProtocol"
export LD_LIBRARY_PATH="/opt/MVS/lib/64${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
EOF
chmod 0644 /etc/profile.d/mvs.sh

fix_openvino_permissions

# OpenVINO 2024.6.0（ubuntu20 构建）
if [[ ! -f "${OV_ROOT}/runtime/include/openvino/openvino.hpp" ]]; then
  install -d -m 0755 "${OV_CACHE}" /opt/intel

  if [[ ! -f "${OV_CACHE}/${OV_ARCHIVE}" && -f "/tmp/${OV_ARCHIVE}" ]]; then
    install -m 0644 "/tmp/${OV_ARCHIVE}" "${OV_CACHE}/${OV_ARCHIVE}"
  fi

  if [[ ! -f "${OV_CACHE}/${OV_ARCHIVE}" ]]; then
    curl -fL --retry 5 --retry-delay 3 --connect-timeout 20 \
      -o "${OV_CACHE}/${OV_ARCHIVE}" \
      "${OV_URL}"
  fi

  echo "${OV_SHA256}  ${OV_CACHE}/${OV_ARCHIVE}" | sha256sum -c -

  staging_dir="$(mktemp -d /opt/intel/openvino-staging.XXXXXX)"
  cleanup() {
    if [[ -n "${staging_dir:-}" && -d "${staging_dir}" ]]; then
      rm -rf -- "${staging_dir}"
    fi
  }
  trap cleanup EXIT

  tar -xzf "${OV_CACHE}/${OV_ARCHIVE}" -C "${staging_dir}" --strip-components=1
  mv "${staging_dir}" "${OV_ROOT}"
  staging_dir=""
  trap - EXIT
  fix_openvino_permissions
fi

cat > /etc/profile.d/openvino.sh <<EOF
export OpenVINO_DIR="${OV_ROOT}/runtime/cmake"
export LD_LIBRARY_PATH="${OV_ROOT}/runtime/lib/intel64\${LD_LIBRARY_PATH:+:\${LD_LIBRARY_PATH}}"
export PYTHONPATH="${OV_ROOT}/python\${PYTHONPATH:+:\${PYTHONPATH}}"
EOF
chmod 0644 /etc/profile.d/openvino.sh

echo
echo "Environment installation completed."
echo "OpenVINO: ${OV_ROOT}"
echo "Run 'source /etc/profile.d/openvino.sh' in already-open shells."
echo "Then configure the project with:"
echo "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release"

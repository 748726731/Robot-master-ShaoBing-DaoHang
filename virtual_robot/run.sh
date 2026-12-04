#!/usr/bin/env bash
set -euo pipefail

workspace=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
mode=${1:-rviz}
case "$mode" in
  rviz|--headless|--check|--shell) ;;
  *) printf 'Usage: %s [--headless|--check|--shell]\n' "$0" >&2; exit 2 ;;
esac

mkdir -p "$workspace/.runtime/home" "$workspace/.runtime/logs"
mounts=(
  --die-with-parent --unshare-ipc --unshare-net --unshare-pid --unshare-uts
  --hostname shao-bing-sim
  --ro-bind /usr /usr --ro-bind /etc /etc --ro-bind /opt/ros/lyrical /opt/ros/lyrical
  --symlink usr/bin /bin --symlink usr/sbin /sbin
  --symlink usr/lib /lib --symlink usr/lib64 /lib64
  --proc /proc --dev /dev --tmpfs /tmp
  --bind "$workspace" /workspace --chdir /workspace
  --clearenv --setenv PATH /usr/bin:/bin --setenv LANG C.UTF-8
  --setenv TERM "${TERM:-xterm}" --setenv HOME /workspace/.runtime/home
  --setenv ROS_LOG_DIR /workspace/.runtime/logs
  --setenv ROS_AUTOMATIC_DISCOVERY_RANGE LOCALHOST
)

if [[ $mode == rviz ]]; then
  if [[ -z ${DISPLAY:-} || ! -d /tmp/.X11-unix ]]; then
    printf 'RViz needs a desktop display. Use %s --check for a headless simulation.\n' "$0" >&2
    exit 1
  fi
  mounts+=(--ro-bind /tmp/.X11-unix /tmp/.X11-unix --setenv DISPLAY "$DISPLAY"
    --setenv QT_X11_NO_MITSHM 1 --setenv LIBGL_ALWAYS_SOFTWARE 1)
  auth_file=${XAUTHORITY:-$HOME/.Xauthority}
  if [[ -f $auth_file ]]; then
    mounts+=(--ro-bind "$auth_file" /tmp/xauthority --setenv XAUTHORITY /tmp/xauthority)
  fi
fi

exec bwrap "${mounts[@]}" /bin/bash -c '
  source /opt/ros/lyrical/setup.bash || exit
  case "$1" in
    --shell) exec /bin/bash --noprofile --norc -i ;;
    --check) exec /usr/bin/python3 /workspace/check_sim.py ;;
    *) exec /usr/bin/python3 /workspace/launch_sim.py "$1" ;;
  esac
' sh "$mode"

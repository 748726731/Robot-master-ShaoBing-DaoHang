#!/bin/bash
# 自启入口：等待系统就绪后，在 screen 后台运行看门狗
# 使用脚本自身所在目录，避免仓库路径变化后失效
cd "$(dirname "$0")" || exit 1

sleep 5
mkdir -p logs
screen \
    -L \
    -Logfile logs/$(date "+%Y-%m-%d_%H-%M-%S").screenlog \
    -d \
    -m \
    bash -c "./watchdog.sh"

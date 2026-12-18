#!/bin/sh
# 板上一键起 level-tool: 装两个驱动, 设 Qt 环境, 起程序。
# 用法: /root/level-tool.sh [--mock | --real]   不给参数按 /dev/icm20608 在不在自动选
# 驱动和程序都在 NFS 根上, 电脑那边换文件这边不用重传。

for ko in beep_driver 21_tutorial_icm20608_spi_driver; do
    if insmod "/root/modules/$ko.ko" 2>/dev/null; then
        echo "[装上] $ko"
    else
        echo "[已在或装不上] $ko"
    fi
done

echo "--- 设备节点 ---"
ls -l /dev/beep /dev/icm20608 2>&1

echo "--- 内核最近说的 ---"
dmesg | tail -6

export LANG=C.UTF-8
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/lib/qt6/plugins/platforms
exec /root/level-tool "$@"

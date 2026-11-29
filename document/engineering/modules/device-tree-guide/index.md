---
title: 设备树配置指南
---

# IMX-Forge 设备树配置指南

面向 i.MX6ULL 的设备树配置，从语法到板级移植到调试。按顺序读，也可以直接跳到要看的那篇。

> **目标读者**：驱动开发者、要移植新板子的人　　**难度**：🟢 入门到中级

## 按顺序读

::: dir-tree engineering/modules/device-tree-guide/ 按阅读顺序
- `01_basics.md` — 设备树基础：语法、DTS/DTC/DTB 关系、编译工具
- `02_alpha_board.md` — Alpha 板设备树详解：主文件怎么组织、pinctrl、时钟、电源域
- `03_lcd.md` 到 `03_uart.md` — 七种外设的配置，一页一种
- `04_porting.md` — 自定义板卡移植：从 Alpha 板改出自己的板子
- `05_debugging.md` — 调试：语法检查、编译验证、运行时查
- `06_cheatsheet.md` — 速查表
:::

## 外设配置

| 外设 | 页面 | 讲什么 |
|------|------|-------|
| LCD | [03_lcd.md](./03_lcd.md) | 设备树结构、引脚、移植步骤 |
| 网络 | [03_network.md](./03_network.md) | 设备树结构、PHY ID、常见 PHY 芯片 |
| 存储 | [03_storage.md](./03_storage.md) | SD、eMMC 配置，移植要点 |
| GPIO | [03_gpio.md](./03_gpio.md) | 基础配置、按键、调试 |
| I2C | [03_i2c.md](./03_i2c.md) | 引脚配置、设备移植 |
| SPI | [03_spi.md](./03_spi.md) | 硬件 SPI、GPIO 模拟 |
| UART | [03_uart.md](./03_uart.md) | 引脚配置、调试 |

## 板级设备树在仓库里

Alpha 板的设备树在 `driver/device_tree/alpha-board/linux/`，构建时由 `build-linux.sh` 拷进内核树，不在 `patches/` 里。详见 [内核与补丁](../../architecture/system-architecture/03_kernel_and_patches.md)。

## 相关文档

- [设备树驱动教程卷](../../../tutorial/driver/) — 面向教程的设备树使用
- [系统架构 · 内核与补丁](../../architecture/system-architecture/03_kernel_and_patches.md) — 板级 dts 为什么不在补丁里

---
id: "003"
title: "让同一个 C 程序从键盘输入过渡到光控小夜灯"
category: content
priority: P1
status: draft
created: 2026-12-15
assignee: null
depends_on: ["001"]
blocks: ["004"]
estimated_effort: medium
---

# 让同一个 C 程序从键盘输入过渡到光控小夜灯

[回到教学待办](todo.md#首批教学待办) · [项目选题 #94](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/94) · [无屏示例讨论 #95](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/95)

编写进度：[处理输入](imx-forge-教程目录.md#让应用处理真实输入) / [驱动与光控](imx-forge-教程目录.md#写驱动做一盏小夜灯)

读者先写一个可以在电脑上运行的判断函数，再逐步换输入和输出。每次只换一端，出错时能用前一步已经验证过的输入重试。

## Current Assets

- [板载 LED 实验](../tutorial/driver/03_platform_led_driver/06_build_and_test.md)用 `/dev/AES_LED` 控灯。写字符 `1` 和多写一个换行的结果不同。
- [光照传感器实验](../tutorial/driver/08_i2c_ap3216c_driver/06_build_and_test.md)与 [C 读取示例][client]已有 `/dev/ap3216c` 的读法。一帧是红外、环境光、接近值各两个字节。
- [光照计](../tutorial/project/light-meter/)已有 Qt 界面和模拟数据，适合做图形应用扩展。

## Gaps

现有实验分别能点灯、读数。还缺一份不用 Qt 就能独立构建的示例，让读者保留同一段判断逻辑，从键盘输入逐渐换成板载传感器，并能在没有开发板时重复同一组测试。

## Scope

建议以 `examples/nightlight/` 收纳 C 源码、独立构建方法和样本。用无屏版本试做 #95 讨论的示例，记录它能覆盖哪些需求。这里只做手动运行，开机启动和安装由[镜像交付](004-project-image.md)负责。

## 练习顺序

| 先保留什么 | 这次改变什么 | 观察结果 |
|---|---|---|
| 电脑上的 C 编译环境 | 键盘输入环境光原始值，低于阈值就打印「亮」 | 阈值为 100 时，输入 99、100、120，预期依次为亮、灭、灭 |
| 同一份判断函数 | 从文件逐行读取，交叉编译后在目标系统回放 | 电脑和 ARM 的逐行决定相同，遇到无效输入报错 |
| 可控的数字输入 | 只把输出改成写 LED 设备文件 | 观察灯态，再试带换行写入，解释错误原因 |
| 已核对的 LED 输出 | 只把输入改成从传感器读取一帧 | 遮光再移开，比较原始值、程序决定和灯态 |

这些数字是测试输入，不是实测照度。硬件实验按实际环境选一个能跨过的阈值。阈值以传感器原始计数表示，不能直接标成勒克斯。

## Dependencies

电脑上的判断函数和回放样本可先写。ARM 运行与部署沿用[第一次运行程序](001-first-session.md)的传输方法。开发板还需要与目标内核匹配的两个驱动模块。模拟器回放通过不代表已读写设备文件。

## Acceptance

- [ ] 从源码独立编译，在电脑和 QEMU 内回放相同输入，结果一致。保存命令、输入、输出和退出码。
- [ ] 测试小于、等于和大于阈值的读数。注入短读或缺失设备文件时给出错误，不拿不完整的一帧更新灯态。
- [ ] 开发板记录包括模块版本、设备节点、遮光前后样本和实际灯态。能用已知输入单独复查输出端。
- [ ] 读者能从传感器测试回到小夜灯，继续使用原来的判断函数。说明哪些步骤可无板完成，并把无屏示例的取舍记录到 #95 对应的讨论或评审中。

[client]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/application/ap3216c/ap3216c_app.c#L38-L49

---
id: "005"
title: "让读者补完一节就能回到原来的实验"
category: content
priority: P1
status: draft
created: 2026-12-15
assignee: null
depends_on: []
blocks: []
estimated_effort: medium
---

# 让读者补完一节就能回到原来的实验

[回到教学待办](todo.md#首批教学待办) · [阅读路径设计](curriculum.md#读者在网站上看到什么) · [外设选读](imx-forge-教程目录.md#外设与图形项目选读) / [随用随查](imx-forge-教程目录.md#随用随查)

一个人从工具链安装跳出去查 Docker，另一个人从光照计跳出去查传感器。两个人读完专题，都应该知道原来的实验从哪里继续。

## Current Assets

[入门页](../tutorial/start/00_roadmap.md)和[工具链一课](../tutorial/start/01_start_from_toolchain.md)已经用 `armv7l` 把两次练习接起来。[教程目录](../tutorial/)保留七个分区，供查资料。页脚的[上下章组件][nav]按当前分区的侧栏顺序找相邻页面。

## Gaps

| 从哪儿来 | 现在接着读会怎样 | 应该回到什么操作 |
|---|---|---|
| 编译 C 程序时选了 [Docker](../tutorial/start/07_imx_forge_docker_guide.md) | 正文末尾指向 Buildroot，页脚指向 U-Boot | 回到容器里的编译步骤，检查 `file hello` |
| [光照计客户端](../tutorial/project/light-meter/09_ap3216c_client.md)打不开设备文件 | [传感器测试](../tutorial/driver/08_i2c_ap3216c_driver/06_build_and_test.md)结束后转去 SPI | 确认能读全六字节，回到客户端取第二个数换算照度 |
| 想把程序装进镜像，去查 [Buildroot](../tutorial/buildroot/) | 卷首页正文末尾推荐内核，页脚进工作原理 | 保留卷内顺读，给已会打包的人一个回到应用项目的入口 |

## Scope

先处理这三处和第一次进站的指引。主课只给一个默认下一步，共用专题保留按项目命名的返回链接，不要求浏览器记得来路。保留专题自己的顺读方式和旧地址，不批量移动文章，不重做站点主题。

## 实施顺序

1. 核对首页和入门页能否回答「要会什么、这里教什么、哪些另查、做完去哪」。只补缺失的说明。
2. 对照正文、侧栏和真实生成的页脚。把「继续本实验」与「继续读这个专题」分别标清，避免两处给出不同的默认下一篇。
3. 让一位没有用过 Linux 的读者从首页开始，另一位从光照计的设备错误开始。记录他们第一次不得不返回总目录的位置，修改后重走。

## Dependencies

现有页面即可开始。新增项目以后由项目自己声明返回位置。旧清单提到模拟卷末尾跳到驱动卷，本次本地构建中[模拟卷末篇](../tutorial/emu/08_equivalence.md)的页脚实际进入调试卷，作为回归检查保留。

## Acceptance

- [ ] 读者从首页能判断所需基础和第一道练习。没板子也能读日志，不用先读完整卷 Linux 命令。
- [ ] 在仓库根目录运行 `pnpm build`，核对生成页面的正文和页脚。逐条记录上表的来源、去向、返回位置与复验操作。
- [ ] 从光照计进入传感器测试和从搜索结果直接进入该页，两种情况下都能找到回到客户端的入口。继续学 SPI 的链接仍可用。
- [ ] 两份试读记录说明读者能否独立回到原实验。模拟卷末尾的上下章没有跨到驱动分区。站点构建通过只能作为链接检查的证据。

[nav]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/site/.vitepress/theme/components/DocNavCards.vue#L45-L94

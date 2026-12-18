---
title: 电子水平仪 level-tool
---

<PageHeader icon="📐" title="电子水平仪 level-tool" description="从一个倾角公式到一个放到板子上会响的气泡水平仪,接着 light-meter 把共用设备层、纯算法层、自绘控件和一次完整的板端部署走一遍" />

## 前言:第二个项目,换一套零件

light-meter 那一套教的是造工程的方法。接口早定，Mock 走在板端前面，后端在运行时切换。方法学会之后,笔者觉得最划算的练法是换一套零件再走一遍,看看哪些招式原样能用,哪些地方会冒出新问题。level-tool 就是这么一个练习,它的传感器从光照换成了六轴惯性传感器,输出从一条折线换成了一个会动的气泡,还多了一个会响的蜂鸣器。

走完之后您会发现,设备层的工厂、后端选择、Mock 注入口这些机制一行没改就直接复用了。项目里新写的是三块。算法层不依赖 Qt，圆盘用 QPainter 自绘，主窗口把它们接起来。共用层里另外加了两样，一个是用加速度算倾角的 `tilt_from()`，一个是 `IImu` 和 `IBeeper` 两组文件。真正花时间的在把程序放到板子上那一步，tslib、平台插件的路径语义、字体文件的后缀，三个和代码无关的运行时问题，每一个都花掉笔者十几分钟。这一段本系列不单独成章，验过什么、还欠什么记在 [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md) 里。

关于硬件依赖,笔者只在这里交代两处,它们都不在本系列里重讲。ICM-20608 的 SPI 驱动在 [driver/09](../../driver/09_spi_icm20608_driver/),蜂鸣器的 GPIO 驱动在 [driver/04](../../driver/04_beep_driver/),本系列从“用户空间怎么消费 `/dev/icm20608` 和 `/dev/beep`”接上。另外本系列和 light-meter 共用一套设备层,工具链、`std::expected`、抽象基类这些基础在 [light-meter 的 01 到 03 章](../light-meter/01_setup_qt6_toolchain.md)里讲过,这里不重复,只在该用的地方链过去。

## 成品长什么样

您把程序放到板子上、接上真传感器之后,屏幕上是这样一个界面:左边一个圆盘,十字线穿过中心,一个内圈标着报警线,一个气泡随板子的姿态游动,板子右边翘起气泡就往右跑,和真正的水平仪一样气泡总往高处走。右边是俯仰和横滚两个大数字,底下一根阈值滑杆、一个校准按钮、一个蜂鸣器指示灯。放平的时候笔者拍到的是这样:![level-tool 在 i.MX6ULL 上运行,俯仰 +2.4°、横滚 −0.2°,气泡往上游了一点](board.jpg)

您把板子歪过报警线,内圈和气泡变红,蜂鸣器响,放平后恢复。笔者从录下来的视频里截了蜂鸣那三秒:![横滚 −13° 报警、蜂鸣器响,放平后恢复](board-beep.gif)

带声音的完整视频笔者挂在 [issue #111](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/111)。

## 这个产品是什么

它是一个电子水平仪。您把板子往一个面上一放,屏幕告诉您这个面歪了几度、往哪边歪,歪过阈值蜂鸣器就响,不用盯着屏幕。校准一次之后它能当真正的水平仪使,挂画、找平桌面、调支架都行。它对应 [#94 的项目梯度清单](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/94) 里的 A2,全部硬件板载,咱们不用另外采购。

它有五个功能，笔者按 #94 功能点的顺序数。排在最前面的是气泡圆盘，然后是俯仰和横滚的数字读数，再往后是校准置零和超阈声光报警，最后一个是阈值滑杆。验收只有三条,倾斜板子气泡跟手,校准后水平态接近 0°,歪过阈值响铃。

## 目录速览

`examples/level-tool/` 的文件树,每个文件对应本系列某一章。设备层在旁边的 `examples/common/`,和 light-meter 共用,咱们两棵树一起看:

::: dir-tree level-tool/
- `CMakeLists.txt` — C++23/Qt6 配置加 `add_subdirectory(../common)` 接进设备层(01 章)
- `main.cpp` — 解析 `--mock`/`--real`,设 QSettings 的组织名和应用名(06、08 章)
- `mainwindow.{h,cpp}` — 布局、采样、蜂鸣器错误上屏、Mock 接管、校准持久化(06、08 章)
- `level_logic.h` — 倾角平滑、校准、回差,不依赖 Qt(04 章)
- `ui/bubble_view.{h,cpp}` — 气泡圆盘自绘,Mock 下可拖(05 章)
- `tests/level_logic_smoke.cpp` — 算法层的 22 项检查(04 章)
- `board.jpg`、`board-beep.gif` — 板上运行的照片和蜂鸣那三秒(09 章)
:::

::: dir-tree common/ 里这个项目用到的
- `device/imu.h` — `IImu` 接口、`ImuSample`、`tilt_from()`(02、03 章)
- `device/mock/mock_imu.{h,cpp}` — `MockImu`,含自动晃动脚本(03 章)
- `device/real/icm20608.{h,cpp}` — 板端后端,读 7 个 int 换算成 g(02 章)
- `device/beeper.h`、`mock/mock_beeper.{h,cpp}`、`real/beep.{h,cpp}` — 蜂鸣器的接口、Mock、板端后端(07 章)
- `device/factory.{h,cpp}` — `make_imu`、`make_beeper`,启动时选后端(03、06 章)
- `cmake/arm-imx6ull-toolchain.cmake` — 交叉编译工具链文件(板端用,见 level-tool 的 README)
- `tests/mock_smoke.cpp` — 设备层的 864 项检查(03 章)
:::

## 学习路径

第一幕是桌面 Mock,第 01 到 06 章,全程不需要板子。您在电脑上用一个会自己晃的假传感器把倾角公式、算法层、圆盘和主窗口调到能看,这一幕结束时拖一下气泡就能切到手动,脚本停下,勾回自动晃动复选框才接着摇。咱们按这个顺序走:

1. 01 水平仪要做什么,硬件在哪,三条验收是什么,您顺便在电脑上把 Mock 跑起来
2. 02 静止时重力在三轴上的分量怎么变成俯仰和横滚,咱们把 `tilt_from()` 逐行读一遍
3. 03 `IImu` 接口和 `MockImu`,自动晃动的脚本怎么写才不像机械循环
4. 04 一个不依赖 Qt 的算法层,您会看到指数平滑、校准、回差各自解决什么
5. 05 用 QPainter 画圆盘,气泡位置和倾角的映射,咱们把鼠标拖动怎么反算回去也讲清楚
6. 06 主窗口把零件接起来,蜂鸣器写失败为什么要亮在界面上

第二幕是两个配角,第 07、08 章,一个会响、一个会记,您在电脑上就能把 07 章的 Mock 部分验掉。

7. 07 蜂鸣器从 GPIO 到 `/dev/beep`,咱们跟着一个字节值引发的排查走一遍
8. 08 校准的物理含义,QSettings 怎么把零点存下来

第三幕只剩收束,第 09 章,咱们退一步把整条数据流画成一张图。

9. 09 收束,画一张从加速度到蜂鸣器的数据流全图,把没做的列清楚

## 章节目录

<ChapterNav>
  <ChapterLink num="01" href="01_what_we_build.md">水平仪要做什么:需求、硬件与验收</ChapterLink>
  <ChapterLink num="02" href="02_tilt_from_gravity.md">倾角从哪来:用加速度算俯仰和横滚</ChapterLink>
  <ChapterLink num="03" href="03_imu_mock.md">IImu 接口与 MockImu:在电脑上假装板子歪了</ChapterLink>
  <ChapterLink num="04" href="04_level_logic.md">算法层:平滑、校准与回差,不依赖 Qt</ChapterLink>
  <ChapterLink num="05" href="05_bubble_view.md">气泡圆盘:用 QPainter 自绘</ChapterLink>
  <ChapterLink num="06" href="06_mainwindow.md">主窗口:接线、状态栏与 Mock 接管</ChapterLink>
  <ChapterLink num="07" href="07_beeper.md">蜂鸣器:从 GPIO 到 /dev/beep,一个字节的教训</ChapterLink>
  <ChapterLink num="08" href="08_calibration.md">校准:零点是什么,QSettings 怎么记住</ChapterLink>
  <ChapterLink num="09" href="09_wrap_up.md">收束:数据流全图与方法论回顾</ChapterLink>
</ChapterNav>

::: tip 学习目标
这一套东西您会在一个会响的产品里各走一遍，传感器接口怎么复用，Mock 怎么自己动起来，算法层怎样不依赖 Qt 也能测，控件怎么自己画，错误怎样亮到界面上，放到板子上之后运行时的问题怎么排。走完之后您再看 #94 里的 B2 敲击开关和 C3 仪表盘,会发现它们要的零件这里已经全有了。
:::

::: info 前置知识,自包含,外链只有两处
本系列不重讲工具链安装、`std::expected` 和抽象基类,这些在 light-meter 的 01 到 03 章,笔者会在用到的地方链过去。硬依赖只有两颗芯片的驱动,driver/09 的 ICM-20608 和 driver/04 的蜂鸣器,您要在板上跑，驱动得提前装好。本系列正文全程不需要板子。
:::

::: details 延伸阅读
- [atan2 和倾角计算](https://en.wikipedia.org/wiki/Atan2),第 02 章公式的来处
- [施密特触发器](https://en.wikipedia.org/wiki/Schmitt_trigger),回差在电子学里的同一个思路,第 04 章
- [项目梯度清单 #94](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/94),level-tool 在里面的位置和后续的 B2、C3
:::

## 常见问题

### 报警判的是两轴各自过线,不是到圆心的距离

现在的代码判的是俯仰和横滚绝对值里较大的那个有没有超过阈值,圆盘上画的报警线却是一个圆。您斜着歪的时候两者会不一致:俯仰和横滚各 4.5°,气泡已经出了 5° 的圈,蜂鸣器不响。这是第 04 章和 05 章里都点到的现状,笔者保留了它,因为改成到圆心的距离只要一行,该由您按自己的用法决定要不要改。

### 没做过 light-meter 能直接跟这套吗

能,但您会多翻几次。设备层的接口长什么样，工厂为什么在运行时选后端，`std::expected` 怎么用，这些本系列都只链过去不重讲。您要是直接从 01 章进来，读到 03 章卡住了，笔者建议您回去把 light-meter 的 02 和 03 章读一遍。读完再回来，那两章不长。

### 校准为什么要用 QSettings 存下来

板子放的水平面不一定水平,传感器焊装也有偏角,您按一下校准就是把当时平滑后的倾角记成零点。这个零点跟板子和放置基准绑定,换一块板、换一个面咱们就该重校,它不跟某一次开机绑定,所以笔者把它记下来,开机不用重按。第 08 章讲了文件落在哪、什么时候该重校。

### 这套教程和 #94 里的 B2、C3 什么关系

B2 敲击开关和 C3 传感仪表盘都要读 ICM-20608,`IImu`、`MockImu`、`tilt_from()` 在这里已经是现成的。您做 B2 只多一个敲击检测的算法,做 C3 多两个传感器和一个多页界面,IMU 这一块的设备层不用再动,LED 和按键的接口要补。B2 要的板上链路今天已经随 level-tool 一起通了。C3 还多一路光照传感器,那一路的板端后端今天没验,剩下的在模拟器那侧,见 [todo.md](../../../todo/todo.md)。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="../" variant="sub">← 应用项目</ChapterLink>
  <ChapterLink href="01_what_we_build.md" variant="sub">01 水平仪要做什么:需求、硬件与验收 →</ChapterLink>
</ChapterNav>

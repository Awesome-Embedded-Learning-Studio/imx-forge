---
title: 第 24 章　综合实验：准备交付自己的第一个 ARM Linux 程序
---

# 第 24 章　综合实验：准备交付自己的第一个 ARM Linux 程序

本实验把前面学过的源码阅读、构建、调试和交叉编译串起来。您会在电脑上修改光照样本程序，检查结果，再准备一份交接材料。示例只处理文本中的模拟数值，不读取传感器，也不控制 LED。电脑上的运行结果和文件检查都不等于开发板验收。

## 确认源码版本和工作副本

请准备好[卷首的五个文件](./index.md#light-lab)。如果您用的是 imx-forge 仓库，在仓库根目录查一下版本和示例是否有本地改动：

```bash
git rev-parse HEAD
git status --short -- examples/linux-lab
```

如果示例还没提交，或者您直接从书里复制了代码，单凭仓库提交号找不回手头这个版本。可以沿用第 17 章的做法，在独立练习仓库里保存它。无论从哪里取得源码，都请在工作副本里记录这五个文件的校验值：

```bash
cd ~/linux-lab/light
pwd
sha256sum Makefile light.c light.h main.c samples.txt > source.sha256
```

如果以前做过本章，先保留上一次的 `source.sha256`，以免覆盖。需要使用指定版本时，按[第 17 章](17-git-basics.md)找到对应提交，核对其中确实包含本示例，再准备新的工作副本。

目录中应有 `main.c`、`light.c`、`light.h`、`Makefile` 和 `samples.txt`。阅读它们，确认 `main` 从标准输入逐行读数，默认阈值为 100，`light_is_on` 在读数小于阈值时返回真。样本依次是 99、100、120，数值是模拟的原始计数，没有照度单位。

## 制作电脑运行基准

下面的命令均在工作副本中执行。先检查工具，再清除示例 Makefile 中列出的两套旧产物并重新构建。`make clean` 会删除 `build` 和 `build-arm` 下 Makefile 指定的目标文件及程序，请先确认它们没有需要保留的内容。

```bash
command -v make
command -v gcc
make clean
make
./build/light < samples.txt
./build/light 120 < samples.txt
```

默认阈值下，预期依次输出 `99 ON`、`100 OFF`、`120 OFF`。阈值设为 120 后，预期是 `99 ON`、`100 ON`、`120 OFF`。等于阈值仍为 `OFF`。把实际输出和构建命令保存到实验记录，作为修改前的本地基准。若找不到工具，按卷首准备环境。若找不到 Makefile，用 `pwd` 和 `ls` 确认位置。

再检查错误输入和退出状态，`echo` 必须紧跟程序执行：

```bash
printf '0\nabc\n120\n' | ./build/light
echo "$?"
```

预期标准输出只有 `0 ON`，标准错误指出第二行无效，状态为 2。两个输出流在终端上的显示先后可能不同。程序在第二行返回，不会处理第三行。若状态不是 2，确认查看的是紧接程序之后的状态，而非另一条命令的状态。

## 做一次可以撤销的修改

这次把边界条件临时改为「等于阈值也亮」，观察测试如何发现行为变化。先保存副本，如果备份已存在，请换一个新名字，不要覆盖自己的文件：

```bash
test ! -e light.c.before-lab && cp light.c light.c.before-lab
```

如果备份已经存在，命令不会复制，请换名或核实备份后再继续。打开 `light.c`，检查备份确实是修改前的文件，然后只把 `return value < threshold;` 改为 `return value <= threshold;`。保存后执行：

```bash
make
./build/light < samples.txt
```

![阈值同为 100 时，把小于改为小于等于，只有中间一行从 100 OFF 变成 100 ON](./assets/24-arm-linux-delivery/boundary.png)

图中第一次运行用的是原程序。保存改动并执行 `make` 后，再用同一份样本运行一次。两次都没给程序传参数，默认阈值都是 100。只有第二行从 `100 OFF` 变成 `100 ON`，因为这次改动只影响恰好等于阈值的读数。如果样本文件里只有 99 和 120，您能从输出里发现这次改动吗？

如果样本里有 100，结果却没变，检查您编辑的是工作副本、文件已保存，且 `make` 重新编译了 `light.c`。这次只做实验，交付前要恢复原来的判断。

恢复时，在确认备份内容正确后执行以下命令，再检查输出回到基准：

```bash
cp light.c.before-lab light.c
sha256sum -c source.sha256
make
./build/light < samples.txt
```

如果时间戳导致 Make 未重建，先确认 `make clean` 将删除的产物，再执行 `make clean` 和 `make`。保留备份到实验结束，确认无误后再由您自行处理。

## 用 GDB 检查实际参数

示例 Makefile 默认带 `-O0 -g`，方便按源码调试。检查 `command -v gdb`。如果没有 GDB，先跳过本节并在记录里注明，仍可完成电脑构建和输出比较。有 GDB 时，在终端输入 `gdb ./build/light`，再在 GDB 提示符下输入：

```text
break light_is_on
run 100 < samples.txt
print value
print threshold
continue
quit
```

首次断下时，预期 `value` 为 99，`threshold` 为 100。继续后可能再次命中断点，因为样本有多行。`quit` 可能要求确认结束尚在运行的程序。若断点未命中，检查输入文件、当前目录以及是否调试了刚构建的文件。环境不允许调试时记下错误，不要为了完成实验关闭系统安全限制。

## 交叉编译并检查文件

本节需要适合目标系统的 ARM Linux 交叉工具链。没有安装时，记录「未执行交叉构建」，保留前面的本地基准、修改与调试记录，稍后准备好工具链再继续。命令中的工具链名是示例，实际名称和目标系统的架构、浮点调用约定及库必须匹配。

```bash
command -v arm-none-linux-gnueabihf-gcc
arm-none-linux-gnueabihf-gcc --version
make BUILD=build-arm CC=arm-none-linux-gnueabihf-gcc
file build/light build-arm/light
readelf -h build-arm/light
readelf -l build-arm/light
readelf -d build-arm/light
```

电脑程序位于 `build/light`，ARM 程序位于 `build-arm/light`。分开目录可以避免混用不同架构的目标文件。如果之前已用其他编译器或选项构建过 `build-arm`，Make 未必能察觉变化。确认清理范围后运行 `make clean`，再分别重新执行 `make` 和上面的交叉构建命令。

`file` 和 ELF 文件头应显示 ARM 程序的架构，具体文字取决于工具链。程序头中的 `Requesting program interpreter` 指出动态加载器路径，动态段中的 `NEEDED` 列出直接依赖的共享库。静态链接程序可能没有这些项目，需结合实际输出判断。检查结果要与目标系统的架构、加载器路径和库版本比对，仅凭库名不能证明兼容。不要在电脑上用 `ldd` 检查陌生或跨架构的可执行文件。

如果交叉编译器找不到，检查工具链是否已准备好及其路径。如果编译失败，保存第一条错误和完整命令，检查工具链目标与头文件配置。`readelf` 不执行目标程序，不能证明程序已经在板端运行。

## 打包与交接

只有交叉构建成功后，才准备 ARM 交付包。下面创建一个单独目录，复制程序和测试输入。若目录已有旧内容，先检查并选择新的空目录，避免把旧产物一起交付：

```bash
mkdir ~/linux-lab/light-delivery &&
  cp build-arm/light samples.txt source.sha256 ~/linux-lab/light-delivery/
```

如果目录已存在，请停下检查，换一个未使用的目录名并同步修改后续命令。在新目录编写 `README.txt`，写明源码来源和版本、是否有本地改动、构建命令、交叉编译器版本、目标架构、加载器与直接依赖，以及测试输入和预期输出。说明电脑上完成了哪些检查。还没在板子上运行，就写「未做板端验收」。`source.sha256` 用来和原始源码比对，接收方必须另有那五个文件才能复查。

确认内容后，在家目录的 `linux-lab` 下打包。下面用 `test` 检查压缩包是否已经存在，避免覆盖上次的交付：

```bash
cd ~/linux-lab
test ! -e light-delivery.tar.gz &&
  tar -czf light-delivery.tar.gz light-delivery &&
  tar -tzf light-delivery.tar.gz
```

如果压缩包已存在，换个名字再打包。列表应包含程序、样本、源码校验值和说明。交给接收方前，再确认包中没有不应公开的信息。目标端仍需核对依赖，传输并运行程序。手边有板子，可以从[第一次接上调试串口](../../start/04_serial_tools_minicom.md)开始。已经有模拟器和配套镜像的读者，可以试试[QEMU 交互登录](../../emu/05_toolchain.md)。

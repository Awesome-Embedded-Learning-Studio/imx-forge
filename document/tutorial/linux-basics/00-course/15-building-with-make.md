---
title: 第 15 章　让 Make 管理我们的工程
---

# 第 15 章　让 Make 管理我们的工程

第 14 章里，您分别编译了多个 C 文件，再把目标文件链接成程序。文件变多以后，哪些文件需要重新编译，就值得交给工具管理了。本章使用 GNU Make，根据文件之间的依赖关系执行编译命令，并观察它怎样避免不必要的重复编译。

## 准备并运行工程

上一章的读数 `99` 写在 C 程序里，每换一个数都得重新编译。现在让 `main` 逐行读入样本，判断亮灭的函数保持原样。请按[卷首的准备说明](./index.md#light-lab)建好 `~/linux-lab/light`，以下命令都在这份工作副本中执行。

```bash
cd ~/linux-lab/light
ls
command -v make
command -v gcc
make
ls build
printf '99\n100\n' | ./build/light
```

目录中应有 `main.c`、`light.c`、`light.h`、`Makefile` 和 `samples.txt`。如果刚才在卷首运行过 `make`，这次可能会提示目标已是最新状态。构建后的 `build` 目录应包含 `main.o`、`light.o` 和可执行文件 `light`。最后一条命令的输出应为：

```text
99 ON
100 OFF
```

程序逐行读取 0 到 65535 的数。默认阈值是 100，小于阈值时输出 `ON`，否则输出 `OFF`。也可以给程序一个阈值参数：

```bash
printf '99\n100\n' | ./build/light 99
```

这时两行都应输出 `OFF`。如果 `command -v` 没有显示工具路径，请回到卷首检查开发环境的准备步骤。如果 `make` 提示找不到 Makefile，请用 `pwd` 和 `ls` 确认当前目录是工作副本。

## 目标、依赖和命令

Make 读取名为 `Makefile` 的文件，其中一条规则通常长这样：

```makefile
目标: 依赖
	命令
```

这里的命令行以实际的 Tab 字符开头，不是四个空格。目标通常是要生成的文件，依赖是生成它所需的文件，命令则告诉 Make 怎样生成它。例如，下面是一条便于阅读的示意规则，并不要求您替换示例的 Makefile：

```makefile
build/light: build/main.o build/light.o
	$(CC) build/main.o build/light.o -o build/light
```

`build/light` 依赖两个目标文件。Make 在处理链接前会先更新它们，随后在可执行文件不存在或依赖比它更新时执行链接命令。默认执行哪个目标由 Makefile 决定，通常是第一个普通目标。打开示例文件，找到生成 `build/light` 的规则和它的依赖：

```bash
less Makefile
```

如果您自己编辑规则后看到 `missing separator`，检查命令行的行首是否为真正的 Tab。修改前先保留自己的工作，再重新执行 `make`。`Makefile` 拼写也区分大小写。

## 看增量构建

构建一次之后直接再运行：

```bash
make
make
```

如果源文件和构建产物都没有更新，第二次通常会提示目标已是最新状态，或不再执行编译命令。Make 主要通过比较目标与依赖的修改时间判断是否需要重建，它不会逐字比较文件内容。

现在仅更新一个源文件的修改时间，再观察命令：

```bash
touch light.c
make
```

如果 Makefile 已声明对应依赖，您应看到 `light.o` 重新编译，随后程序重新链接，而不必重新编译没有变化的 `main.o`。`touch` 在这里仅更新工作副本的时间戳，并不改变源码内容。

头文件也要记入依赖。`main.c` 和 `light.c` 都使用 `light.h` 时，修改这个头文件可能影响两个目标文件：

```bash
touch light.h
make
```

![更新 light.c 后只编译 light.c，更新 light.h 后编译 main.c 和 light.c，两次都重新链接](./assets/15-building-with-make/rebuild.png)

找出带 `-c` 的命令。上半部分只有一条，下半部分多了编译 `main.c` 的那一条。两次的最后一行都出现了 `build/main.o`，但那是链接时用到了它，不能据此判断它刚刚重新编译过。

如果更新头文件后没有重新编译两个源文件，请查看 Makefile 中的头文件依赖，或者编译器生成的依赖文件是否被 Makefile 包含。只写 `.c` 依赖会漏掉头文件变更。文件系统的时间戳精度或时间异常也可能影响判断，实验时若结果不明显，等待一秒后再次 `touch` 并构建。

## 变量与模式规则

Makefile 可以用变量集中保存编译器、选项和目标文件列表。下面是独立示意，具体内容请以示例中的 Makefile 为准：

```makefile
CC = gcc
CFLAGS = -Wall -Wextra -O0 -g
OBJS = build/main.o build/light.o

build/light: $(OBJS)
	$(CC) $(OBJS) -o $@

build/%.o: %.c light.h
	$(CC) $(CFLAGS) -c $< -o $@
```

`$(CC)` 和 `$(CFLAGS)` 引用变量。模式规则里的 `%` 匹配文件名中相同的部分，例如 `build/light.o` 对应 `light.c`。`$@` 表示当前目标，`$<` 表示第一个依赖，`$^` 表示去重后的全部普通依赖。示例的编译命令用 `$<` 只传入 C 文件，避免把 `light.h` 当成独立的源文件一起编译。

这里把 `light.h` 写在模式规则里，是为了清楚地演示这个小工程的依赖。工程变大后，可以让编译器生成头文件依赖并让 Makefile 读取它们。变量和模式规则减少重复，但是不会自动发现所有头文件依赖。

## 输出目录、清理和编译选项

源文件留在工程目录，目标文件与程序放进 `build/`，方便区分源码和生成物。构建命令必须在写入 `build/main.o` 之前创建目录。Makefile 可以使用 `mkdir -p build`，也可以用目录目标配合仅顺序依赖来保证目录存在。目录本身的时间变化不应该导致所有目标文件反复重编。

```bash
make clean
make
ls build
```

`make clean` 执行 Makefile 定义的清理动作。清理前请查看该规则删除的路径，尤其是在改过 Makefile 之后。`clean` 常被声明为 `.PHONY`，这样即使存在同名文件，Make 仍会执行清理规则。

编译调试版本时，传入 `-O0` 关闭优化，`-g` 加入调试信息：

```bash
make clean
make CFLAGS='-O0 -g'
printf '99\n100\n' | ./build/light
```

命令行里的变量赋值会覆盖 Makefile 的普通赋值。Make 通常不会因为变量内容改变而判定目标过期，所以切换编译选项前先清理。上面的赋值也会替换 Makefile 中原有的 `CFLAGS`，如果需要其他警告选项，请明确一并传入。

## CMake 选读

CMake 是生成构建系统的工具，可以根据 `CMakeLists.txt` 生成供 Make 或其他构建工具使用的文件。它适合需要支持多种平台或较大工程的场景。CMake 并不取代编译器，也不要求您为这个小练习安装或配置它。本章先掌握目标、依赖和编译命令，以后阅读 CMake 工程时仍会用到这些概念。

## 练习

1. 在工作副本中运行 `make` 两次，记录第二次有没有执行编译命令。更新 `light.c` 的时间戳后再构建，解释哪些产物需要更新。
2. 更新 `light.h` 的时间戳，检查两个目标文件是否重新编译。如果没有，找出示例 Makefile 如何声明依赖，并说明漏掉头文件可能产生什么结果。
3. 在不改源文件的情况下，清理并使用 `make CFLAGS='-O0 -g'` 重新构建。运行程序，检查阈值 100 两侧的输出，再用 `make clean` 清除生成物。

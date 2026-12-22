# 光照样本练习

[第一卷](../../document/tutorial/linux-basics/00-course/index.md)的电脑练习只读文本，不访问传感器或 LED。样本是原始计数的模拟值，没有照度单位。

在这个目录运行：

```sh
make
./build/light < samples.txt
./build/light 120 < samples.txt
```

每行输入一个 0 到 65535 的十进制整数。默认阈值是 100，低于阈值才亮。把阈值改成 120 后，第二行从 `100 OFF` 变成 `100 ON`，第三行仍是 `120 OFF`。交互输入时在空行按 Ctrl+D 结束，不要提交空行。

无效参数或读数会使程序报错并返回 2，读写失败返回 1。试试 `printf '0\nabc\n120\n' | ./build/light`，只有第一行应产生判断，错误信息指出第二行有问题。紧接着执行 `echo "$?"` 检查退出状态。

准备好 ARM Linux 工具链后，用另一个输出目录编译，避免复用电脑的目标文件：

```sh
make BUILD=build-arm CC=arm-none-linux-gnueabihf-gcc
file build/light build-arm/light
```

`make clean` 清理这两套编译结果。检查文件架构并不能证明应用在目标系统上运行过。

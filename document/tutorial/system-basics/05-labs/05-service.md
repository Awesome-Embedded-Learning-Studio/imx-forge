# 让 init 在开机时启动应用

第一卷的 `/init` 打印完结果就请求关机了。如果您想让采样程序算完以后正常 `return`，又希望有人能查到它的退出状态，该怎样安排进程？咱们这次让另一个程序担任 PID 1，而把采样程序安放到了 `/sample` 这个位置。

## 不登录也能启动应用

请您在开发电脑的仓库根目录里沿用[第一卷的实验设置](../01-system/06-first-boot.md)。咱们准备的 `service` 镜像里有两个静态程序，里面没有登录服务的席位，也不需要 Shell 的参与。

```bash
bash examples/system-basics/rootfs.sh build service
debugfs -R 'ls -l /' "$LAB_OUT/service.ext4"
bash examples/system-basics/rootfs.sh run service
```

请您找一找两个文件名，再跟笔者的串口摘录对照。子进程的编号由运行时分配，您的结果不一定是 `30`。

```text
Run /init as init process
/init: starting /sample
/sample: pid=30 parent=1
/init: sample exit=0
reboot: Power down
```

## 哪一行能证明程序已经运行了

请您打开 [service.c](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/service.c)，咱们从 `fork()` 这一调用往下读。`starting /sample` 写在创建子进程的动作之前，咱们即使看见了它也不知道 `fork` 和 `exec` 会不会成功。

```c
if (child == 0) {
    execl("/sample", "/sample", (char *)NULL);
    perror("exec /sample");
    _exit(127);
}
```

还记得[程序替换实验](../03-kernel/04-process.md)里的 `execl` 吗？如果执行成功了，子进程就开始运行 [sample.c](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/sample.c) 编出的程序。`parent=1` 是它自己调用 `getppid()` 取得的结果。假如替换失败了，咱们会在子进程里报告原因并返回状态 `127`。

进了父进程这一边，您可以沿 `waitpid` 的手册找到 `WIFEXITED` 和 `WEXITSTATUS`。前者判断的是子进程是不是正常退出，后者才是从等待结果里提取退出码的。请您对照 [waitpid 手册](https://man7.org/linux/man-pages/man2/wait.2.html) 里的限制：

```text
This macro should be employed only if WIFEXITED returned true.
```

`only if` 限定的是 `WEXITSTATUS` 的使用条件。咱们遇到子进程因信号而终止的情况，程序就会走到处理信号的另一个分支里去，并用 `WTERMSIG` 读出信号的编号。您不能直接把 `waitpid` 写回的整个整数当成子程序的返回值。

## 让程序自己报告一次失败

您可以在 `examples/system-basics/sample.c` 的 `main` 结尾把 `return 0` 暂时改成 `return 7`。重新执行本篇开头的 `build service` 和 `run service`，请您预测父进程那行输出的变化。等您的实验做完之后，就请您把原来的值改回来，并重新把 `service.ext4` 构建好了。

这里咱们验证的是开机运行一次应用并回收它。您要做长期运行的服务，还需要考虑什么时候重试、怎样响应停止请求、设备还没准备好怎么办。这样的短程序并没有实现这些功能，也不能替代板级系统的服务管理。

接下来咱们保留这个根文件系统，改由下一章的 [U-Boot 从磁盘读出内核](06-boot.md)。

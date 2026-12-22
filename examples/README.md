# Example

这个文件夹放的是例子相关的程序，为了解耦合，确保花式的依赖都能测试，这里的example就单独进行维护，Fork了本IMX-Forge做自己依赖测试的朋友可以利用这里的程序测试自己的包是否正常。因为Example是单独维护，不会放到scripts/下做自动化，而是反过来，在这里做自动化脚本，按照需求运行。

目前按照大纲，主要是分为三个部分：
1. system，纯Linux系统依赖App（任何无依赖Or轻依赖的App）
2. Qt（任何QtApp）
3. driver（跟设备驱动联动的测试）
4. 和一个复合的，如果是多方面的project（较大型的项目工程）

## 第一卷的电脑练习

在 [linux-lab](linux-lab/) 中用 C 程序读取光照样本，练习本地构建、调试和交叉编译。不需要 Qt 或开发板。

## common/ —— 共用的设备层

[common/](common/README.md) 放板上外设的接口、Mock 和真机实现（AP3216C 光照、ICM-20608 六轴、蜂鸣器），项目 `add_subdirectory` 进来就能用。电脑上默认跑 Mock 不用接板子，板子上默认读 `/dev` 节点，`--mock` / `--real` 可以强制。[light-meter](light-meter/) 和 [level-tool](level-tool/) 都接在上面。

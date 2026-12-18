# CMake 工具链文件: i.MX6ULL (ARM Cortex-A7) 交叉编译
#
# 用法 (在 examples/<项目>/ 下):
#   cmake -B build-cross -DCMAKE_TOOLCHAIN_FILE=../common/cmake/arm-imx6ull-toolchain.cmake
#   cmake --build build-cross
#
# 路径按本机 imx-forge 的约定: 工具链在 /opt/arm-gnu-toolchain, 交叉 Qt 在 out/third_party/qt6-imx6ull,
# 桌面 Qt (供 moc / uic / rcc 这些宿主工具用) 在 host/qt6-host。换机器改这三行。

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(TOOLCHAIN_DIR /opt/arm-gnu-toolchain)
set(TOOLCHAIN_PREFIX arm-none-linux-gnueabihf-)

set(CMAKE_C_COMPILER   ${TOOLCHAIN_DIR}/bin/${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_DIR}/bin/${TOOLCHAIN_PREFIX}g++)
set(CMAKE_AR           ${TOOLCHAIN_DIR}/bin/${TOOLCHAIN_PREFIX}ar)
set(CMAKE_STRIP        ${TOOLCHAIN_DIR}/bin/${TOOLCHAIN_PREFIX}strip)
set(CMAKE_RANLIB       ${TOOLCHAIN_DIR}/bin/${TOOLCHAIN_PREFIX}ranlib)

# 交叉编译版的 Qt6, 和板上 rootfs 里的同一份
set(CROSS_QT6_DIR /home/charliechen/imx-forge/out/third_party/qt6-imx6ull)
set(CMAKE_PREFIX_PATH ${CROSS_QT6_DIR} CACHE PATH "" FORCE)

# 库和头文件只在目标 root 里找, 程序 (moc 等) 用宿主的
set(CMAKE_FIND_ROOT_PATH ${CROSS_QT6_DIR})
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# Qt6 交叉编译要指明宿主 Qt 在哪, 它从那里拿 moc / rcc
set(QT_HOST_PATH /home/charliechen/imx-forge/host/qt6-host CACHE PATH "" FORCE)

set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -march=armv7-a -mfloat-abi=hard -mfpu=neon")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv7-a -mfloat-abi=hard -mfpu=neon")

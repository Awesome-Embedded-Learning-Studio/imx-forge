# examples/common —— examples 共用的设备层
#
# 板上每种外设一个接口, 配 Mock 和真机两个实现。项目这样接进来:
#
#   add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common common)
#   target_link_libraries(your_app PRIVATE imx_forge_devices)
#
# 然后 #include "device/factory.h", 用 --mock / --real 在运行时切后端。
#
# 真机后端全是 POSIX open/read/write, Windows 不编, 那边 --real 退回 Mock。
cmake_minimum_required(VERSION 3.19)
project(imx_forge_devices LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(imx_forge_devices STATIC
    device/backend.cpp
    device/factory.cpp
    device/mock/mock_light_sensor.cpp
    device/mock/mock_imu.cpp
    device/mock/mock_beeper.cpp
)

target_include_directories(imx_forge_devices PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(imx_forge_devices PUBLIC cxx_std_23)

# 这个库不碰 Qt, 父项目开了 AUTOMOC 也不要扫它
set_target_properties(imx_forge_devices PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)

if(NOT WIN32)
    target_sources(imx_forge_devices PRIVATE
        device/real/ap3216c.cpp
        device/real/icm20608.cpp
        device/real/beep.cpp
    )
    target_compile_definitions(imx_forge_devices PUBLIC IMXFORGE_HAS_REAL=1)
endif()

# 不依赖 Qt 的小冒烟测试, 跑 Mock 看数据落在契约区间里
enable_testing()
add_executable(imx_forge_devices_smoke tests/mock_smoke.cpp)
target_link_libraries(imx_forge_devices_smoke PRIVATE imx_forge_devices)
add_test(NAME mock_smoke COMMAND imx_forge_devices_smoke)

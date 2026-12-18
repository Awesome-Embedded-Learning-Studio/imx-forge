cmake_minimum_required(VERSION 3.19)
project(light-meter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# 共享设备层: 光照传感器的接口 + Mock + 真机 (/dev/ap3216c)。
# 后端在运行时用 --mock / --real 切, 不给就按设备节点在不在自动选。
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common common)
enable_testing()   # 顶上开一次, ctest 从构建目录就能跑到 common 的 mock_smoke

qt_add_executable(light-meter
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ui/breathing_overlay.cpp
    ui/breathing_overlay.h
    ui/chart_view.cpp
    ui/chart_view.h
)

target_include_directories(light-meter PRIVATE ui/)

# 源文件为 UTF-8(无 BOM), 含中文; 告知 MSVC 以 UTF-8 解释源与执行字符集。
if(MSVC)
    target_compile_options(light-meter PRIVATE /utf-8)
endif()

target_link_libraries(light-meter
    PRIVATE
        Qt::Core
        Qt::Widgets
        imx_forge_devices
)

install(TARGETS light-meter
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET light-meter
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

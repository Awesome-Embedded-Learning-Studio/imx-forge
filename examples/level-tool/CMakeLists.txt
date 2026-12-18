cmake_minimum_required(VERSION 3.19)
project(level-tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# 共享设备层: IImu (ICM-20608) + IBeeper 的接口、Mock 和真机。
# 后端在运行时用 --mock / --real 切, 不给就按设备节点在不在自动选。
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common common)

qt_add_executable(level-tool
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    level_logic.h
    ui/bubble_view.cpp
    ui/bubble_view.h
)

target_include_directories(level-tool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# 源文件为 UTF-8(无 BOM), 含中文; 告知 MSVC 以 UTF-8 解释源与执行字符集。
if(MSVC)
    target_compile_options(level-tool PRIVATE /utf-8)
endif()

target_link_libraries(level-tool
    PRIVATE
        Qt::Core
        Qt::Widgets
        imx_forge_devices
)

install(TARGETS level-tool
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET level-tool
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# 算法层冒烟测试, 不依赖 Qt: 倾角反推、平滑起步、校准归零、回差不抖
enable_testing()
add_executable(level_logic_smoke tests/level_logic_smoke.cpp)
target_include_directories(level_logic_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(level_logic_smoke PRIVATE imx_forge_devices)
add_test(NAME level_logic_smoke COMMAND level_logic_smoke)

# ---- MemoryImageKit 组件入口 ----

# 独立构建自举:被顶层 CMakeLists.txt 引用时 COMP_BUILD_EXAMPLES 已定义,跳过本块;
# 直接对本目录 cmake 时,自备 Qt 依赖与开关默认值,使组件可独立编译运行。
if(NOT DEFINED COMP_BUILD_EXAMPLES)
    cmake_minimum_required(VERSION 3.16)
    project(memory_image_kit LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
    find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Qml Quick)
    enable_testing()
    set(COMP_BUILD_EXAMPLES ON)
    set(COMP_BUILD_TESTS ON)
endif()

# 库源码
add_subdirectory(src)

# 示例 app（受顶层 COMP_BUILD_EXAMPLES 控制）
if(COMP_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()

# 单测（受顶层 COMP_BUILD_TESTS 控制）
if(COMP_BUILD_TESTS)
    add_subdirectory(tests)
endif()

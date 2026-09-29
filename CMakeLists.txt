cmake_minimum_required(VERSION 3.16)
project(ComponentLib
    VERSION 0.1.0
    DESCRIPTION "可复用 Qt/C++ 组件库集合"
    LANGUAGES CXX
)

# ---- 全局设置 ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 启用 ctest(COMP_BUILD_TESTS=ON 时各组件 tests/ 下的 add_test 生效)
enable_testing()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

# ---- Qt 路径提示（覆盖：-DCMAKE_PREFIX_PATH=/path/to/qt）----
if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(_QT_CANDIDATE "/opt/Qt5.15.2/5.15.2/gcc_64")
    if(EXISTS "${_QT_CANDIDATE}")
        list(APPEND CMAKE_PREFIX_PATH "${_QT_CANDIDATE}")
    endif()
    unset(_QT_CANDIDATE)
endif()
set(QT_DEFAULT_MAJOR_VERSION 5)
find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Qml Quick Concurrent)

# ---- 组件选择开关 ----
# 每新增组件在此加一个 option，并在下方 add_subdirectory。
option(COMP_BUILD_EXAMPLES   "编译各组件示例 app"           ON)
option(COMP_BUILD_LOADING_KIT "编译 LoadingKit 组件"       ON)
option(COMP_BUILD_TRANSLATOR  "编译 Translator 组件"       ON)
option(COMP_BUILD_MSGBUS      "编译 MsgBus 组件"           ON)
option(COMP_BUILD_MEMORY_IMAGE_KIT "编译 MemoryImageKit 组件" ON)
option(COMP_BUILD_TESTS       "编译各组件单测"              OFF)

# 已启用组件列表（供状态汇总与下游使用）
set(COMP_ENABLED_COMPONENTS "")

# ---- 组件子目录 ----
if(COMP_BUILD_LOADING_KIT)
    add_subdirectory(components/loading_kit)
    list(APPEND COMP_ENABLED_COMPONENTS loading_kit)
endif()

if(COMP_BUILD_TRANSLATOR)
    add_subdirectory(components/translator)
    list(APPEND COMP_ENABLED_COMPONENTS translator)
endif()

if(COMP_BUILD_MSGBUS)
    add_subdirectory(components/msgbus)
    list(APPEND COMP_ENABLED_COMPONENTS msgbus)
endif()

if(COMP_BUILD_MEMORY_IMAGE_KIT)
    add_subdirectory(components/memory_image_kit)
    list(APPEND COMP_ENABLED_COMPONENTS memory_image_kit)
endif()

# ---- 新组件模板（取消注释并按需修改）----
# option(COMP_BUILD_XXX "编译 XXX 组件" OFF)
# if(COMP_BUILD_XXX)
#     add_subdirectory(components/xxx)
#     list(APPEND COMP_ENABLED_COMPONENTS xxx)
# endif()

# ---- 状态汇总 ----
list(LENGTH COMP_ENABLED_COMPONENTS _comp_count)
message(STATUS "========== ComponentLib ==========")
message(STATUS "Enabled components (${_comp_count}): ${COMP_ENABLED_COMPONENTS}")
message(STATUS "Examples: ${COMP_BUILD_EXAMPLES}")
message(STATUS "Tests: ${COMP_BUILD_TESTS}")
message(STATUS "==================================")

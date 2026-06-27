cmake_minimum_required(VERSION 3.16)
project(LoadingKit
    VERSION 0.1.0
    DESCRIPTION "Reusable Qt loading component kit (GlobalLoading + LoadingGuard + AsyncTaskRunner)"
    LANGUAGES CXX
)

# ---- Global settings ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

# ---- Qt hint (override with -DCMAKE_PREFIX_PATH=...) ----
# 系统默认安装位置；若 Qt 在别处，传 -DCMAKE_PREFIX_PATH=/path/to/qt
if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(_QT_CANDIDATE "/opt/Qt5.15.2/5.15.2/gcc_64")
    if(EXISTS "${_QT_CANDIDATE}")
        list(APPEND CMAKE_PREFIX_PATH "${_QT_CANDIDATE}")
    endif()
    unset(_QT_CANDIDATE)
endif()

set(QT_DEFAULT_MAJOR_VERSION 5)
find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Qml Quick Concurrent)

# ---- Options ----
option(LOADING_KIT_BUILD_APP "Build the example app" ON)

# ---- Subdirectories ----
add_subdirectory(src)

if(LOADING_KIT_BUILD_APP)
    add_subdirectory(app)
endif()

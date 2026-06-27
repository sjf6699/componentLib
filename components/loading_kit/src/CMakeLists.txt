# ---- LoadingKit 静态库 ----
set(LOADING_KIT_SOURCES
    loadingvm.cpp
    loadingguard.cpp
    asynctaskhelper.cpp
)

set(LOADING_KIT_HEADERS
    loading_global.h
    loading_kit.h
    loadingvm.h
    loadingguard.h
    asynctaskhelper.h
)

# QML 资源（资源名 loadingkit，由 Q_INIT_RESOURCE(loadingkit) 强制链接）
qt5_add_resources(LOADING_KIT_QRC qml/loadingkit.qrc)

add_library(loading_kit STATIC
    ${LOADING_KIT_SOURCES}
    ${LOADING_KIT_HEADERS}
    ${LOADING_KIT_QRC}
)

add_library(LoadingKit::loading_kit ALIAS loading_kit)

target_include_directories(loading_kit
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(loading_kit
    PUBLIC
        Qt5::Core
        Qt5::Gui
        Qt5::Qml
        Qt5::Quick
        Qt5::Concurrent
)

# 如需导出共享库，编译 lib 时定义 LOADING_KIT_SHARED + LOADING_KIT_BUILD_LIB
if(LOADING_KIT_SHARED)
    target_compile_definitions(loading_kit PRIVATE LOADING_KIT_BUILD_LIB LOADING_KIT_SHARED)
endif()

# ---- 安装规则 ----
include(GNUInstallDirs)
install(TARGETS loading_kit
    EXPORT LoadingKitTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES ${LOADING_KIT_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/loading_kit)
install(DIRECTORY qml/ DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/loading_kit/qml
        FILES_MATCHING PATTERN "*.qml")

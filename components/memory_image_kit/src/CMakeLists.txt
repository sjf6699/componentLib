# ---- MemoryImageKit 静态库 ----
set(MEMORY_IMAGE_KIT_SOURCES
    image_store.cpp
    image_source_adapter.cpp
    image_painter_item.cpp
    memory_image_kit.cpp
)

set(MEMORY_IMAGE_KIT_HEADERS
    memory_image_global.h
    memory_image_kit.h
    memory_manager.h
    image_store.h
    image_source_adapter.h
    image_painter_item.h
)

add_library(memory_image_kit STATIC
    ${MEMORY_IMAGE_KIT_SOURCES}
    ${MEMORY_IMAGE_KIT_HEADERS}
)

add_library(MemoryImageKit::memory_image_kit ALIAS memory_image_kit)

target_include_directories(memory_image_kit
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(memory_image_kit
    PUBLIC
        Qt5::Core
        Qt5::Gui
        Qt5::Qml
        Qt5::Quick
)

# 如需导出共享库，编译 lib 时定义 MEMORY_IMAGE_KIT_SHARED + MEMORY_IMAGE_KIT_BUILD_LIB
if(MEMORY_IMAGE_KIT_SHARED)
    target_compile_definitions(memory_image_kit PRIVATE MEMORY_IMAGE_KIT_BUILD_LIB MEMORY_IMAGE_KIT_SHARED)
endif()

# ---- 安装规则 ----
include(GNUInstallDirs)
install(TARGETS memory_image_kit
    EXPORT MemoryImageKitTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES ${MEMORY_IMAGE_KIT_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/memory_image_kit)

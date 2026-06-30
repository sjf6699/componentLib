# ---- Translator 静态库 ----
set(TRANSLATOR_SOURCES
    trans.cpp
    csvtranslationreader.cpp
)

set(TRANSLATOR_HEADERS
    translation_global.h
    translation_kit.h
    trans.h
    csvtranslationreader.h
)

add_library(translator STATIC
    ${TRANSLATOR_SOURCES}
    ${TRANSLATOR_HEADERS}
)

add_library(Tool::translator ALIAS translator)

target_include_directories(translator
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(translator
    PUBLIC
        Qt5::Core
        Qt5::Qml
)

# 如需导出共享库,编译 lib 时定义 TRANSLATOR_SHARED + TRANSLATOR_BUILD_LIB
if(TRANSLATOR_SHARED)
    target_compile_definitions(translator PRIVATE TRANSLATOR_BUILD_LIB TRANSLATOR_SHARED)
endif()

# ---- 安装规则 ----
include(GNUInstallDirs)
install(TARGETS translator
    EXPORT TranslatorTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES ${TRANSLATOR_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/translator)

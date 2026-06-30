# ---- MsgBus 静态库 ----
add_library(msgbus STATIC
    object.cpp
    bus.cpp
    threads.cpp
)

target_include_directories(msgbus PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# 库内编译标记，用于共享库符号导出
target_compile_definitions(msgbus PRIVATE MSGBUS_BUILD_LIB)

find_package(Qt5 5.15 REQUIRED COMPONENTS Core)
target_link_libraries(msgbus PUBLIC Qt5::Core)

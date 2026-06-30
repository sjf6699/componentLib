qt5_add_resources(APP_QRC app.qrc)

add_executable(translator_demo
    main.cpp
    demovm.h
    ${APP_QRC}
)

target_link_libraries(translator_demo
    PRIVATE
        translator
        Qt5::Core
        Qt5::Gui
        Qt5::Qml
        Qt5::Quick
)

# 拷贝示例 CSV 到构建目录,运行时从 applicationDirPath()/data 加载
file(COPY data DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

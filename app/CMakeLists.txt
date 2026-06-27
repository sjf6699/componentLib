qt5_add_resources(APP_QRC app.qrc)

add_executable(loading_kit_demo
    main.cpp
    demovm.h
    ${APP_QRC}
)

target_link_libraries(loading_kit_demo
    PRIVATE
        loading_kit
        Qt5::Core
        Qt5::Gui
        Qt5::Qml
        Qt5::Quick
)

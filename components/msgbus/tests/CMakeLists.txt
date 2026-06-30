find_package(Qt5 5.15 REQUIRED COMPONENTS Test)

add_executable(test_msgbus test_msgbus.cpp)
target_link_libraries(test_msgbus PRIVATE msgbus Qt5::Core Qt5::Test)

add_test(NAME msgbus_test COMMAND test_msgbus)

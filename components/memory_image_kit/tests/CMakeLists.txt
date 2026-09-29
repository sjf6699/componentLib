find_package(Qt5 5.15 COMPONENTS Test Gui REQUIRED)

add_executable(test_memory_manager test_memory_manager.cpp)
target_link_libraries(test_memory_manager PRIVATE memory_image_kit Qt5::Test Qt5::Gui)
add_test(NAME memory_image_kit_memory_manager COMMAND test_memory_manager)

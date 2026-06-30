find_package(Qt5 5.15 COMPONENTS Test REQUIRED)

add_executable(test_csvreader test_csvreader.cpp)
target_link_libraries(test_csvreader PRIVATE translator Qt5::Test)
add_test(NAME translator_csvreader COMMAND test_csvreader)

add_executable(test_trans test_trans.cpp)
target_link_libraries(test_trans PRIVATE translator Qt5::Test)
add_test(NAME translator_trans COMMAND test_trans)

# tests for the scheduling algorithms
qt_add_executable(test_scheduler scheduler/driver.cpp)
target_link_libraries(test_scheduler PRIVATE libmedoffice Qt6::Test)
target_compile_options(test_scheduler PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME scheduler COMMAND test_scheduler)

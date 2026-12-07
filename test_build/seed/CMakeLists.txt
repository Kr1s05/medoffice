# Sample data for manual testing. Not part of the project: builds the
# library and a small program that fills a database through its API.
cmake_minimum_required(VERSION 4.0.0)
project(medoffice_seed)
set(CMAKE_CXX_STANDARD 20)
find_package(Qt6 REQUIRED COMPONENTS Core Gui PrintSupport Sql)
qt_standard_project_setup()
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../libmedoffice lib)
qt_add_executable(seed seed.cpp)
target_link_libraries(seed PRIVATE libmedoffice)

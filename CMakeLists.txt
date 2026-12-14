cmake_minimum_required(VERSION 3.21)

project(HelloMeeting VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(HelloMeeting
    src/main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

target_include_directories(HelloMeeting PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(HelloMeeting PRIVATE Qt6::Widgets)

set_target_properties(HelloMeeting PROPERTIES WIN32_EXECUTABLE ON)

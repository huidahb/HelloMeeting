cmake_minimum_required(VERSION 3.21)

project(HelloMeeting VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

#自动设置 CMAKE_AUTOMOC、CMAKE_AUTOUIC、CMAKE_AUTORCC 等变量。
qt_standard_project_setup()     

#导入声网 RTC SDK 的 cmake 封装，定义 agora_rtc 目标。
include(cmake/AgoraSDK.cmake)   

qt_add_executable(HelloMeeting
    src/main.cpp
    src/rtc/AgoraEngine.h
    src/rtc/AgoraEngine.cpp
    src/ui/JoinDialog.h
    src/ui/JoinDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/ShareDialog.h
    src/ui/ShareDialog.cpp
)

target_include_directories(HelloMeeting PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(HelloMeeting PRIVATE Qt6::Widgets agora_rtc)

# 生成 Windows GUI 应用程序，避免弹出黑色控制台窗口。
set_target_properties(HelloMeeting PROPERTIES WIN32_EXECUTABLE ON)

# 把 SDK 的 dll 铺到 exe 旁边，运行时无需依赖 PATH
if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.26")
    set(_agora_copy copy_directory_if_different)
else()
    set(_agora_copy copy_directory)
endif()

add_custom_command(TARGET HelloMeeting POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E ${_agora_copy}
            "${AGORA_ROOT}/x86_64" "$<TARGET_FILE_DIR:HelloMeeting>"
)

# 本地凭据文件不入库，配置时同步到输出目录
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/agora.ini")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/config/agora.ini"
        "${CMAKE_BINARY_DIR}/config/agora.ini"
        COPYONLY)
endif()

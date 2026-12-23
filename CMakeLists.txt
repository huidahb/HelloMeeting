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
    src/app/MeetingController.h
    src/app/MeetingController.cpp
    src/rtc/AgoraEngine.h
    src/rtc/AgoraEngine.cpp
    src/ui/JoinDialog.h
    src/ui/JoinDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/ShareDialog.h
    src/ui/ShareDialog.cpp
    src/ui/ShareNoticeBar.h
    src/ui/ShareNoticeBar.cpp
    src/ui/FramelessWindow.h
    src/ui/FramelessWindow.cpp
    src/ui/TitleBar.h
    src/ui/TitleBar.cpp
    src/ui/BottomBar.h
    src/ui/BottomBar.cpp
)

# 图标资源：显式用 qt_add_resources 编译，避免依赖 AUTORCC 的隐式行为。
# FILES 是相对项目根的实际文件路径；BASE 是"资源别名去前缀"的基准：
# 去掉 BASE("resources") 前缀后，别名变成 titlebar/logo.png，加 PREFIX "/" => :/titlebar/logo.png
qt_add_resources(HelloMeeting "app_resources"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/style.qss
        resources/titlebar/logo.png
        resources/titlebar/min.svg
        resources/titlebar/min_hover.svg
        resources/titlebar/maximize.svg
        resources/titlebar/maximize_hover.svg
        resources/titlebar/restore.svg
        resources/titlebar/restore_hover.svg
        resources/titlebar/close.svg
        resources/titlebar/close_hover.svg
        resources/bottombar/microfeng_open.svg
        resources/bottombar/microfeng_open_hover.svg
        resources/bottombar/microfeng_close.svg
        resources/bottombar/microfeng_close_hover.svg
        resources/bottombar/camera_open.svg
        resources/bottombar/camera_open_hover.svg
        resources/bottombar/camera_close.svg
        resources/bottombar/camera_close_hover.svg
        resources/bottombar/screen_share.svg
        resources/bottombar/screen_share_hover.svg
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

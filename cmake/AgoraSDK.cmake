# 声网 RTC SDK 的导入封装。
# 只描述"去哪找文件"，不写死版本号：升级 SDK 只需替换 third_party/agora/ 下的二进制。

set(AGORA_ROOT "${PROJECT_SOURCE_DIR}/third_party/agora")

if(NOT EXISTS "${AGORA_ROOT}/include/IAgoraRtcEngine.h")
    message(FATAL_ERROR
        "缺少声网 SDK 头文件。请把 SDK 包的 sdk/high_level_api/include 拷到 ${AGORA_ROOT}/include")
endif()

add_library(agora_rtc SHARED IMPORTED)

set_target_properties(agora_rtc PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${AGORA_ROOT}/include"
    IMPORTED_IMPLIB   "${AGORA_ROOT}/x86_64/agora_rtc_sdk.dll.lib"
    IMPORTED_LOCATION "${AGORA_ROOT}/x86_64/agora_rtc_sdk.dll"
)

cmake_minimum_required(VERSION 3.16)

if(DEFINED ENV{IDF_PATH})
    # ESP32-S3 纯 C 固件构建模式（基于 ESP-IDF）
    set(PROJECT_VER "0.1.0")
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/src")
    include($ENV{IDF_PATH}/tools/cmake/project.cmake)
    project(NezhaCyberWifiSec)
else()
    # 宿主机纯 C11 本地编译与测试模式
    project(NezhaCyberWifiSec
        VERSION 0.1.0
        DESCRIPTION "哪吒无线安全审计固件（ESP32-S3 纯 C / ESP-IDF + 宿主机 CMake）"
        LANGUAGES C
    )

    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "构建类型" FORCE)
    endif()

    add_executable(nezha_cyber_wifisec
        src/nezha_cyber_wifisec.c
    )

    target_include_directories(nezha_cyber_wifisec
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/platform"
    )

    if(APPLE)
        target_compile_definitions(nezha_cyber_wifisec PRIVATE NEZHA_PLATFORM_MACOS)
    elseif(UNIX)
        target_compile_definitions(nezha_cyber_wifisec PRIVATE NEZHA_PLATFORM_LINUX)
    elseif(WIN32)
        target_compile_definitions(nezha_cyber_wifisec PRIVATE NEZHA_PLATFORM_WINDOWS)
    endif()

    if(MSVC)
        target_compile_options(nezha_cyber_wifisec PRIVATE /W4)
    else()
        target_compile_options(nezha_cyber_wifisec PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    set_target_properties(nezha_cyber_wifisec PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    include(GNUInstallDirs)
    install(TARGETS nezha_cyber_wifisec
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
endif()

cmake_minimum_required(VERSION 3.16)

option(NEZHA_ENABLE_LAB "Enable the Wi-Fi portal and lab radio operations" OFF)
option(NEZHA_ENABLE_ACTIVE_TX "Enable portal deauth transmission" OFF)
option(NEZHA_ESP32S3_RAW_DEAUTH_BACKEND
       "Enable the ESP32-S3 raw frame sanity-check override backend" OFF)

if(NEZHA_ENABLE_ACTIVE_TX AND NOT NEZHA_ENABLE_LAB)
    message(FATAL_ERROR "NEZHA_ENABLE_ACTIVE_TX requires NEZHA_ENABLE_LAB=ON")
endif()

if(NEZHA_ESP32S3_RAW_DEAUTH_BACKEND AND NOT NEZHA_ENABLE_ACTIVE_TX)
    message(FATAL_ERROR "NEZHA_ESP32S3_RAW_DEAUTH_BACKEND requires NEZHA_ENABLE_ACTIVE_TX=ON")
endif()

if(DEFINED ENV{IDF_PATH})
    if(DEFINED ENV{APP_VERSION} AND NOT "$ENV{APP_VERSION}" STREQUAL "")
        set(PROJECT_VER "$ENV{APP_VERSION}")
        string(REGEX REPLACE "^v" "" PROJECT_VER "${PROJECT_VER}")
    else()
        set(PROJECT_VER "0.2.0")
    endif()
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/src")
    include($ENV{IDF_PATH}/tools/cmake/project.cmake)
    project(NezhaCyberWifiSec)
else()
    project(NezhaCyberWifiSec
        VERSION 0.2.0
        DESCRIPTION "Nezha wireless security lab firmware for ESP32-S3"
        LANGUAGES C
    )

    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
    endif()

    enable_testing()

    add_executable(nezha_cyber_wifisec
        src/nezha_cyber_wifisec.c
        src/nz_types.c
        src/nz_80211.c
        src/nz_receive_ring.c
        src/nz_channel_hopper.c
        src/nz_lab.c
        src/nz_lab_allowlist.c
        src/nz_telemetry.c
        src/nz_engine.c
        src/nz_control.c
        src/nz_portal.c
        src/nz_log_ring.c
        src/led.c
        tests/nz_selftest.c
        tests/test_support.c
        tests/fake_radio.c
        tests/test_80211.c
        tests/test_ring_hopper.c
        tests/test_lab.c
        tests/test_engine.c
        tests/test_control.c
        tests/test_portal.c
        tests/test_log_ring.c
    )

    target_include_directories(nezha_cyber_wifisec
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests"
            "${CMAKE_CURRENT_SOURCE_DIR}/platform"
    )

    target_compile_definitions(nezha_cyber_wifisec PRIVATE
        NEZHA_ENABLE_LAB=1
        NEZHA_ENABLE_ACTIVE_TX=1
    )

    if(MSVC)
        target_compile_options(nezha_cyber_wifisec PRIVATE /W4 /WX)
    else()
        target_compile_options(nezha_cyber_wifisec PRIVATE
            -Wall -Wextra -Wpedantic -Werror -Wshadow
        )
    endif()

    set_target_properties(nezha_cyber_wifisec PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    add_test(NAME nz_host_selftest COMMAND nezha_cyber_wifisec)

    include(GNUInstallDirs)
    install(TARGETS nezha_cyber_wifisec
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
endif()

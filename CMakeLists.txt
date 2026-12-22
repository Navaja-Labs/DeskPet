cmake_minimum_required(VERSION 3.20)
project(DeskPet VERSION 0.1.0 DESCRIPTION "Lightweight cross-platform desktop companion" LANGUAGES CXX)

option(DESKPET_BUILD_TESTS "Build DeskPet tests" ON)
option(DESKPET_BUILD_INSTALLER "Build the Qt 6 installer" ON)
option(DESKPET_ENABLE_STRICT_WARNINGS "Enable strict compiler warnings" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

add_library(deskpet_options INTERFACE)
if(DESKPET_ENABLE_STRICT_WARNINGS)
    if(MSVC)
        target_compile_options(deskpet_options INTERFACE /W4 /permissive-)
    else()
        target_compile_options(deskpet_options INTERFACE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
            -Wshadow -Wnon-virtual-dtor -Wold-style-cast
        )
    endif()
endif()

add_library(deskpet_core
    src/core/application.cpp
    src/config/config.cpp
    src/config/config_manager.cpp
    src/system/sys_info.cpp
    src/system/steam_game_monitor.cpp
    src/system/memory_guard.cpp
)
add_library(DeskPet::Core ALIAS deskpet_core)
target_include_directories(deskpet_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(deskpet_core PRIVATE deskpet_options)

if(WIN32)
    target_link_libraries(deskpet_core PRIVATE dxgi)
endif()

# Keep the diagnostic CLI available while the desktop runtime takes the
# executable name consumed by the launcher and installer.
add_executable(deskpet-cli src/main.cpp)
target_link_libraries(deskpet-cli PRIVATE DeskPet::Core deskpet_options)

add_executable(deskpet
    runtime/src/main.cpp
    runtime/src/pet_window.cpp
)
target_link_libraries(deskpet PRIVATE
    Qt6::Widgets DeskPet::Core deskpet_options
)

if(DESKPET_BUILD_INSTALLER)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Network)
    add_executable(deskpet-installer installer/src/main.cpp)
    target_link_libraries(deskpet-installer PRIVATE Qt6::Widgets Qt6::Network DeskPet::Core deskpet_options)

    add_executable(deskpet-uninstaller installer/src/uninstaller.cpp)
    target_link_libraries(deskpet-uninstaller PRIVATE Qt6::Widgets deskpet_options)
    set_target_properties(deskpet-installer PROPERTIES OUTPUT_NAME "deskpet-installer")

    add_executable(deskpet-launcher launcher/src/main.cpp)
    target_link_libraries(deskpet-launcher PRIVATE Qt6::Widgets DeskPet::Core deskpet_options)
    set_target_properties(deskpet-launcher PROPERTIES OUTPUT_NAME "deskpet-launcher")
endif()

if(DESKPET_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(deskpet_tests tests/core/application_tests.cpp)
        target_link_libraries(deskpet_tests PRIVATE DeskPet::Core deskpet_options)
        add_test(NAME deskpet.core COMMAND deskpet_tests)

        add_executable(deskpet_config_tests tests/core/config_tests.cpp)
        target_link_libraries(deskpet_config_tests PRIVATE DeskPet::Core deskpet_options)
        add_test(NAME deskpet.config COMMAND deskpet_config_tests)

        add_executable(deskpet_sys_info_tests tests/core/sys_info_tests.cpp)
        target_link_libraries(deskpet_sys_info_tests PRIVATE DeskPet::Core deskpet_options)
        add_test(NAME deskpet.sys_info COMMAND deskpet_sys_info_tests)

        add_executable(deskpet_steam_tests tests/core/steam_game_monitor_tests.cpp)
        target_link_libraries(deskpet_steam_tests PRIVATE DeskPet::Core deskpet_options)
        add_test(NAME deskpet.steam COMMAND deskpet_steam_tests)

        add_executable(deskpet_memory_guard_tests tests/core/memory_guard_tests.cpp)
        target_link_libraries(deskpet_memory_guard_tests PRIVATE DeskPet::Core deskpet_options)
        add_test(NAME deskpet.memory_guard COMMAND deskpet_memory_guard_tests)
    endif()
endif()

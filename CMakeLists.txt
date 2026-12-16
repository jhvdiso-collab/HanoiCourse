cmake_minimum_required(VERSION 3.16)
project(HanoiTowers LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
add_library(hanoi_core STATIC src/core/hanoi.cpp src/core/solver.cpp src/auth/auth.cpp src/storage/storage.cpp)
target_include_directories(hanoi_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/auth
    ${CMAKE_CURRENT_SOURCE_DIR}/src/storage)
target_link_libraries(hanoi_core PRIVATE PkgConfig::SODIUM)

add_executable(hanoi main.cpp console.cpp)
target_link_libraries(hanoi PRIVATE hanoi_core PkgConfig::SODIUM)

option(HANOI_BUILD_GUI "Собрать графическое приложение" OFF)
if(HANOI_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_library(hanoi_widgets STATIC ui/mainwindow.cpp ui/gamepage.cpp ui/boardwidget.cpp ui/authpage.cpp
        ui/historypage.cpp ui/configwidget.cpp ui/statspage.cpp ui/rulespage.cpp ui/theme.qrc)
    set_target_properties(hanoi_widgets PROPERTIES AUTOMOC ON AUTORCC ON)
    target_include_directories(hanoi_widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ui)
    target_link_libraries(hanoi_widgets PUBLIC Qt6::Widgets PRIVATE hanoi_core PkgConfig::SODIUM)
    add_executable(hanoi_gui ui/main.cpp)
    target_link_libraries(hanoi_gui PRIVATE hanoi_widgets hanoi_core)
endif()

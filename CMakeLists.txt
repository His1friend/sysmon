cmake_minimum_required(VERSION 3.16)
project(sysmon VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts)

add_executable(sysmon
    src/main.cpp
    src/mainwindow.cpp
    src/sysinfo.cpp
    src/cpuchart.cpp
    src/memwidget.cpp
    src/tempwidget.cpp
)

target_link_libraries(sysmon PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Charts
)

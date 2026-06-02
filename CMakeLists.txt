cmake_minimum_required(VERSION 3.16)
project(DeepSeekMonitor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_PREFIX_PATH "D:/Qt/6.8.3/mingw_64")
find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_standard_project_setup()

add_executable(DeepSeekMonitor
    main.cpp
    mainwindow.h mainwindow.cpp
    apiclient.h apiclient.cpp
    balancechart.h balancechart.cpp
)

target_link_libraries(DeepSeekMonitor PRIVATE
    Qt6::Widgets
    Qt6::Network
)

# Do NOT use WIN32_EXECUTABLE/WIN32 with MinGW — causes CRT I/O crash.
# Without it the app gets a console window alongside the GUI, but works correctly.

cmake_minimum_required(VERSION 3.16)
project(MazePathFinder VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Core library sources (Completely independent of Qt)
set(CORE_SOURCES
    src/Maze.cpp
    src/Maze.h
    src/Graph.cpp
    src/Graph.h
    src/MazeTypes.h
    src/RouteHistory.cpp
    src/RouteHistory.h
    src/RouteHash.cpp
    src/RouteHash.h
    src/RouteBST.cpp
    src/RouteBST.h
    src/RouteSorter.cpp
    src/RouteSorter.h
)

add_library(core_lib STATIC ${CORE_SOURCES})
target_include_directories(core_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Core Automated Tests executable
add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE core_lib)
target_include_directories(core_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Terminal CLI Executable (preserved legacy entry point)
add_executable(maze_cli src/main.cpp)
target_link_libraries(maze_cli PRIVATE core_lib)
target_include_directories(maze_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Qt GUI Application
find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 COMPONENTS Widgets QUIET)
endif()

if(Qt6_FOUND OR Qt5_FOUND)
    message(STATUS "Qt found. Configuring Qt desktop application target 'maze_gui'.")
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)

    set(GUI_SOURCES
        src/gui/main.cpp
        src/gui/MainWindow.h
        src/gui/MainWindow.cpp
        src/gui/MazeWidget.h
        src/gui/MazeWidget.cpp
        src/gui/ControlPanel.h
        src/gui/ControlPanel.cpp
        src/gui/ResultsPanel.h
        src/gui/ResultsPanel.cpp
        src/gui/panels/ComparisonPanel.h
        src/gui/panels/ComparisonPanel.cpp
        src/gui/panels/GraphPanel.h
        src/gui/panels/GraphPanel.cpp
        src/gui/panels/HistoryPanel.h
        src/gui/panels/HistoryPanel.cpp
        src/gui/panels/HashTablePanel.h
        src/gui/panels/HashTablePanel.cpp
        src/gui/panels/BSTPanel.h
        src/gui/panels/BSTPanel.cpp
        src/gui/panels/SortingPanel.h
        src/gui/panels/SortingPanel.cpp
        src/gui/panels/StatisticsPanel.h
        src/gui/panels/StatisticsPanel.cpp
        src/gui/resources.qrc
    )

    add_executable(maze_gui ${GUI_SOURCES})
    target_include_directories(maze_gui PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/gui
        ${CMAKE_CURRENT_SOURCE_DIR}/src/gui/panels
    )
    target_link_libraries(maze_gui PRIVATE core_lib)
    if(Qt6_FOUND)
        target_link_libraries(maze_gui PRIVATE Qt6::Widgets)
    else()
        target_link_libraries(maze_gui PRIVATE Qt5::Widgets)
    endif()
else()
    message(WARNING "Qt Widgets not found. GUI executable 'maze_gui' will not be configured.")
endif()

# CTest integration
enable_testing()
add_test(NAME CoreAlgorithmsTest COMMAND core_tests)

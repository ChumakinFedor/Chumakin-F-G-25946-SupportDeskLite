cmake_minimum_required(VERSION 3.25)
project(SupportDeskLite VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

option(BUILD_TESTS "Build SupportDesk Lite tests" ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Sql)

add_library(lite_core STATIC
    core/ticket_service.cpp
    model/ticket.cpp
    model/support_agent.cpp
    model/assignment_rule.cpp
)
target_include_directories(lite_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/model"
)
target_link_libraries(lite_core PUBLIC Qt6::Sql)

set(window_sources
    "${CMAKE_CURRENT_SOURCE_DIR}/gui/main_window.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/gui/main_window.ui"
)

add_executable(supportdesklite MACOSX_BUNDLE gui/main.cpp ${window_sources})
set_target_properties(supportdesklite PROPERTIES AUTOUIC ON)
target_link_libraries(supportdesklite PRIVATE lite_core Qt6::Widgets)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

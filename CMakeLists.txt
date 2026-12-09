cmake_minimum_required(VERSION 3.25)
project(SupportDeskLite VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Sql)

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

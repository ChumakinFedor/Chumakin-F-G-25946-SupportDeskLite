include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
)
set(BUILD_GMOCK OFF)
if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()
FetchContent_MakeAvailable(googletest)

add_executable(lite_tests
    backend_tests.cpp
    model_tests.cpp
)
target_link_libraries(lite_tests PRIVATE lite_core GTest::gtest)

include(GoogleTest)
gtest_discover_tests(lite_tests PROPERTIES TIMEOUT 15)

find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
add_executable(lite_gui_tests gui_tests.cpp ${window_sources})
set_target_properties(lite_gui_tests PROPERTIES AUTOMOC ON AUTOUIC ON)
target_include_directories(lite_gui_tests PRIVATE "${PROJECT_SOURCE_DIR}/gui")
target_link_libraries(lite_gui_tests PRIVATE lite_core Qt6::Widgets Qt6::Test)

add_test(NAME GUI.Workflow COMMAND lite_gui_tests workflow)
add_test(NAME GUI.Refusals COMMAND lite_gui_tests refusals)
add_executable(lite_startup_probe startup_probe.cpp ../gui/main.cpp ${window_sources})
set_target_properties(lite_startup_probe PROPERTIES AUTOUIC ON)
target_link_libraries(lite_startup_probe PRIVATE lite_core Qt6::Widgets)
add_dependencies(lite_gui_tests lite_startup_probe)
add_test(NAME GUI.Startup COMMAND lite_gui_tests startup)
set_tests_properties(GUI.Workflow GUI.Refusals GUI.Startup PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LITE_STARTUP_PROBE=$<TARGET_FILE:lite_startup_probe>")

cmake_minimum_required(VERSION 3.21)
project(HVRHSRVR VERSION 26.12.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup()
qt_add_executable(hvrh_srvr MACOSX_BUNDLE WIN32 main.cpp)
target_link_libraries(hvrh_srvr PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(hvrh_srvr PROPERTIES OUTPUT_NAME "HV RH SRVR"
 MACOSX_BUNDLE_BUNDLE_NAME "HV RH SRVR"
 MACOSX_BUNDLE_GUI_IDENTIFIER "au.h-v.rh.srvr"
 MACOSX_BUNDLE_SHORT_VERSION_STRING "26.12.01.04")
qt_add_executable(updater_tests tests.cpp)
target_link_libraries(updater_tests PRIVATE Qt6::Core Qt6::Network)
enable_testing()
add_test(NAME updater_validation COMMAND updater_tests)

cmake_minimum_required(VERSION 3.21)
project(HVRHSRVR LANGUAGES CXX)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../VERSION.txt" HV_RH_REVISION LIMIT_COUNT 1)
configure_file(Version.h.in Version.h @ONLY)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup()
qt_add_executable(hvrh_srvr MACOSX_BUNDLE WIN32 main.cpp)
target_include_directories(hvrh_srvr PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(hvrh_srvr PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(hvrh_srvr PROPERTIES OUTPUT_NAME "HV RH SRVR"
 MACOSX_BUNDLE_BUNDLE_NAME "HV RH SRVR"
 MACOSX_BUNDLE_GUI_IDENTIFIER "au.h-v.rh.srvr"
 MACOSX_BUNDLE_SHORT_VERSION_STRING "26.12.1"
 MACOSX_BUNDLE_BUNDLE_VERSION "2612.1.5")
qt_add_executable(updater_tests tests.cpp)
target_link_libraries(updater_tests PRIVATE Qt6::Core Qt6::Network)
enable_testing()
add_test(NAME updater_validation COMMAND updater_tests)

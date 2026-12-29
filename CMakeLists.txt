cmake_minimum_required(VERSION 3.25)
project(ComposiaMaterial3 VERSION 0.1.4 LANGUAGES CXX)

option(COMPOSIA_MATERIAL3_GALLERY "Build the interactive control gallery" ${PROJECT_IS_TOP_LEVEL})
option(COMPOSIA_MATERIAL3_TESTS "Build renderer tests" ${PROJECT_IS_TOP_LEVEL})
option(COMPOSIA_MATERIAL3_INSTALL "Install the library and CMake package" ${PROJECT_IS_TOP_LEVEL})

if(PROJECT_IS_TOP_LEVEL AND NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if(NOT TARGET Composia::Controls)
    include(cmake/Composia.cmake)
endif()

# A parent can supply Controls from either a subproject or an installed package.
get_target_property(controls_dir Composia::Controls SOURCE_DIR)
get_directory_property(controls_version DIRECTORY "${controls_dir}" DEFINITION Composia_VERSION)
if(controls_version AND controls_version VERSION_LESS 0.4)
    message(FATAL_ERROR "${PROJECT_NAME} requires Composia 0.4. "
        "Update the app's Composia dependency (found ${controls_version}) or let the theme fetch it.")
endif()

include(GNUInstallDirs)
add_library(ComposiaMaterial3 STATIC
    src/Theme.cpp
    src/Motion.cpp
    src/Drawing.cpp
    src/Button.cpp
    src/Choice.cpp
    src/Range.cpp
    src/Progress.cpp
    src/TextBox.cpp
    src/List.cpp
    src/Picker.cpp
    src/Window.cpp
)
add_library(Composia::Material3 ALIAS ComposiaMaterial3)
set_target_properties(ComposiaMaterial3 PROPERTIES EXPORT_NAME Material3 DEBUG_POSTFIX d)
target_compile_features(ComposiaMaterial3 PUBLIC cxx_std_23)
target_compile_options(ComposiaMaterial3 PRIVATE /W4)
target_include_directories(ComposiaMaterial3 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(ComposiaMaterial3 PUBLIC Composia::Controls PRIVATE dxguid dwmapi)

if(COMPOSIA_MATERIAL3_GALLERY)
    add_executable(material3-gallery WIN32 gallery/main.cpp ${COMPOSIA_MANIFEST})
    target_link_libraries(material3-gallery PRIVATE Composia::Material3)
endif()

if(COMPOSIA_MATERIAL3_TESTS)
    enable_testing()
    add_executable(material3-tests tests/main.cpp ${COMPOSIA_MANIFEST})
    target_link_libraries(material3-tests PRIVATE Composia::Material3)
    add_test(NAME material3 COMMAND material3-tests)
    add_test(NAME material3-warp COMMAND material3-tests --warp)
    if(TARGET material3-gallery)
        add_test(NAME gallery COMMAND material3-gallery --smoke)
    endif()
    option(COMPOSIA_MATERIAL3_DESKTOP_TESTS "Run popup tests on an isolated desktop" OFF)
    if(COMPOSIA_MATERIAL3_DESKTOP_TESTS)
        add_test(NAME material3-popup COMMAND material3-tests --desktop)
        set_tests_properties(material3-popup PROPERTIES LABELS desktop RUN_SERIAL TRUE TIMEOUT 30)
    endif()
endif()

if(COMPOSIA_MATERIAL3_INSTALL)
    include(CMakePackageConfigHelpers)
    include(cmake/SdkHeaders.cmake)
    _material3_sdk_headers(_material3_headers)
    if(NOT _material3_headers)
        message(FATAL_ERROR "Cannot locate Composia headers for the installed package.")
    endif()
    configure_file(cmake/ComposiaMaterial3Config.cmake.in ComposiaMaterial3Config.cmake @ONLY)

    set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/ComposiaMaterial3")
    install(TARGETS ComposiaMaterial3 EXPORT ComposiaMaterial3Targets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/ComposiaMaterial3)
    install(EXPORT ComposiaMaterial3Targets NAMESPACE Composia:: DESTINATION ${package_dir})
    write_basic_package_version_file(ComposiaMaterial3ConfigVersion.cmake COMPATIBILITY SameMinorVersion)
    install(FILES cmake/SdkHeaders.cmake
        "${CMAKE_CURRENT_BINARY_DIR}/ComposiaMaterial3Config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/ComposiaMaterial3ConfigVersion.cmake" DESTINATION ${package_dir})
endif()

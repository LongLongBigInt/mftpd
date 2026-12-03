cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(p3 LANGUAGES CXX)
    set(_p3_install_default ON)
else()
    set(_p3_install_default OFF)
endif()

option(P3_INSTALL "Install p3 headers and CMake package" ${_p3_install_default})

include(GNUInstallDirs)

add_library(p3 INTERFACE)
add_library(p3::p3 ALIAS p3)

target_compile_features(p3 INTERFACE cxx_std_20)

target_include_directories(p3 INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(P3_INSTALL)
    install(TARGETS p3 EXPORT p3Targets)

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/p3
        FILES_MATCHING PATTERN "*.hh")

    include(CMakePackageConfigHelpers)

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/p3Config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/p3Config.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/p3)

    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/p3Config.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/p3)

    install(EXPORT p3Targets
        FILE p3Targets.cmake
        NAMESPACE p3::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/p3)
endif()

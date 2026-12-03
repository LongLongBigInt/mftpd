cmake_minimum_required(VERSION 3.16)

project(mftpd LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

find_package(Threads REQUIRED)
find_package(yaml-cpp REQUIRED)

add_subdirectory(p3)

add_executable(ftpd main.cc)

target_compile_features(ftpd PRIVATE cxx_std_20)

target_link_libraries(ftpd PRIVATE
    p3::p3
    yaml-cpp
    Threads::Threads)

install(TARGETS ftpd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

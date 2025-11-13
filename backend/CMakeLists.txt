cmake_minimum_required(VERSION 3.16)
project(cbms_server LANGUAGES CXX)

# -----------------------
# Basic project settings
# -----------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -----------------------
# Sources
# -----------------------
set(SERVER_SRC
    server_crow.cpp
)

# -----------------------
# Create executable
# -----------------------
add_executable(cbms_server ${SERVER_SRC})

# -----------------------
# Include directories (after target created)
# -----------------------
target_include_directories(cbms_server
    PRIVATE
        "${CMAKE_SOURCE_DIR}/include"   # put crow_all.h or crow.h here
        "${CMAKE_SOURCE_DIR}/src"       # your repo headers (repo/MySQLRepository.h)
)

# -----------------------
# Try to find/link MySQL connector from vcpkg (robust)
# -----------------------
set(_mysql_found FALSE)

# Try common vcpkg package names/targets
# 1) mysql-concpp::mysql-concpp (common)
find_package(mysql-concpp CONFIG QUIET)
if(TARGET mysql-concpp::mysql-concpp)
    message(STATUS "Linking mysql-concpp::mysql-concpp")
    target_link_libraries(cbms_server PRIVATE mysql-concpp::mysql-concpp)
    set(_mysql_found TRUE)
endif()

# 2) mysql::concpp
if(NOT _mysql_found)
    if(TARGET mysql::concpp)
        message(STATUS "Linking mysql::concpp")
        target_link_libraries(cbms_server PRIVATE mysql::concpp)
        set(_mysql_found TRUE)
    endif()
endif()

# 3) unofficial-mysql-connector-cpp target from vcpkg
if(NOT _mysql_found)
    find_package(unofficial-mysql-connector-cpp CONFIG QUIET)
    if(TARGET unofficial::mysql-connector-cpp::connector)
        message(STATUS "Linking unofficial::mysql-connector-cpp::connector")
        target_link_libraries(cbms_server PRIVATE unofficial::mysql-connector-cpp::connector)
        set(_mysql_found TRUE)
    endif()
endif()

# 4) mysqlcppconnx or mysqlcppconn (older names) - try to detect libs in vcpkg lib folder (best effort)
if(NOT _mysql_found)
    # Look for known library filenames under vcpkg installed x64-windows lib location.
    # User can override MYSQL_LIB_DIR / MYSQL_LIB_NAMES via cache variables if needed.
    if(EXISTS "${CMAKE_SOURCE_DIR}/../vcpkg")
        message(STATUS "Note: vcpkg folder detected at project parent; manual linking may still be needed.")
    endif()
endif()

if(NOT _mysql_found)
    message(FATAL_ERROR "Could not find a usable mysql-connector-cpp CMake target. Ensure you installed the package for the same triplet and configured CMake with the vcpkg toolchain file. Example:\ncmake -S . -B build_server -A x64 -DCMAKE_TOOLCHAIN_FILE=C:/Users/lenovo/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()

# -----------------------
# Platform-specific defines (optional)
# -----------------------
if (WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0A00)
endif()

# -----------------------
# Build output directory
# -----------------------
set_target_properties(cbms_server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
)

# -----------------------
# Helpful messages
# -----------------------
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Sources: ${SERVER_SRC}")
message(STATUS "Include dirs: ${CMAKE_SOURCE_DIR}/include , ${CMAKE_SOURCE_DIR}/src")

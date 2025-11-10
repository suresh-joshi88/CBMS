cmake_minimum_required(VERSION 3.20)
project(CBMS_Backend VERSION 1.0 LANGUAGES CXX)

# ------------------------------------------------------------------
# ✅ Basic settings
# ------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ------------------------------------------------------------------
# ✅ Use vcpkg toolchain
# ------------------------------------------------------------------
# (Pass in PowerShell: -DCMAKE_TOOLCHAIN_FILE=C:/Users/lenovo/vcpkg/scripts/buildsystems/vcpkg.cmake)

# ------------------------------------------------------------------
# ✅ Find packages
# ------------------------------------------------------------------
# Drogon Web Framework
find_package(Drogon CONFIG REQUIRED)

# MySQL C++ Connector (vcpkg version)
find_package(mysql-connector-cpp CONFIG QUIET)
find_package(mysql-concpp CONFIG QUIET)
find_package(unofficial-mysql-connector-cpp CONFIG QUIET)

# ------------------------------------------------------------------
# ✅ Collect project sources
# ------------------------------------------------------------------
file(GLOB_RECURSE SRC_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/server.cpp"
)

add_executable(cbms_server ${SRC_FILES})

# ------------------------------------------------------------------
# ✅ Include directories
# ------------------------------------------------------------------
target_include_directories(cbms_server
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}
        C:/Users/lenovo/vcpkg/installed/x64-windows/include
)

# ------------------------------------------------------------------
# ✅ Link libraries
# ------------------------------------------------------------------
# Drogon main target
target_link_libraries(cbms_server PRIVATE Drogon::Drogon)

# MySQL target - vcpkg may use one of the following names
if(TARGET mysql-connector-cpp::mysql-connector-cpp)
    message(STATUS "Linking with mysql-connector-cpp::mysql-connector-cpp")
    target_link_libraries(cbms_server PRIVATE mysql-connector-cpp::mysql-connector-cpp)
elseif(TARGET mysql-concpp::mysql-concpp)
    message(STATUS "Linking with mysql-concpp::mysql-concpp")
    target_link_libraries(cbms_server PRIVATE mysql-concpp::mysql-concpp)
elseif(TARGET unofficial::mysql-connector-cpp::connector)
    message(STATUS "Linking with unofficial::mysql-connector-cpp::connector")
    target_link_libraries(cbms_server PRIVATE unofficial::mysql-connector-cpp::connector)
else()
    message(WARNING "No MySQL connector target found. Make sure mysql-connector-cpp is installed in vcpkg.")

endif()

# ------------------------------------------------------------------
# ✅ Compiler options
# ------------------------------------------------------------------
target_compile_definitions(cbms_server PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_options(cbms_server PRIVATE /EHsc)

# ------------------------------------------------------------------
# ✅ Output summary
# ------------------------------------------------------------------
message(STATUS "✅ CBMS Server configured successfully")
message(STATUS "Sources found: ${SRC_FILES}")

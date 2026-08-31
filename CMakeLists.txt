cmake_minimum_required(VERSION 3.20)

project(LibraryManagementWeb VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)

# ------------------------------------------------------------
# Crow
# ------------------------------------------------------------

FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG v1.3.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(Crow)

# ------------------------------------------------------------
# Standalone Asio
# ------------------------------------------------------------

find_path(
    ASIO_INCLUDE_DIR
    NAMES asio.hpp
    PATHS
        /ucrt64/include
        /mingw64/include
        /usr/include
        /usr/local/include
        ${CMAKE_PREFIX_PATH}/include
)

if(NOT ASIO_INCLUDE_DIR)
    message(FATAL_ERROR
        "Asio not found. Please install the standalone Asio development package."
    )
endif()

message(STATUS "Found Asio: ${ASIO_INCLUDE_DIR}")

# ------------------------------------------------------------
# MySQL / MariaDB Connector/C
# ------------------------------------------------------------

# Works with:
#   MSYS2 UCRT64
#   MSYS2 MINGW64
#   Ubuntu/Debian
#   MariaDB Connector/C
#   MySQL-compatible servers such as Aiven

find_path(
    MYSQL_INCLUDE_DIR
    NAMES mysql.h
    PATHS
        /ucrt64/include
        /ucrt64/include/mariadb
        /mingw64/include
        /mingw64/include/mariadb
        /usr/include
        /usr/include/mariadb
        /usr/local/include
        /usr/local/include/mariadb
        ${CMAKE_PREFIX_PATH}/include
        ${CMAKE_PREFIX_PATH}/include/mariadb
)

find_library(
    MYSQL_LIBRARY
    NAMES
        mariadb
        mariadbclient
        mysqlclient
    PATHS
        /ucrt64/lib
        /mingw64/lib
        /usr/lib
        /usr/lib/x86_64-linux-gnu
        /usr/local/lib
        ${CMAKE_PREFIX_PATH}/lib
)

if(NOT MYSQL_INCLUDE_DIR)
    message(FATAL_ERROR
        "MariaDB/MySQL header mysql.h not found."
    )
endif()

if(NOT MYSQL_LIBRARY)
    message(FATAL_ERROR
        "MariaDB/MySQL client library not found."
    )
endif()

message(STATUS "MariaDB/MySQL headers: ${MYSQL_INCLUDE_DIR}")
message(STATUS "MariaDB/MySQL library: ${MYSQL_LIBRARY}")

# ------------------------------------------------------------
# Application
# ------------------------------------------------------------

add_executable(
    library_web
    src/main.cpp
)

target_include_directories(
    library_web
    PRIVATE
        ${ASIO_INCLUDE_DIR}
        ${MYSQL_INCLUDE_DIR}
)

target_compile_definitions(
    library_web
    PRIVATE
        ASIO_STANDALONE
)

# Windows-only definitions
if(WIN32)
    target_compile_definitions(
        library_web
        PRIVATE
            WIN32_LEAN_AND_MEAN
            NOMINMAX
    )
endif()

# MinGW runtime
if(MINGW)
    target_link_options(
        library_web
        PRIVATE
            -static-libgcc
            -static-libstdc++
    )
endif()

target_link_libraries(
    library_web
    PRIVATE
        Crow::Crow
        ${MYSQL_LIBRARY}
)

# Windows libraries
if(WIN32)
    target_link_libraries(
        library_web
        PRIVATE
            ws2_32
            mswsock
            advapi32
            crypt32
            bcrypt
    )
endif()

# ------------------------------------------------------------
# Output
# ------------------------------------------------------------

set_target_properties(
    library_web
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

install(
    TARGETS library_web
    RUNTIME DESTINATION bin
)

# ------------------------------------------------------------
# Build information
# ------------------------------------------------------------

message(STATUS "")
message(STATUS "============================================")
message(STATUS " Library Management Web Application")
message(STATUS "============================================")
message(STATUS " C++ Compiler : ${CMAKE_CXX_COMPILER}")
message(STATUS " Crow         : v1.3.2")
message(STATUS " Asio         : ${ASIO_INCLUDE_DIR}")
message(STATUS " DB Headers   : ${MYSQL_INCLUDE_DIR}")
message(STATUS " DB Library   : ${MYSQL_LIBRARY}")
message(STATUS " Build Type   : ${CMAKE_BUILD_TYPE}")
message(STATUS "============================================")
message(STATUS "")
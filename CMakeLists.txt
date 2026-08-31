cmake_minimum_required(VERSION 3.20)

project(LibraryManagementWeb VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)

# Crow 1.3.2 uses modern standalone Asio APIs.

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
${CMAKE_PREFIX_PATH}/include
/mingw64/include
/usr/include
)

if(NOT ASIO_INCLUDE_DIR)
message(FATAL_ERROR
"Asio not found.\n"
"Install with:\n"
"pacman -S mingw-w64-ucrt-x86_64-asio"
)
endif()

message(STATUS "Found asio: ${ASIO_INCLUDE_DIR}")

# ------------------------------------------------------------

# MySQL / MariaDB Connector/C

# ------------------------------------------------------------

# MSYS2 provides MariaDB Connector/C.

# It is compatible with MySQL servers including Aiven MySQL.

find_path(
MYSQL_INCLUDE_DIR
NAMES mysql.h
PATHS
C:/msys64/ucrt64/include
C:/msys64/ucrt64/include/mariadb
C:/msys64/mingw64/include
C:/msys64/mingw64/include/mariadb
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
C:/msys64/ucrt64/lib
C:/msys64/mingw64/lib
${CMAKE_PREFIX_PATH}/lib
)

if(NOT MYSQL_INCLUDE_DIR)
message(FATAL_ERROR
"MariaDB/MySQL header mysql.h not found.\n"
"Install with:\n"
"pacman -S mingw-w64-ucrt-x86_64-libmariadbclient"
)
endif()

if(NOT MYSQL_LIBRARY)
message(FATAL_ERROR
"MariaDB/MySQL client library not found.\n"
"Install with:\n"
"pacman -S mingw-w64-ucrt-x86_64-libmariadbclient"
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
WIN32_LEAN_AND_MEAN
NOMINMAX
)

# Make the MinGW C++/GCC runtime self-contained where possible.
# MariaDB/OpenSSL DLLs are still loaded at runtime from the MSYS2 bin directory.
if(MINGW)
  target_link_options(library_web PRIVATE -static-libgcc -static-libstdc++)
endif()

target_link_libraries(
library_web
PRIVATE
Crow::Crow
${MYSQL_LIBRARY}
)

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

set_target_properties(
library_web
PROPERTIES
RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

install(
TARGETS library_web
RUNTIME DESTINATION bin
)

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

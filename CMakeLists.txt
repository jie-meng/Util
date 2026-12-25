cmake_minimum_required(VERSION 3.10)

set(APP_NAME luaexec)
project(${APP_NAME})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(src)
file(GLOB_RECURSE SRCS "${PROJECT_SOURCE_DIR}/src/*.cpp" "${PROJECT_SOURCE_DIR}/src/*.c")

add_executable(${APP_NAME} ${SRCS})

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wall")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Wall")

if (UNIX)
    add_definitions(-D_PLATFORM_UNIX_)
    add_definitions(-DLUA_USE_POSIX)
    target_link_libraries(${APP_NAME} pthread)
elseif (WIN32)
    add_definitions(-D_PLATFORM_WINDOWS_)
    add_definitions(-DLUA_USE_WINDOWS)
    target_link_libraries(${APP_NAME} ws2_32 shlwapi)
endif ()

#cmake -DCMAKE_BUILD_TYPE=Debug ..

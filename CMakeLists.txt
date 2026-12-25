cmake_minimum_required(VERSION 3.13)

project(Util C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# library
file(GLOB_RECURSE UTIL_SRCS "${PROJECT_SOURCE_DIR}/src/util/*.cpp" "${PROJECT_SOURCE_DIR}/src/util/*.c")
add_library(util STATIC ${UTIL_SRCS})
target_include_directories(util PUBLIC "${PROJECT_SOURCE_DIR}/src")

find_package(Threads REQUIRED)
target_link_libraries(util PUBLIC Threads::Threads)

if (UNIX)
    target_compile_definitions(util PUBLIC _PLATFORM_UNIX_ LUA_USE_POSIX)
elseif (WIN32)
    target_compile_definitions(util PUBLIC _PLATFORM_WINDOWS_ LUA_USE_WINDOWS)
    target_link_libraries(util PUBLIC ws2_32 shlwapi)
endif ()

# lua executor
add_executable(luaexec src/main.cpp)
target_link_libraries(luaexec PRIVATE util)

# tests
file(GLOB TEST_SRCS "${PROJECT_SOURCE_DIR}/src/tests/*.cpp")
add_executable(util_tests ${TEST_SRCS})
target_link_libraries(util_tests PRIVATE util)

foreach (target util luaexec util_tests)
    target_compile_options(${target} PRIVATE -Wall)
endforeach ()

# executables are placed in the project root, so scripts can run ./luaexec directly
set_target_properties(luaexec util_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}")

enable_testing()
add_test(NAME cpp COMMAND util_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
add_test(NAME lua COMMAND luaexec lua_test/lua_test.lua WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
# load luaexeclib from the source tree, no installation needed
set_tests_properties(lua PROPERTIES ENVIRONMENT "LUA_PATH=${PROJECT_SOURCE_DIR}/luaexeclib/?.lua\;./?.lua")
set_tests_properties(cpp lua PROPERTIES TIMEOUT 120)

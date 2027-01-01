cmake_minimum_required(VERSION 3.20)
project(pong64 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Keep CMake's Apple Silicon default for Mac targets, but allow n64_check
# to opt out. Otherwise CMake adds -arch arm64 even to MIPS commands.
if(APPLE AND _CMAKE_APPLE_ARCHS_DEFAULT)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "${_CMAKE_APPLE_ARCHS_DEFAULT}")
    endif()
    unset(_CMAKE_APPLE_ARCHS_DEFAULT)
endif()

# Run and debug the game rules directly on the Mac.
add_executable(game_test tests/game_test.cpp src/game.cpp src/game.hpp)
target_include_directories(game_test PRIVATE src)
target_compile_options(game_test PRIVATE -Wall -Wextra -UNDEBUG)
enable_testing()
add_test(NAME paddle COMMAND game_test)

# The SDK's Makefile remains responsible for producing the real ROM.
find_program(HOST_MAKE NAMES make REQUIRED)
add_custom_target(rom
    COMMAND "${HOST_MAKE}" rom
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
    VERBATIM)

# Give CLion a separate compiler context for the N64 entry point.
add_library(n64_check OBJECT EXCLUDE_FROM_ALL src/main.cpp cmake/rdk-clang.hpp)
set(RDK_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/.rdk/include")
if(NOT "$ENV{N64_INST}" STREQUAL "")
    set(RDK_INCLUDE "$ENV{N64_INST}/mips64-elf/include")
endif()
if(EXISTS "${RDK_INCLUDE}/rdk.h")
    file(GLOB RDK_CXX "${RDK_INCLUDE}/c++/*")
    target_include_directories(n64_check SYSTEM PRIVATE
        "${RDK_INCLUDE}/newlib_overrides"
        "${RDK_CXX}" "${RDK_CXX}/mips64-elf"
        "${RDK_INCLUDE}")
else()
    message(STATUS "Run 'make sdk-headers' and reload CMake for N64 code completion.")
endif()
target_compile_definitions(n64_check PRIVATE N64 LIBDRAGON_PREVIEW=2)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # Apple Clang can check MIPS code and emit LLVM bitcode without a MIPS backend.
    set_property(TARGET n64_check PROPERTY OSX_ARCHITECTURES "")
    target_compile_options(n64_check PRIVATE --target=mips64-unknown-elf -mabi=32
        -emit-llvm -include "${CMAKE_CURRENT_SOURCE_DIR}/cmake/rdk-clang.hpp")
endif()

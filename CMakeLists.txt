cmake_minimum_required(VERSION 3.20)
project(Glint VERSION 0.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GLINT_WERROR "Treat compiler warnings as errors" ON)
option(GLINT_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(glint_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(glint_warnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(GLINT_WERROR)
        target_compile_options(glint_warnings INTERFACE -Werror)
    endif()
endif()

if(GLINT_SANITIZE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "GLINT_SANITIZE requires GCC or Clang")
    endif()
    target_compile_options(glint_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(glint_warnings INTERFACE -fsanitize=address,undefined)
endif()

add_library(glint STATIC src/placeholder.cpp)
add_library(Glint::glint ALIAS glint)
target_include_directories(glint
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(glint PUBLIC glint_warnings)

enable_testing()

add_executable(test_placeholder tests/test_placeholder.cpp)
target_link_libraries(test_placeholder PRIVATE glint)
add_test(NAME placeholder COMMAND test_placeholder)

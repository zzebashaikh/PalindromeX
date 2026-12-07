cmake_minimum_required(VERSION 3.14)
project(PalindromeX VERSION 1.0 LANGUAGES CXX)

# C++17 is required for this project
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warnings helpful for a college DSA codebase
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---- Core algorithm library ----
add_library(manacher STATIC
    cpp/manacher.cpp
    cpp/manacher.h
)
target_include_directories(manacher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/cpp)

# ---- CLI executable ----
add_executable(palindromex cpp/main.cpp)
target_link_libraries(palindromex PRIVATE manacher)

# ---- JSON analysis driver (Phase 3.1) ----
add_executable(analyze_json cpp/analyze_json.cpp)
target_link_libraries(analyze_json PRIVATE manacher)

# ---- Test suite ----
enable_testing()
add_executable(test_manacher tests/test_manacher.cpp)
target_link_libraries(test_manacher PRIVATE manacher)
add_test(NAME ManacherTests COMMAND test_manacher)

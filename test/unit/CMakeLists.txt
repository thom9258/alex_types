cmake_minimum_required(VERSION 3.2)

project(test VERSION 0.1.0)

set(CMAKE_CXX_FLAGS 
    "-Wall -Wextra -Wshadow -ggdb -fsanitize=address,undefined -fno-omit-frame-pointer"
)

set(CMAKE_CXX_STANDARD 23)
set(CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(GTest REQUIRED)

set(TESTS
    source/tagged_union_test.cpp
    source/inline_string_test.cpp
    source/inline_vector_test.cpp
    source/inline_lookuptable_test.cpp
    source/inline_genarray_test.cpp
)

add_executable(${PROJECT_NAME} main.cpp ${TESTS})

target_include_directories(${PROJECT_NAME} PRIVATE ../../include)

target_link_libraries(${PROJECT_NAME} 
  PRIVATE
  gtest::gtest
)

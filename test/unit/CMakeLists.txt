cmake_minimum_required(VERSION 3.21)

project(test VERSION 0.1.0)

if(MSVC)
  set(CMAKE_CXX_FLAGS "/W4 /permissive- /Zc:__cplusplus /EHsc /fsanitize=address")
  # /RTC1 (in CMake's default Debug flags) cannot be combined with ASan.
  string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
  # gtest is built without ASan; this stops a link error (LNK2038) from the
  # STL's ASan annotations not matching between gtest and the tests.
  add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION)
else()
  set(CMAKE_CXX_FLAGS
      "-Wall -Wextra -Wshadow -ggdb -fsanitize=address,undefined -fno-omit-frame-pointer")
endif()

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

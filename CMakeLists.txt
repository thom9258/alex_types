cmake_minimum_required(VERSION 3.21)

project(alex_types VERSION 0.1.0 LANGUAGES CXX)

add_library(alex_types INTERFACE)
add_library(alex_types::alex_types ALIAS alex_types)

set(ALEX_TYPES_ASSERTS "AUTO" CACHE STRING
    "Assertions: AUTO (follow NDEBUG), ON, or OFF"
)
set_property(CACHE ALEX_TYPES_ASSERTS PROPERTY STRINGS "AUTO" "ON" "OFF")

target_compile_features(alex_types INTERFACE cxx_std_23)

target_include_directories(alex_types INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

if(ALEX_TYPES_ASSERTS STREQUAL "ON")
  target_compile_definitions(alex_types INTERFACE ALEX_TYPES_ENABLE_ASSERTS=true)
elseif(ALEX_TYPES_ASSERTS STREQUAL "OFF")
  target_compile_definitions(alex_types INTERFACE ALEX_TYPES_ENABLE_ASSERTS=false)
elseif(NOT ALEX_TYPES_ASSERTS STREQUAL "AUTO")
  message(FATAL_ERROR "ALEX_TYPES_ASSERTS must be AUTO, ON or OFF")
endif()

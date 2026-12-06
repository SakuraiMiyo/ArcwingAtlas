cmake_minimum_required(VERSION 3.21)
project(FlightRouting VERSION 1.0.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
include(GNUInstallDirs)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(routing_target target)
  target_compile_features(${target} PUBLIC cxx_std_20)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_library(flight_routing STATIC
  src/core/network.cpp
  src/core/reachability.cpp
  src/core/planner.cpp
)
add_library(flight::routing ALIAS flight_routing)
set_target_properties(flight_routing PROPERTIES EXPORT_NAME routing)
target_include_directories(flight_routing PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)
routing_target(flight_routing)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

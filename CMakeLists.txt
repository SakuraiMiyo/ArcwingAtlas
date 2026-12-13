cmake_minimum_required(VERSION 3.21)
project(FlightRouting VERSION 1.1.0 LANGUAGES CXX)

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
  src/core/geodesy.cpp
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

# Embed the fixed sample so the executable works from any directory.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS data/demo.tsv)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/demo.tsv" sample_rows)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS data/hefei.tsv)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/hefei.tsv" hefei_rows)
configure_file(src/data/demo.hpp.in generated/demo.hpp @ONLY)

add_library(flight_datasets STATIC src/data/dataset.cpp)
add_library(flight::datasets ALIAS flight_datasets)
set_target_properties(flight_datasets PROPERTIES EXPORT_NAME datasets)
target_include_directories(flight_datasets PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(flight_datasets PUBLIC flight::routing)
routing_target(flight_datasets)

option(FLIGHT_ROUTING_BUILD_CLI "Build the FlightRouting command line" ON)
if(FLIGHT_ROUTING_BUILD_CLI)
  add_executable(flight_cli src/cli/main.cpp src/cli/session.cpp src/cli/display.cpp)
  target_link_libraries(flight_cli PRIVATE flight::datasets)
  set_target_properties(flight_cli PROPERTIES OUTPUT_NAME flight)
  routing_target(flight_cli)
endif()

option(FLIGHT_BUILD_SERVER "Build the optional HTTP service" OFF)
if(FLIGHT_BUILD_SERVER)
  add_subdirectory(src/service)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

if(PROJECT_IS_TOP_LEVEL)
  include(CMakePackageConfigHelpers)
  set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/FlightRouting")
  install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
  if(FLIGHT_ROUTING_BUILD_CLI)
    install(TARGETS flight_cli RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  endif()
  install(TARGETS flight_routing flight_datasets EXPORT FlightRoutingTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
  install(EXPORT FlightRoutingTargets FILE FlightRoutingConfig.cmake
    NAMESPACE flight:: DESTINATION "${package_dir}")
  write_basic_package_version_file(FlightRoutingConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/FlightRoutingConfigVersion.cmake"
    DESTINATION "${package_dir}")
endif()

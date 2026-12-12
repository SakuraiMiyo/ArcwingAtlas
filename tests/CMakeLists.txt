function(routing_test name)
  add_executable(routing_test_${name} ${name}.cpp)
  target_link_libraries(routing_test_${name} PRIVATE flight::routing ${ARGN})
  routing_target(routing_test_${name})
  add_test(NAME routing.${name} COMMAND routing_test_${name})
endfunction()

routing_test(network)
routing_test(geodesy)
routing_test(planner)
routing_test(enumeration)
routing_test(dataset flight::datasets)
if(FLIGHT_ROUTING_BUILD_CLI)
  add_test(NAME routing.cli COMMAND "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:flight_cli>"
    "-DDATA=${CMAKE_CURRENT_SOURCE_DIR}/../data/demo.tsv"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli.cmake")
endif()

function(routing_test name)
  add_executable(routing_test_${name} ${name}.cpp)
  target_link_libraries(routing_test_${name} PRIVATE flight::routing ${ARGN})
  routing_target(routing_test_${name})
  add_test(NAME routing.${name} COMMAND routing_test_${name})
endfunction()

routing_test(network)
routing_test(dataset flight::datasets)

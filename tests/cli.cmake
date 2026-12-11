# Exercise the real executable and its text protocol from outside the source tree.
function(invoke input)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/routing-input.txt" "${input}")
  execute_process(COMMAND "${CLI}" ${ARGN}
    INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/routing-input.txt"
    OUTPUT_VARIABLE text ERROR_VARIABLE error RESULT_VARIABLE code TIMEOUT 15)
  if(NOT code EQUAL 0)
    message(FATAL_ERROR "flight exited with ${code}: ${error}")
  endif()
  set(answer "${text}" PARENT_SCOPE)
endfunction()

set(script [=[reach PEK SHA
reach SHA PEK
plan PEK SHA 1 time
via PEK SHA 1 time TNA
via PEK SHA 2 time TNA
recommend PEK SHA 1 km
plan PEK SHA 2 km
plan PEK SHA 9 time
plan PEK SHA 1 time extra
flight+ F10 PEK SHA 1 10oops
airport+ PEK
airport+ CAN
flight+ F06 PEK CAN 1900 180
reach PEK CAN
flight- F05
airport- NKG
reach PEK SHA
reset
reach PEK SHA
quit
]=])
set(expected [=[YES
END
NO
END
F03 PEK -> NKG  900 km  100 min
F04 NKG -> SHA  300 km  50 min
Total 1200 km, 150 min, 1 stops
END
NO ROUTE
END
F01 PEK -> TNA  400 km  40 min
F02 TNA -> NKG  600 km  40 min
F04 NKG -> SHA  300 km  50 min
Total 1300 km, 130 min, 2 stops
END
F03 PEK -> NKG  900 km  100 min
F04 NKG -> SHA  300 km  50 min
Total 1200 km, 150 min, 1 stops
END
F05 PEK -> SHA  1100 km  180 min
Total 1100 km, 180 min, 0 stops
END
INVALID INPUT. Type help.
END
INVALID INPUT. Type help.
END
INVALID INPUT. Type help.
END
REJECTED
END
OK
END
OK
END
YES
END
OK
END
OK
END
NO
END
OK
END
YES
END
]=])
invoke("${script}" --batch)
if(NOT answer STREQUAL expected)
  message(FATAL_ERROR "Unexpected batch response:\n${answer}")
endif()
invoke("${script}" --batch --data "${DATA}")
if(NOT answer STREQUAL expected)
  message(FATAL_ERROR "File input differs from embedded sample:\n${answer}")
endif()
invoke("guide\nPEK\nSHA\n2\ntime\nvia\nTNA\nquit\n")
if(NOT answer MATCHES "Transfer at: TNA NKG")
  message(FATAL_ERROR "Interactive guidance failed:\n${answer}")
endif()
invoke("airport+ CAN\nreset\nreach CAN CAN\nquit\n" --empty --batch)
if(NOT answer STREQUAL "OK\nEND\nOK\nEND\nNO\nEND\n")
  message(FATAL_ERROR "Empty reset failed")
endif()
invoke("bfs PEK SHA\ntrace PEK SHA 1 time\nquit\n" --batch)
if(NOT answer MATCHES "PUSH F01 TNA" OR NOT answer MATCHES "RELAX 2 F04 SHA 150")
  message(FATAL_ERROR "Missing trace:\n${answer}")
endif()
invoke("airport+ AAA\nairport+ BBB\nflight+ X AAA BBB 90 7\nflight+ Y AAA BBB 80 8\nadj\nmatrix km\nmatrix time\nflight- X\nmatrix time\nquit\n" --empty --batch)
set(expected [=[OK
END
OK
END
OK
END
OK
END
AAA : X->BBB Y->BBB
BBB :
END
FROM	AAA	BBB
AAA	0	80
BBB	-	0
END
FROM	AAA	BBB
AAA	0	7
BBB	-	0
END
OK
END
FROM	AAA	BBB
AAA	0	8
BBB	-	0
END
]=])
if(NOT answer STREQUAL expected)
  message(FATAL_ERROR "Adjacency and weight views disagree:\n${answer}")
endif()

invoke("plan PEK SHA 1 time\nreach XXX SHA\nbfs PEK XYZ\nreach SHA PEK\nquit\n")
if(NOT answer MATCHES "150 min, 1 stop\n> Unknown airport. Check list.\n> Unknown airport. Check list.\n> NO\n")
  message(FATAL_ERROR "Interactive diagnostics missing:\n${answer}")
endif()

invoke("plan HFE SYX 0 time\nplan HFE SYX 1 time\nrecommend HFE SYX 1 km\nquit\n" --hefei --batch)
if(NOT answer MATCHES "1700 km, 185 min" OR NOT answer MATCHES "1751 km, 167 min" OR NOT answer MATCHES "1717 km, 179 min")
  message(FATAL_ERROR "Hefei sample failed")
endif()

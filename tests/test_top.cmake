foreach(command IN ITEMS confusions suggest)
  set(args "${command}" "${LOG}")
  if(command STREQUAL "suggest")
    list(APPEND args "${WORDS}")
  endif()

  foreach(value IN ITEMS "5abc" "1.5" "" "0" "-1" "5 " "2147483648" "4294967301"
                         "999999999999999999999999999999999999999999999999")
    execute_process(COMMAND "${APP}" ${args} --top "${value}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status STREQUAL "2" OR NOT output STREQUAL "" OR
       NOT error STREQUAL "--top needs a positive number\n")
      message(FATAL_ERROR "${command}: --top '${value}' returned ${status}; stdout='${output}'; stderr='${error}'")
    endif()
  endforeach()

  foreach(value IN ITEMS "1" "5" "+5" " 5" "2147483647")
    execute_process(COMMAND "${APP}" ${args} --top "${value}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status STREQUAL "0" OR output STREQUAL "" OR NOT error STREQUAL "")
      message(FATAL_ERROR "${command}: valid --top '${value}' returned ${status}; stdout='${output}'; stderr='${error}'")
    endif()
  endforeach()
endforeach()

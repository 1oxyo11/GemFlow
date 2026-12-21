# Env: GEMFLOW_COPY_DEST (GUI test output dir), GEMFLOW_CXX_BIN_DIR.
# Only a MinGW kit needs these compiler runtime DLLs next to the test exe.
# A kit using another compiler runtime leaves this step as a no-op.
foreach(runtime IN ITEMS libgcc_s_seh-1.dll libstdc++-6.dll)
    set(source "${GEMFLOW_CXX_BIN_DIR}/${runtime}")
    if(EXISTS "${source}")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${source}" "${GEMFLOW_COPY_DEST}"
            RESULT_VARIABLE result)
        if(NOT result EQUAL 0)
            message(FATAL_ERROR "Cannot stage GUI test runtime: ${runtime}")
        endif()
    endif()
endforeach()

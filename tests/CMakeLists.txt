cmake_minimum_required(VERSION 3.16)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(GemTests LANGUAGES CXX)
    enable_testing()
endif()

function(add_reference_test name source)
    add_executable(${name} ${source})
    target_compile_features(${name} PRIVATE cxx_std_17)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS reference)
endfunction()

add_reference_test(gem_reference_smoke unit/reference_smoke.cpp)
add_reference_test(gem_reference_gravity randomized/reference_gravity.cpp)
add_reference_test(gem_reference_exhaustive unit/reference_exhaustive.cpp)
add_reference_test(gem_reference_swaps randomized/reference_swaps.cpp)
# Historical contract smoke check; not a production interface test.
if(NOT TARGET contract_check AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../docs/original/include/gem/contract.hpp")
    add_executable(contract_check contract_check.cpp)
    target_compile_features(contract_check PRIVATE cxx_std_17)
    target_include_directories(contract_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../docs/original/include)
    add_test(NAME contract_check COMMAND contract_check)
    set_tests_properties(contract_check PROPERTIES LABELS contract)
endif()

# Real game checks live in their own targets: the reference targets above stay
# plain C++17 and do not include production headers. The game files below are
# unmodified checkout sources compiled for Qt Core or Widgets.
option(GEMFLOW_BUILD_REAL_TESTS "Build tests linked to actual GemFlow modules when Qt is available" ON)
if(GEMFLOW_BUILD_REAL_TESTS AND TARGET Qt6::Core AND PROJECT_NAME STREQUAL "GemFlow")
    find_package(Qt6 QUIET COMPONENTS Test)
    set(GEMFLOW_GAME_DIR ${PROJECT_SOURCE_DIR}/game)
    set(GEMFLOW_CORE_DIR ${PROJECT_SOURCE_DIR}/core)
    set(GEMFLOW_PAGES_DIR ${PROJECT_SOURCE_DIR}/pages)

    # No production file is compiled with private=public, mock defines or a
    # patched RNG. The adapter is in the test executable only and maps data.
    add_library(GemFlowLogicUnderTest STATIC
        ${GEMFLOW_GAME_DIR}/gemboard.cpp
        ${GEMFLOW_GAME_DIR}/matchengine.cpp
        ${GEMFLOW_GAME_DIR}/scoremanager.cpp
        ${GEMFLOW_GAME_DIR}/progressstore.cpp
    )
    target_include_directories(GemFlowLogicUnderTest PUBLIC ${GEMFLOW_GAME_DIR})
    target_link_libraries(GemFlowLogicUnderTest PUBLIC Qt6::Core)
    add_executable(gem_real_logic_test integration/real_logic_test.cpp)
    set(GEMFLOW_REAL_LOGIC_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/real_logic")
    set_target_properties(gem_real_logic_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${GEMFLOW_REAL_LOGIC_OUTPUT}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${GEMFLOW_REAL_LOGIC_OUTPUT}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GEMFLOW_REAL_LOGIC_OUTPUT}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GEMFLOW_REAL_LOGIC_OUTPUT}"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${GEMFLOW_REAL_LOGIC_OUTPUT}")
    target_compile_features(gem_real_logic_test PRIVATE cxx_std_17)
    target_include_directories(gem_real_logic_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_link_libraries(gem_real_logic_test PRIVATE GemFlowLogicUnderTest)
    add_test(NAME gem_real_logic COMMAND gem_real_logic_test)
    set_tests_properties(gem_real_logic PROPERTIES LABELS real
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    set(GEMFLOW_ENABLE_REAL_GUI_TEST OFF)
    if(WIN32 AND TARGET Qt6::Widgets AND TARGET Qt6::Test)
        set(GEMFLOW_ENABLE_REAL_GUI_TEST ON)
    endif()
    if(GEMFLOW_ENABLE_REAL_GUI_TEST)
        get_filename_component(GEMFLOW_CXX_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set(GEMFLOW_GUI_TEST_DIR "$<TARGET_FILE_DIR:gem_real_gui_test>")
        add_executable(gem_real_gui_test
            integration/real_gui_test.cpp
            ${GEMFLOW_GAME_DIR}/session.cpp ${GEMFLOW_PAGES_DIR}/playtools.cpp
            ${GEMFLOW_GAME_DIR}/gemboard.cpp ${GEMFLOW_GAME_DIR}/gemboard.h
            ${GEMFLOW_GAME_DIR}/matchengine.cpp ${GEMFLOW_GAME_DIR}/matchengine.h
            ${GEMFLOW_GAME_DIR}/scoremanager.cpp ${GEMFLOW_GAME_DIR}/scoremanager.h
            ${GEMFLOW_GAME_DIR}/progressstore.cpp ${GEMFLOW_GAME_DIR}/progressstore.h
            ${GEMFLOW_GAME_DIR}/boardwidget.cpp ${GEMFLOW_GAME_DIR}/boardwidget.h
            ${GEMFLOW_CORE_DIR}/basiclayout.cpp ${GEMFLOW_CORE_DIR}/basiclayout.h
            ${GEMFLOW_CORE_DIR}/confirmdialog.cpp ${GEMFLOW_CORE_DIR}/confirmdialog.h
            ${GEMFLOW_CORE_DIR}/stardialog.cpp ${GEMFLOW_CORE_DIR}/stardialog.h
            ${GEMFLOW_PAGES_DIR}/movespage.cpp ${GEMFLOW_PAGES_DIR}/movespage.h
            ${GEMFLOW_PAGES_DIR}/timedpage.cpp ${GEMFLOW_PAGES_DIR}/timedpage.h
            ${GEMFLOW_PAGES_DIR}/casualpage.cpp ${GEMFLOW_PAGES_DIR}/casualpage.h
            ${PROJECT_SOURCE_DIR}/resources.qrc
        )
        set(GEMFLOW_REAL_GUI_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/real_gui")
        set_target_properties(gem_real_gui_test PROPERTIES AUTOMOC ON AUTORCC ON
            RUNTIME_OUTPUT_DIRECTORY "${GEMFLOW_REAL_GUI_OUTPUT}"
            RUNTIME_OUTPUT_DIRECTORY_DEBUG "${GEMFLOW_REAL_GUI_OUTPUT}"
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GEMFLOW_REAL_GUI_OUTPUT}"
            RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GEMFLOW_REAL_GUI_OUTPUT}"
            RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${GEMFLOW_REAL_GUI_OUTPUT}")
        target_compile_features(gem_real_gui_test PRIVATE cxx_std_17)
        target_include_directories(gem_real_gui_test PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..
            ${GEMFLOW_GAME_DIR} ${GEMFLOW_CORE_DIR} ${GEMFLOW_PAGES_DIR})
        target_link_libraries(gem_real_gui_test PRIVATE
            Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test dwmapi)
        if(WIN32)
            # Keep the GUI test executable plus its own Qt runtime in a private
            # output dir. ProgressStore then writes its real progress.json in
            # that dir, isolated from GemFlow.exe and the user's game data.
            # The production target keeps its normal runtime and unmodified code.
            add_custom_command(TARGET gem_real_gui_test POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:Qt6::Core>
                    $<TARGET_FILE:Qt6::Gui>
                    $<TARGET_FILE:Qt6::Widgets>
                    $<TARGET_FILE:Qt6::Test>
                    ${GEMFLOW_GUI_TEST_DIR}
                COMMAND ${CMAKE_COMMAND} -E env
                    GEMFLOW_COPY_DEST=${GEMFLOW_GUI_TEST_DIR}
                    GEMFLOW_CXX_BIN_DIR=${GEMFLOW_CXX_BIN_DIR}
                    ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/copy_mingw_runtime.cmake"
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    $<TARGET_FILE_DIR:Qt6::Gui>/../plugins/platforms
                    ${GEMFLOW_GUI_TEST_DIR}/platforms
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    $<TARGET_FILE_DIR:Qt6::Gui>/../plugins/styles
                    ${GEMFLOW_GUI_TEST_DIR}/styles
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    $<TARGET_FILE_DIR:Qt6::Gui>/../plugins/imageformats
                    ${GEMFLOW_GUI_TEST_DIR}/imageformats
                VERBATIM)
        endif()
        add_test(NAME gem_real_gui COMMAND gem_real_gui_test)
        set_tests_properties(gem_real_gui PROPERTIES
            LABELS real TIMEOUT 110)
    endif()
endif()
if(TARGET GemFlowLogicUnderTest)
    add_executable(gem_wave integration/wave.cpp ${GEMFLOW_GAME_DIR}/session.cpp)
    target_link_libraries(gem_wave PRIVATE GemFlowLogicUnderTest)
    target_compile_features(gem_wave PRIVATE cxx_std_17)
    set_target_properties(gem_wave PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/wave/$<CONFIG>")
    add_custom_command(TARGET gem_wave POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PROJECT_SOURCE_DIR}/config/scoring.json" "$<TARGET_FILE_DIR:gem_wave>/scoring.json")
    add_test(NAME gem_wave COMMAND gem_wave)
    set_tests_properties(gem_wave PROPERTIES LABELS real
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

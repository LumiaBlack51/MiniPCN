add_library(fixtures STATIC fixtures.c)
target_link_libraries(fixtures PUBLIC minipcn_core)

# Each CASE entry starts on its own line and becomes a selectable CTest.
function(add_suite group stage)
    set(target test_${group}_${stage})
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/${group}_${stage}.c")
    add_executable(${target} "${source}")
    target_link_libraries(${target} PRIVATE fixtures)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
    file(READ "${source}" code)
    string(REGEX MATCHALL "\n[ \t]*CASE\\([a-z0-9_]+," entries "${code}")
    if(NOT entries)
        message(FATAL_ERROR "No CASE entries found in ${source}")
    endif()
    foreach(entry IN LISTS entries)
        string(REGEX MATCH "CASE\\(([a-z0-9_]+)," unused "${entry}")
        set(name "${group}.${stage}.${CMAKE_MATCH_1}")
        add_test(NAME "${name}" COMMAND ${target} "${CMAKE_MATCH_1}")
        set_tests_properties("${name}" PROPERTIES LABELS "${group};${stage}"
                             WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        if(group STREQUAL "exercise")
            set_tests_properties("${name}" PROPERTIES SKIP_RETURN_CODE 77)
        endif()
    endforeach()
endfunction()

add_suite(infra common)
foreach(stage scanner parser analyzer)
    add_suite(infra ${stage})
    add_suite(exercise ${stage})
endforeach()
add_suite(exercise pipeline)


# Exercise growth across multiple reads without depending on external documents.
string(REPEAT "0123456789" 900 long_input)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/long-input.txt" "${long_input}end")
target_compile_definitions(test_infra_common PRIVATE
    LONG_INPUT_PATH="${CMAKE_CURRENT_BINARY_DIR}/long-input.txt")

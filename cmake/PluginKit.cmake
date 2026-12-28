include(CTest)
include("${CMAKE_CURRENT_LIST_DIR}/Heap.cmake")

function(kit_build_date plugin)
    add_custom_target(${plugin}_BuildDate ALL
        COMMAND "${CMAKE_COMMAND}"
            "-DINPUT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildDate.h.in"
            "-DOUTPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/BuildDate.h"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/BuildDate.cmake"
        VERBATIM)
    add_dependencies(${plugin} ${plugin}_BuildDate)
    target_include_directories(${plugin} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()

# Consume the modules already compiled into JUCE's shared-code archive.
function(kit_link target plugin)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_link_libraries(${target} PRIVATE ${plugin})
    target_include_directories(${target} PRIVATE src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.."
        "$<TARGET_PROPERTY:${plugin},INCLUDE_DIRECTORIES>")
    target_compile_definitions(${target} PRIVATE "$<TARGET_PROPERTY:${plugin},COMPILE_DEFINITIONS>")
endfunction()

function(kit_shot plugin)
    add_executable(${plugin}Shot EXCLUDE_FROM_ALL tools/Screenshot.cpp)
    kit_link(${plugin}Shot ${plugin})
endfunction()

function(kit_tests plugin)
    if(BUILD_TESTING)
        add_executable(ContractTests tests/ContractTests.cpp)
        kit_test_heap(ContractTests)
        kit_link(ContractTests ${plugin})
        add_test(NAME contract COMMAND ContractTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/parameters.txt")
        set_tests_properties(contract PROPERTIES TIMEOUT 120)
    endif()
endfunction()

function(kit_au plugin)
    if(APPLE AND BUILD_TESTING)
        set(kit "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/AUSmoke.cpp")
            add_executable(AUSmoke tools/AUSmoke.cpp)
        else()
            add_executable(AUSmoke "${kit}/tools/AUSmoke.cpp")
        endif()
        target_compile_features(AUSmoke PRIVATE cxx_std_20)
        target_include_directories(AUSmoke PRIVATE "${kit}")
        target_link_libraries(AUSmoke PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
        add_dependencies(AUSmoke ${plugin}_AU)
        add_test(NAME au_load_and_render COMMAND AUSmoke "$<TARGET_BUNDLE_DIR:${plugin}_AU>")
        set_tests_properties(au_load_and_render PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
    endif()
endfunction()

function(kit_presets plugin prefix)
    set(source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../presets/Presets.cpp")
    target_sources(${plugin} PRIVATE "${source}")
    option(${prefix}_PRESET_AUTHORING "Show preset authoring controls in release plugins" OFF)
    set_property(SOURCE "${source}" APPEND PROPERTY COMPILE_DEFINITIONS
        KIT_PRESET_ENV="${prefix}_PRESET_DIR" KIT_ALLOW_LEGACY=$<BOOL:${ARGN}>)
    if(${prefix}_PRESET_AUTHORING)
        set_property(SOURCE "${source}" APPEND PROPERTY COMPILE_DEFINITIONS KIT_PRESET_AUTHORING=1)
    endif()
    if(TEST contract)
        set_tests_properties(contract PROPERTIES ENVIRONMENT
            "${prefix}_PRESET_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-presets")
    endif()
    file(GLOB bank "${CMAKE_CURRENT_SOURCE_DIR}/presets/*.xml")
    if(bank)
        juce_add_binary_data(${plugin}Presets SOURCES ${bank})
        target_link_libraries(${plugin} PRIVATE ${plugin}Presets)
        set_property(SOURCE "${source}" APPEND PROPERTY COMPILE_DEFINITIONS KIT_HAS_PRESETS=1)
    endif()
endfunction()

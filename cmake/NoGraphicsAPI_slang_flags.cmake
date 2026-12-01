# The fork's Slang flags, for shader rules outside NoGraphicsAPI_compile_slang, which keeps upstream's flags.
# It reads examples/NoGraphicsAPI_slang_flags.txt, which tools/write_imgui_spirv.py and tools/check_root_layouts.py also read,
# into NOGRAPHICSAPI_SLANG_FLAGS_common, NOGRAPHICSAPI_SLANG_FLAGS_spirv and NOGRAPHICSAPI_SLANG_FLAGS_spirv_val.
include(${CMAKE_CURRENT_LIST_DIR}/NoGraphicsAPIShaders.cmake)

find_program(NOGRAPHICSAPI_SLANGC NAMES slangc REQUIRED)
if(NOT APPLE)
    find_program(NOGRAPHICSAPI_SPIRV_VAL NAMES spirv-val REQUIRED)
endif()

set(NOGRAPHICSAPI_SLANG_FLAGS_FILE ${CMAKE_CURRENT_LIST_DIR}/../examples/NoGraphicsAPI_slang_flags.txt)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NOGRAPHICSAPI_SLANG_FLAGS_FILE})
file(STRINGS ${NOGRAPHICSAPI_SLANG_FLAGS_FILE} flag_lines REGEX "^[a-z-]+ ")
foreach(flag_line IN LISTS flag_lines)
    string(REGEX MATCH "^([a-z-]+) (.*)$" flag_match "${flag_line}")
    string(REPLACE "-" "_" flag_name "${CMAKE_MATCH_1}")
    separate_arguments(NOGRAPHICSAPI_SLANG_FLAGS_${flag_name} UNIX_COMMAND "${CMAKE_MATCH_2}")
endforeach()
foreach(flag_name IN ITEMS common spirv spirv_val)
    if(NOT NOGRAPHICSAPI_SLANG_FLAGS_${flag_name})
        message(FATAL_ERROR "${NOGRAPHICSAPI_SLANG_FLAGS_FILE} has no flag list '${flag_name}'")
    endif()
endforeach()

# Apply local Linux compatibility patches to the submodule sources when needed.
foreach(patch_name delta-studio piranha simple-2d-constraint-solver)
    set(patch_file "${CMAKE_CURRENT_SOURCE_DIR}/../../patches/${patch_name}.patch")
    set(patch_dir "${CMAKE_CURRENT_SOURCE_DIR}/${patch_name}")
    if(EXISTS "${patch_file}" AND EXISTS "${patch_dir}")
        execute_process(
            COMMAND git apply --reverse --check "${patch_file}"
            WORKING_DIRECTORY "${patch_dir}"
            RESULT_VARIABLE patch_applied
            OUTPUT_QUIET ERROR_QUIET)
        if(NOT patch_applied EQUAL 0)
            execute_process(
                COMMAND git apply "${patch_file}"
                WORKING_DIRECTORY "${patch_dir}"
                RESULT_VARIABLE patch_result)
            if(NOT patch_result EQUAL 0)
                message(FATAL_ERROR "Failed to apply patch: ${patch_file}")
            endif()
        endif()
    endif()
endforeach()

add_subdirectory(delta-studio)

set_property(TARGET delta-basic PROPERTY FOLDER "delta")
set_property(TARGET delta-core PROPERTY FOLDER "delta")
set_property(TARGET delta-physics PROPERTY FOLDER "delta")

add_subdirectory(simple-2d-constraint-solver)

set_property(TARGET simple-2d-constraint-solver PROPERTY FOLDER "scs")
set_property(TARGET simple-2d-constraint-solver-test PROPERTY FOLDER "scs")

add_subdirectory(csv-io)

set_property(TARGET csv-io PROPERTY FOLDER "csv-io")
set_property(TARGET csv-io-main PROPERTY FOLDER "csv-io")
set_property(TARGET csv-io-test PROPERTY FOLDER "csv-io")

if (DTV)
    add_subdirectory(direct-to-video)

    set_property(TARGET direct-to-video PROPERTY FOLDER "dtv")
    set_property(TARGET direct-to-video PROPERTY FOLDER "dtv")
endif (DTV)

add_subdirectory(piranha)

set_property(TARGET piranha PROPERTY FOLDER "piranha")
set_property(TARGET piranha_test PROPERTY FOLDER "piranha")
set_property(TARGET piranha_reference_compiler PROPERTY FOLDER "piranha")

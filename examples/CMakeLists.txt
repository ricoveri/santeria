# CMakeLists.txt
# ~~~
# examples

set(examples

    # Logging
    log

    # PAL
    pal_window
    pal_input

    # collections
    cl_queue

    # job system
    job_basic

    # renderer
    gl_triangle
    gl_cube
    gl_cube_rotation
    gl_cube_scale
    gl_cube_spotlight
    gl_2cubes

    # scene
    scene_2cubes
)

# This function creates an example executable for the Santeria project.
#
# Parameters:
# exampleName        - The name of the example (not used in the function).
# exampleExeName     - The name of the executable to be created.
# exampleSourceFile  - The source file for the example executable.
#
function(S_EX_CreateExample exampleName exampleExeName exampleSourceFile)
    # 1. Adds an executable target with the specified name and source file.
    add_executable(${exampleExeName} ${exampleSourceFile})

    # 2. Sets the include directories for the target to include the ../src directory.
    target_include_directories(${exampleExeName} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../include)

    # 3. Sets the compiler flags for the executable target.
    S_CC_SetFlags(${exampleExeName})

    # 4. Links the target with the Santeria library.
    target_link_libraries(${exampleExeName} ${S_LIB})
endfunction()

# Iterate over each example name in the list of examples
# The variable 'exampleName' will hold the name of the current example in each iteration
foreach(exampleName IN LISTS examples)
    set(exampleExeName "ex_${exampleName}")
    set(exampleSourceFile "ex_${exampleName}.c")
    S_EX_CreateExample(${exampleName} ${exampleExeName} ${exampleSourceFile})
endforeach()

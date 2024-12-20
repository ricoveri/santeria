# CMakeLists.txt
# ~~~
# libaperture: examples

set(examples

    # Logging
    log

    # Entry point + Basic window
    window

    # collections
    cl_queue

    # job system
    job_basic

    # renderer
    gl_triangle
)

# This function creates an example executable for the Aperture project.
#
# Parameters:
# exampleName        - The name of the example (not used in the function).
# exampleExeName     - The name of the executable to be created.
# exampleSourceFile  - The source file for the example executable.
#
function(Aperture_CreateExample exampleName exampleExeName exampleSourceFile)
    # 1. Adds an executable target with the specified name and source file.
    add_executable(${exampleExeName} ${exampleSourceFile})

    # 2. Sets the include directories for the target to include the ../src directory.
    target_include_directories(${exampleExeName} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../include)

    # 3. Sets the compiler flags for the executable target.
    Aperture_SetCompilerFlags(${exampleExeName})

    # 4. Links the target with the Aperture library.
    target_link_libraries(${exampleExeName} ${APERTURE_LIB_NAME})
endfunction()

# Iterate over each example name in the list of examples
# The variable 'exampleName' will hold the name of the current example in each iteration
foreach(exampleName IN LISTS examples)
    set(exampleExeName "ex_${exampleName}")
    set(exampleSourceFile "ex_${exampleName}.c")
    Aperture_CreateExample(${exampleName} ${exampleExeName} ${exampleSourceFile})
endforeach()

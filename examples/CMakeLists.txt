# CMakeLists.txt
# ~~~
# libaperture: examples

set(examples

    # FIXME: replace me with actual examples when ready
    hello
)

# Generate example target
function(CreateExample exampleName exampleExeName exampleSourceFile)
    add_executable(${exampleExeName} ${exampleSourceFile})
    target_link_libraries(${exampleExeName} ${APERTURE_LIB_NAME})
endfunction()

# Take all examples from this directory and make them targets
foreach(exampleName IN LISTS examples)
    set(exampleExeName "e_${exampleName}")
    set(exampleSourceFile "example_${exampleName}.c")
    CreateExample(${exampleName} ${exampleExeName} ${exampleSourceFile})
endforeach()

# CMakeLists.txt
# ~~~
# benchmark units

set(benchmarkCases

    # Collections
    cl_queue # benchmark case for the queue collection
)

# Generate benchmark target
# Creates a benchmark case with the specified name, executable name, and source file.
#
# Arguments:
# benchmarkCaseName        - The name of the benchmark case.
# benchmarkCaseExeName     - The name of the executable to be created for the benchmark case.
# benchmarkCaseSourceFile  - The source file for the benchmark case.
#
function(Aperture_CreateBenchmark benchmarkCaseName benchmarkCaseExeName benchmarkCaseSourceFile)
    # 1. Adds an executable target with the specified executable name and source file.
    add_executable(${benchmarkCaseExeName} ${benchmarkCaseSourceFile} benchmark.c)

    # 2. Links the executable target with the APERTURE_LIB_NAME library.
    target_link_libraries(${benchmarkCaseExeName} ${APERTURE_LIB_NAME})

    # 3. Sets the include directories for the executable target to include the 'unity' directory.
    target_include_directories(${benchmarkCaseExeName} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../include)
endfunction()

# This CMake script iterates over a list of benchmark case names (benchmarkCases) and performs the following actions for each benchmark case:
# 1. Constructs the executable name for the benchmark case by prefixing the benchmark case name with "t_".
# 2. Constructs the source file name for the benchmark case by appending ".c" to the benchmark case name prefixed with "t_".
# 3. Calls the Createbenchmark function with the benchmark case name, executable name, and source file name as arguments.
foreach(benchmarkCaseName IN LISTS benchmarkCases)
    set(benchmarkCaseExeName "b_${benchmarkCaseName}")
    set(benchmarkCaseSourceFile "b_${benchmarkCaseName}.c")
    Aperture_CreateBenchmark(${benchmarkCaseName} ${benchmarkCaseExeName} ${benchmarkCaseSourceFile})
endforeach()

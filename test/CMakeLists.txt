# CMakeLists.txt
# ~~~
# test units

set(testCases

    # PAL
    job_basic # Very basic test case for the job system.
    job_wake # Idle workers sleep on a condition and wake on schedule/halt.
    job_wait # Waiting for specific jobs, from the main thread and from jobs.

    # Collections
    cl_queue # Test case for the queue collection
    cl_hashmap # Test case for the hashmap collection
    cl_list # Test case for the list collection

    # CVars
    cvar_core # Test case for the core cvar system
    cvar_args # Test case for the cvar argument system
    cvar_configfile # Test case for the cvar config file system

    # GL
    gl_mesh # Test case for GL mesh creation and destruction (needs a display)
    gl_frame # Test case for GL frame submission and drawing (needs a display)

    # Math
    math # Test case for vectors, matrices and angle conversion

    # Scene
    scene # Test case for scene and scene object lifecycle

    # Frontend
    fe_main # Test case for the main entry point of the frontend
)

# Copy test files to build directory
# The reasoning behind this is that the test cases will be run from the build directory, so the test files need to be present there.
# and thus the current working directory for the test cases will be the build directory.
# This is necessary for the test cases that read files from the file system.
file(COPY ${CMAKE_SOURCE_DIR}/test/files DESTINATION ${CMAKE_BINARY_DIR}/test)

# Generate test target
# Creates a test case with the specified name, executable name, and source file.
#
# Arguments:
# testCaseName        - The name of the test case.
# testCaseExeName     - The name of the executable to be created for the test case.
# testCaseSourceFile  - The source file for the test case.
#
function(S_TEST_CreateTest testCaseName testCaseExeName testCaseSourceFile)
    # 1. Adds an executable target with the specified executable name and source file.
    add_executable(${testCaseExeName} ${testCaseSourceFile} unity/unity.c)

    # For test executables, define the SN_TEST preprocessor macro.
    # This is used to conditionally include test-specific code in the library.
    # et al. to be included in the library.
    add_compile_definitions(SN_TEST)

    # 2. Links the executable target with the S_LIB_NAME library.
    target_link_libraries(${testCaseExeName} ${S_LIB})

    # 3. Sets the include directories for the executable target to include the 'unity' directory.
    target_include_directories(${testCaseExeName} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../include)

    # 4. Registers the executable as a test with the specified test case name.
    add_test(NAME ${testCaseName} COMMAND $<TARGET_FILE:${testCaseExeName}> WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR})
endfunction()

# This CMake script iterates over a list of test case names (testCases) and performs the following actions for each test case:
# 1. Constructs the executable name for the test case by prefixing the test case name with "t_".
# 2. Constructs the source file name for the test case by appending ".c" to the test case name prefixed with "t_".
# 3. Calls the CreateTest function with the test case name, executable name, and source file name as arguments.
foreach(testCaseName IN LISTS testCases)
    set(testCaseExeName "t_${testCaseName}")
    set(testCaseSourceFile "t_${testCaseName}.c")
    S_TEST_CreateTest(${testCaseName} ${testCaseExeName} ${testCaseSourceFile})
endforeach()

# A regression in job shutdown/wakeup hangs instead of failing: fail fast.
set_tests_properties(job_wake PROPERTIES TIMEOUT 30)

# Some job tests call SDL themselves; the library links SDL privately, so they
# need it too to find the headers
target_link_libraries(t_job_wake SDL3::SDL3)
target_link_libraries(t_job_wait SDL3::SDL3)
set_tests_properties(job_wait PROPERTIES TIMEOUT 30)

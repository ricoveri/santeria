/*
 * Santería - A game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * frontend.c
 * ---------------
 * Frontend implementation
 */

#include <stdio.h>

// clang-format off
#include "santeria/frontend.h"
#include "santeria/cvar/cvar_core.h"
#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_cpu.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_thread.h"
#include "santeria/pal/pal_time.h"
#include "santeria/scene.h"
// clang-format on

static snAtomicInt g_fe_breakRequested = {0};  // main loop break request

#define AP_FE_HELP_MSG                                      \
    "--------------------------------------------------\n"  \
    "Santeria - A game engine in C\n"                       \
    "Usage: santeria [options]\n"                           \
    "Options:\n"                                            \
    "  -h, --help  Display this help message\n"             \
    "  -c, --config <file>  Specify a configuration file\n" \
    "--------------------------------------------------\n"

// FIXME: This will change for a better allocator hierarchy
// including a stack allocator as the root one and subsequent
// "child" object pool allocators for each subsystem (e.g. rendering,)
static snMemoryAllocator* g_malloc_root = NULL;  // root memory allocator
static snMemoryAllocator* g_malloc_cvar = NULL;  // memory allocator for cvars
static snMemoryAllocator* g_malloc_pal_core = NULL;  // memory allocator for PAL
static snMemoryAllocator* g_malloc_pal_gfx =
    NULL;  // memory allocator for PAL (graphics)
static snMemoryAllocator* g_malloc_job = NULL;  // memory allocator for jobs
static snMemoryAllocator* g_malloc_threadpool =
    NULL;  // memory allocator for thread pool
static snMemoryAllocator* g_malloc_scene = NULL;  // memory allocator for scene
static snMemoryAllocator* g_malloc_gl = NULL;     // memory allocator for GL

/**
 * @brief Initializes the memory for the engine.
 *
 * This function sets up the necessary memory allocations and initializations
 * required for the entire engine to operate correctly.
 *
 * @return snError Returns an error code indicating the success or failure of
 * the initialization.
 */
static snError sn_fe_initMemory() {
    snError err = SN_OK;

    // Initialize the root memory allocator
    err = sn_mem_allocatorNew(&g_malloc_root, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for cvars
    err = sn_mem_allocatorNew(&g_malloc_cvar, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for PAL
    err = sn_mem_allocatorNew(&g_malloc_pal_core, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for PAL (graphics)
    err = sn_mem_allocatorNew(&g_malloc_pal_gfx, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for jobs
    err = sn_mem_allocatorNew(&g_malloc_job, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for thread pool
    err = sn_mem_allocatorNew(&g_malloc_threadpool, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for scene
    err = sn_mem_allocatorNew(&g_malloc_scene, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    // Initialize the memory allocator for the renderer
    err = sn_mem_allocatorNew(&g_malloc_gl, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return err;
    }

    return err;
}

/**
 * @brief Shuts down and cleans up memory used by the entire engine.
 *
 * This function is responsible for releasing any memory resources
 * allocated by the engine. It should be called during the
 * shutdown process to ensure that all memory is properly freed and
 * no memory leaks occur.
 */
static void sn_fe_shutDownMemory(void) {
    // Shutdown the thread pool memory allocator
    sn_mem_allocatorDestroy(g_malloc_threadpool);

    // Shutdown the job memory allocator
    sn_mem_allocatorDestroy(g_malloc_job);

    // Shutdown the PAL (graphics) memory allocator
    sn_mem_allocatorDestroy(g_malloc_pal_gfx);

    // Shutdown the PAL memory allocator
    sn_mem_allocatorDestroy(g_malloc_pal_core);

    // Shutdown the cvar memory allocator
    sn_mem_allocatorDestroy(g_malloc_cvar);

    // Shutdown the root memory allocator
    sn_mem_allocatorDestroy(g_malloc_root);

    // Shutdown the scene memory allocator
    sn_mem_allocatorDestroy(g_malloc_scene);

    // Shutdown the renderer memory allocator
    sn_mem_allocatorDestroy(g_malloc_gl);
}

/**
 * @brief Initializes the engine.
 *
 * This function sets up the necessary components for the engine
 * to operate correctly. It processes the command-line arguments
 * provided.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of strings representing the command-line arguments.
 * @return An error code of type snError indicating the success or failure of
 * the initialization.
 */
static snError sn_fe_init(int argc, char* argv[]) {
    snError err = SN_OK;

    // FIXME: init input subsystem
    // FIXME: init audio subsystem

    SN_LOG_WARN("Initializing engine ...");
    SN_LOG_WARN("----------------------");

    // Initialize the logger
    sn_log_setLevel(SN_LOG_LEVEL_DEFAULT);

    // Initialize memory allocators
    SN_LOG_DEBUG("Initializing memory allocators...");
    err = sn_fe_initMemory();
    if (err != SN_OK) {
        return err;
    }

    // Set up configuration
    SN_LOG_INFO("Setting up configuration...");
    err = sn_cvar_init(&(snConfigInitParams){
        .mem_allocator = g_malloc_cvar,
        .argc = argc,
        .argv = argv,
        .parse_cmd_line = true,  // parse command line arguments
        .setup_defaults = true,  // set up default configration values
    });
    if (err != SN_OK) {
        return err;
    }

    // Initialize PAL
    SN_LOG_INFO("Initializing PAL...");
    err = sn_pal_init(&(snPALInitParams){
        .core_allocator = g_malloc_pal_core,
        .gfx_allocator = g_malloc_pal_gfx,
    });
    if (err != SN_OK) {
        return err;
    }

    // Initialize the renderer: before any scene, so on_start can create meshes
    SN_LOG_INFO("Initializing renderer...");
    err = sn_gl_init(&(snGLInitParams){.allocator = g_malloc_gl});
    if (err != SN_OK) {
        return err;
    }

    // Initialize job system
    SN_LOG_INFO("Initializing job system...");
    err = sn_job_init(&(snJobInitParams){
        .job_malloc = g_malloc_job,
        .threadpool_malloc = g_malloc_threadpool,
        .num_workers = sn_cpu_getNumCores(),
    });
    if (err != SN_OK) {
        return err;
    }

    // Initialize scene subsystem
    SN_LOG_INFO("Initializing scene subsystem...");
    err = sn_scene_init(&(snSceneInitParams){
        .allocator = g_malloc_scene,
    });
    if (err != SN_OK) {
        return err;
    }

    return SN_OK;
}

/**
 * @brief Schedules main jobs and kickstarts the job system.
 *
 * @return snError Returns an error code indicating the success or failure of
 * the job start operation.
 */
static snError sn_fe_jobStart() {
    snError err = SN_OK;

    // schedule jobs
    // FIXME: implement me
    // err = sn_job_schedule(...);
    // at the time of writing, there are no job
    // implementations to schedule

    // start running jobs
    err = sn_job_start();

    return err;
}

/**
 * @brief Halts the job system and waits for all jobs to finish.
 *
 * Does nothing if the job system was never initialized.
 */
static void sn_fe_jobShutdown(void) {
    if (!sn_job_wasInit()) {
        return;
    }

    // in the meantime: we'll have to halt the job system here
    // otherwise, the main thread will be blocked by the job system
    // FIXME: remove me
    sn_job_halt();  // halt the job system

    // wait for jobs to finish
    sn_job_join();
}

/**
 * @brief Runs the main engine loop.
 *
 * This function is responsible for executing the frontend process
 * and returns an error code indicating the success or failure of the operation.
 *
 * @return snError Returns SN_OK on success.
 */
static snError sn_fe_run() {
    snError err = SN_OK;

    // start job system
    err = sn_fe_jobStart();
    if (err != SN_OK) {
        return err;
    }

    // FIXME: temporary: create new scene and run it
    snScene* scene = NULL;
    err = sn_scene_createScene(&scene,
                               &(snSceneCreateParams){
                                   .on_update = NULL,    // FIXME: implement me
                                   .on_start = NULL,     // FIXME: implement me
                                   .on_shutDown = NULL,  // FIXME: implement me
                               });
    if (err != SN_OK) {
        return err;
    }

    snUInt64 lastNS = sn_time_getTicksNS();  // initialize lastNS to the current
                                             // time in nanoseconds

    // The big loop
    //
    // Runs on the main thread until the platform reports a quit event or
    // sn_fe_break() is called. Each iteration:
    // 1. measures the time elapsed since the previous iteration (deltaTime,
    //    in seconds). The subtraction is done in integer nanoseconds and
    //    converted afterwards, so precision does not degrade with uptime.
    // 2. polls platform events (input, window); a quit event ends the loop.
    // 3. updates the scene with deltaTime.
    // 4. queues the scene and renders one frame; a render failure ends the
    //    loop.
    //
    // Note: deltaTime is not clamped, so a long stall (e.g. the window being
    // dragged) produces one large step.
    while (sn_thread_atomicIntGet(&g_fe_breakRequested) == 0) {
        // measure deltaTime
        snUInt64 now = sn_time_getTicksNS();
        snFloat32 deltaTime = (snFloat32)((double)(now - lastNS) / 1e9);
        lastNS = now;

        // 1. process platform events (e.g. input, window events)
        snPALEvent event;
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // 2. update the scene
        sn_scene_updateScene(scene, deltaTime);

        // 3. queue the scene and render one frame
        snError submitErr = sn_scene_submitScene(scene);
        if (submitErr != SN_OK) {
            SN_LOG_ERROR("Scene submit failed: %s", sn_err_getLastError());
        }
        err = sn_gl_renderOneFrame();
        if (err != SN_OK) {
            break;
        }
    }

    // consume the break request so a later sn_fe_main() runs normally
    sn_thread_atomicIntSet(&g_fe_breakRequested, 0);

    // wait for jobs to finish
    sn_fe_jobShutdown();

    // no job can use the scene anymore
    sn_scene_destroyScene(scene);

    return err;
}

/**
 * @brief Shuts down the frontend of the application.
 *
 * This function performs necessary cleanup and shutdown procedures
 * for the frontend of the application. It should be called when the
 * frontend is no longer needed or before the application exits.
 */
static void sn_fe_shutDown() {
    SN_LOG_WARN("Shutting down...");

    // shutdown scene subsystem
    SN_LOG_INFO("Shutting down scene subsystem...");
    sn_scene_shutDown();

    // shutdown job system
    SN_LOG_INFO("Shutting down job system...");
    sn_fe_jobShutdown();
    sn_job_shutDown();

    // shutdown renderer: before PAL, which its window belongs to
    SN_LOG_INFO("Shutting down renderer...");
    sn_gl_shutDown();

    // shutdown PAL
    SN_LOG_INFO("Shutting down PAL...");
    sn_pal_shutDown();

    // shutdown configuration
    SN_LOG_INFO("Shutting down configuration...");
    sn_cvar_shutDown();

    // shutdown memory allocators
    SN_LOG_INFO("Shutting down memory allocators...");
    sn_fe_shutDownMemory();
}

/**
 * @brief Displays the help message for the frontend.
 */
static void sn_fe_help(void) { (void)fprintf(stderr, AP_FE_HELP_MSG); }

// ---------------------------------------------------------
void sn_fe_break(void) { sn_thread_atomicIntSet(&g_fe_breakRequested, 1); }

// ---------------------------------------------------------
snError sn_fe_main(int argc, char* argv[]) {
    snError err = SN_OK;

    // check for invalid arguments
    if (argc < 1 || !argv) {
        SN_LOG_ERROR("ERROR: No command-line arguments provided.");
        return SN_ERR_FE_INVALID_ARGV;
    }

    err = sn_fe_init(argc, argv);  // initialize the engine

    if (err == SN_OK) {
        err = sn_fe_run();  // run
    }

    sn_fe_shutDown();  // shutdown

    // log any errors
    if (err != SN_OK) {
        if (err == SN_ERR_CVAR_HELP_REQUESTED) {
            sn_fe_help();  // display help
        } else {
            SN_LOG_ERROR("ERROR: %s", sn_err_getLastError());
        }
    }

    return err;
}

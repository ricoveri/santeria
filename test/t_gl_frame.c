/*
 * t_gl_frame.c
 * ---------------
 * Test file for GL frame submission (sn_gl_frameBegin, sn_gl_draw,
 * sn_gl_frameEnd). Opens a window and initializes Vulkan: needs a display (or
 * xvfb) and a Vulkan driver (or lavapipe).
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"
#include "santeria/math/math_vector.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/types.h"
#include "test.h"  // IWYU pragma: keep
#include "unity/unity.h"
#include "unity/unity_internals.h"

static snMemoryAllocator* g_allocator = NULL;
static snGLMesh* g_mesh = NULL;
static snMat4f g_identity;

// A triangle in GL's default view (+Y up). The indices go top, bottom-left,
// bottom-right: counter-clockwise as seen from +Z, the pipeline's front face.
static const snGLVertex k_vertices[] = {
    {{0.0F, 0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{-0.5F, -0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
};
static const snUInt16 k_indices[] = {0, 2, 1};

// Number of sn_gl_frameBegin attempts before giving up on a skipped frame
enum { MAX_BEGIN_ATTEMPTS = 5 };

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework.
// The renderer is brought up once in main, not per test: opening a window
// and a Vulkan device for every test would be slow.

// ---------------------------------------------------------
void setUp(void) {}

// ---------------------------------------------------------
void tearDown(void) {}

// Begins a frame, retrying while the frame is skipped (the swap chain can be
// recreated right after the window appears)
static snError beginFrame(void) {
    snError err = SN_OK;
    for (int i = 0; i < MAX_BEGIN_ATTEMPTS; i++) {
        err = sn_gl_frameBegin();
        if (err != SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED &&
            err != SN_ERR_VK_DRAW_WINDOW_MINIMIZED) {
            break;
        }
    }
    return err;
}

// ---------------------------------------------------------
static void test_gl_frameBeginBeforeInit(void) {
    TEST_ASSERT_EQUAL(SN_ERR_GL_NOT_INITIALIZED, sn_gl_frameBegin());
}

// ---------------------------------------------------------
static void test_gl_frameOutsideFrame(void) {
    TEST_ASSERT_EQUAL(SN_ERR_GL_FRAME_NOT_STARTED,
                      sn_gl_draw(g_mesh, &g_identity));
    TEST_ASSERT_EQUAL(SN_ERR_GL_FRAME_NOT_STARTED, sn_gl_frameEnd());
    TEST_ASSERT_EQUAL(SN_ERR_GL_FRAME_NOT_STARTED,
                      sn_gl_setViewProjection(&g_identity));
}

// ---------------------------------------------------------
static void test_gl_frameDraw(void) {
    // A few frames, so every frame slot is used and reused
    for (int frame = 0; frame < 4; frame++) {
        TEST_ASSERT_EQUAL(SN_OK, beginFrame());
        TEST_ASSERT_EQUAL(SN_OK, sn_gl_draw(g_mesh, &g_identity));
        TEST_ASSERT_EQUAL(SN_OK, sn_gl_draw(g_mesh, &g_identity));
        TEST_ASSERT_EQUAL(SN_OK, sn_gl_frameEnd());
    }
}

// ---------------------------------------------------------
static void test_gl_frameEmpty(void) {
    TEST_ASSERT_EQUAL(SN_OK, beginFrame());
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_frameEnd());
}

// ---------------------------------------------------------
static void test_gl_frameBeginTwice(void) {
    TEST_ASSERT_EQUAL(SN_OK, beginFrame());
    TEST_ASSERT_EQUAL(SN_ERR_GL_FRAME_ALREADY_STARTED, sn_gl_frameBegin());
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_frameEnd());
    TEST_ASSERT_EQUAL(SN_ERR_GL_FRAME_NOT_STARTED, sn_gl_frameEnd());
}

// ---------------------------------------------------------
static void test_gl_frameDrawInvalid(void) {
    TEST_ASSERT_EQUAL(SN_OK, beginFrame());
    TEST_ASSERT_EQUAL(SN_ERR_GL_MESH_INVALID, sn_gl_draw(NULL, &g_identity));
    TEST_ASSERT_EQUAL(SN_ERR_GL_MESH_INVALID, sn_gl_draw(g_mesh, NULL));
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_frameEnd());
}

// ---------------------------------------------------------
static void test_gl_frameViewProjection(void) {
    // A real camera: at z = 3 looking at the origin
    snMat4f view;
    snMat4f proj;
    snMat4f viewProj;
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 3.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F), 800.0F / 600.0F,
                             0.1F, 100.0F);
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);

    TEST_ASSERT_EQUAL(SN_OK, beginFrame());
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_setViewProjection(&viewProj));
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_draw(g_mesh, &g_identity));

    // Switching cameras between draws (split screen, for example)
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_setViewProjection(&g_identity));
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_draw(g_mesh, &g_identity));

    TEST_ASSERT_EQUAL(SN_ERR_GL_INVALID_ARGUMENT,
                      sn_gl_setViewProjection(NULL));
    TEST_ASSERT_EQUAL(SN_OK, sn_gl_frameEnd());
}

// Brings up PAL, the renderer and the test mesh. Returns false on failure.
static snBool initRenderer(void) {
    if (sn_pal_init(&(snPALInitParams){
            .core_allocator = g_allocator,
            .gfx_allocator = g_allocator,
        }) != SN_OK) {
        return false;
    }
    if (sn_gl_init(&(snGLInitParams){.allocator = g_allocator}) != SN_OK) {
        return false;
    }
    return sn_gl_meshNew(&g_mesh, &(snGLMeshNewParams){
                                      .vertices = k_vertices,
                                      .vertexCount = 3,
                                      .indices = k_indices,
                                      .indexCount = 3,
                                  }) == SN_OK;
}

// ---------------------------------------------------------
int main(void) {
    if (sn_mem_allocatorNew(&g_allocator, SN_MALLOC_TYPE_STDC) != SN_OK) {
        return 1;
    }
    sn_math_mat4fIdentity(&g_identity);

    UNITY_BEGIN();
    RUN_TEST(test_gl_frameBeginBeforeInit);

    if (initRenderer()) {
        RUN_TEST(test_gl_frameOutsideFrame);
        RUN_TEST(test_gl_frameDraw);
        RUN_TEST(test_gl_frameEmpty);
        RUN_TEST(test_gl_frameBeginTwice);
        RUN_TEST(test_gl_frameViewProjection);
        RUN_TEST(test_gl_frameDrawInvalid);
    } else {
        // Without a renderer the remaining tests cannot run: fail loudly
        (void)fprintf(stderr, "t_gl_frame: renderer init failed: %s\n",
                      sn_err_getLastError());
        UnityFail("renderer init failed", __LINE__);
    }

    sn_gl_meshDestroy(g_mesh);
    sn_gl_shutDown();
    sn_pal_shutDown();
    int result = UNITY_END();
    sn_mem_allocatorDestroy(g_allocator);
    return result;
}

/*
 * t_gl_mesh.c
 * ---------------
 * Test file for GL meshes (creation, validation, destruction).
 * Opens a window and initializes Vulkan: needs a display (or xvfb) and a
 * Vulkan driver (or lavapipe).
 */

#include <stddef.h>
#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/types.h"
#include "test.h"  // IWYU pragma: keep
#include "unity/unity.h"
#include "unity/unity_internals.h"

static snMemoryAllocator* g_allocator = NULL;

// A quad: 4 vertices, 2 counter-clockwise triangles
static const snGLVertex k_quadVertices[] = {
    {{-0.5F, -0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, 0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
    {{-0.5F, 0.5F, 0.0F}, {1.0F, 1.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
};
static const snUInt16 k_quadIndices[] = {0, 1, 2, 2, 3, 0};

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework.
// The renderer is brought up once in main, not per test: opening a window
// and a Vulkan device for every test would be slow.

// ---------------------------------------------------------
void setUp(void) {}

// ---------------------------------------------------------
void tearDown(void) {}

// Creates a mesh that must be rejected as invalid
static void assertInvalid(const snGLMeshNewParams* params) {
    snGLMesh* mesh = (snGLMesh*)&g_allocator;  // any non-NULL value
    TEST_ASSERT_EQUAL(SN_ERR_GL_MESH_INVALID, sn_gl_meshNew(&mesh, params));
    TEST_ASSERT_NULL(mesh);
}

// ---------------------------------------------------------
static void test_gl_meshLayout(void) {
    TEST_ASSERT_EQUAL(36, sizeof(snGLVertex));
    TEST_ASSERT_EQUAL(0, offsetof(snGLVertex, position));
    TEST_ASSERT_EQUAL(12, offsetof(snGLVertex, color));
    TEST_ASSERT_EQUAL(24, offsetof(snGLVertex, normal));
}

// ---------------------------------------------------------
static void test_gl_meshNewBeforeInit(void) {
    snGLMesh* mesh = NULL;
    TEST_ASSERT_EQUAL(SN_ERR_GL_NOT_INITIALIZED,
                      sn_gl_meshNew(&mesh, &(snGLMeshNewParams){
                                               .vertices = k_quadVertices,
                                               .vertexCount = 4,
                                               .indices = k_quadIndices,
                                               .indexCount = 6,
                                           }));
    TEST_ASSERT_NULL(mesh);
}

// ---------------------------------------------------------
static void test_gl_meshNewValid(void) {
    snGLMesh* mesh = NULL;
    TEST_ASSERT_EQUAL(SN_OK,
                      sn_gl_meshNew(&mesh, &(snGLMeshNewParams){
                                               .vertices = k_quadVertices,
                                               .vertexCount = 4,
                                               .indices = k_quadIndices,
                                               .indexCount = 6,
                                           }));
    TEST_ASSERT_NOT_NULL(mesh);
    sn_gl_meshDestroy(mesh);

    // A single triangle, using only part of the vertex array
    TEST_ASSERT_EQUAL(SN_OK,
                      sn_gl_meshNew(&mesh, &(snGLMeshNewParams){
                                               .vertices = k_quadVertices,
                                               .vertexCount = 4,
                                               .indices = k_quadIndices,
                                               .indexCount = 3,
                                           }));
    TEST_ASSERT_NOT_NULL(mesh);
    sn_gl_meshDestroy(mesh);
}

// ---------------------------------------------------------
static void test_gl_meshNewMaxVertices(void) {
    // SN_GL_MESH_MAX_VERTICES vertices; the last index addresses the last one
    snGLVertex* vertices = NULL;
    TEST_ASSERT_EQUAL(
        SN_OK, sn_mem_calloc(g_allocator, (void**)&vertices,
                             SN_GL_MESH_MAX_VERTICES, sizeof(snGLVertex)));
    const snUInt16 indices[] = {0, 1, (snUInt16)(SN_GL_MESH_MAX_VERTICES - 1)};

    snGLMesh* mesh = NULL;
    TEST_ASSERT_EQUAL(
        SN_OK, sn_gl_meshNew(&mesh, &(snGLMeshNewParams){
                                        .vertices = vertices,
                                        .vertexCount = SN_GL_MESH_MAX_VERTICES,
                                        .indices = indices,
                                        .indexCount = 3,
                                    }));
    TEST_ASSERT_NOT_NULL(mesh);
    sn_gl_meshDestroy(mesh);
    sn_mem_free(g_allocator, vertices);
}

// ---------------------------------------------------------
static void test_gl_meshNewInvalid(void) {
    const snGLMeshNewParams valid = {
        .vertices = k_quadVertices,
        .vertexCount = 4,
        .indices = k_quadIndices,
        .indexCount = 6,
    };
    snGLMeshNewParams params;

    params = valid;
    params.vertices = NULL;
    assertInvalid(&params);

    params = valid;
    params.indices = NULL;
    assertInvalid(&params);

    params = valid;
    params.vertexCount = 0;
    assertInvalid(&params);

    params = valid;
    params.vertexCount = SN_GL_MESH_MAX_VERTICES + 1;
    assertInvalid(&params);

    params = valid;
    params.indexCount = 0;
    assertInvalid(&params);

    params = valid;
    params.indexCount = 4;  // not a multiple of 3
    assertInvalid(&params);

    // Index equal to vertexCount: one past the end
    const snUInt16 outOfRange[] = {0, 1, 4};
    params = valid;
    params.indices = outOfRange;
    params.indexCount = 3;
    assertInvalid(&params);
}

// ---------------------------------------------------------
static void test_gl_meshDestroyNull(void) {
    sn_gl_meshDestroy(NULL);  // must not crash
}

// Brings up PAL and the renderer. Returns false on failure.
static snBool initRenderer(void) {
    if (sn_pal_init(&(snPALInitParams){
            .core_allocator = g_allocator,
            .gfx_allocator = g_allocator,
        }) != SN_OK) {
        return false;
    }
    return sn_gl_init(&(snGLInitParams){.allocator = g_allocator}) == SN_OK;
}

// ---------------------------------------------------------
int main(void) {
    if (sn_mem_allocatorNew(&g_allocator, SN_MALLOC_TYPE_STDC) != SN_OK) {
        return 1;
    }

    UNITY_BEGIN();
    RUN_TEST(test_gl_meshLayout);
    RUN_TEST(test_gl_meshNewBeforeInit);

    if (initRenderer()) {
        RUN_TEST(test_gl_meshNewValid);
        RUN_TEST(test_gl_meshNewMaxVertices);
        RUN_TEST(test_gl_meshNewInvalid);
        RUN_TEST(test_gl_meshDestroyNull);
    } else {
        // Without a renderer the remaining tests cannot run: fail loudly
        (void)fprintf(stderr, "t_gl_mesh: renderer init failed: %s\n",
                      sn_err_getLastError());
        UnityFail("renderer init failed", __LINE__);
    }

    sn_gl_shutDown();
    sn_pal_shutDown();
    int result = UNITY_END();
    sn_mem_allocatorDestroy(g_allocator);
    return result;
}

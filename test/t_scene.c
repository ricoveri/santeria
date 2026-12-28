/*
 * t_scene.c
 * ---------------
 * Scene and scene object lifecycle test cases
 */

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/memory/memory.h"
#include "santeria/scene.h"
#include "test.h"
// clang-format on

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

static snMemoryAllocator* g_malloc = NULL;

// the scene never dereferences a mesh, so no renderer is needed
static const char g_dummy_mesh = 0;
#define DUMMY_MESH ((const snGLMesh*)&g_dummy_mesh)

static snSceneObject* g_object = NULL;
static snError g_destroy_result = SN_ERR_INOP;

// ---------------------------------------------------------
void setUp(void) {
    TEST_ASSERT_EQUAL(SN_OK,
                      sn_mem_allocatorNew(&g_malloc, SN_MALLOC_TYPE_STDC));
    TEST_ASSERT_EQUAL(
        SN_OK, sn_scene_init(&(snSceneInitParams){.allocator = g_malloc}));
    g_object = NULL;
    g_destroy_result = SN_ERR_INOP;
}

// ---------------------------------------------------------
void tearDown(void) {
    sn_scene_shutDown();
    sn_mem_allocatorDestroy(g_malloc);
}

// ---------------------------------------------------------
static snError create_object(snScene* scene) {
    return sn_scene_createObject(
        &g_object, scene, &(snSceneObjectCreateParams){.mesh = DUMMY_MESH});
}

// ---------------------------------------------------------
static snError failing_start(snScene* scene) {
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));
    return SN_ERR_INOP;
}

// ---------------------------------------------------------
static snError destroying_shutDown(snScene* scene) {
    g_destroy_result = sn_scene_destroyObject(scene, g_object);
    return SN_OK;
}

// ---------------------------------------------------------
static snScene* create_scene(snSceneCreateParams params) {
    snScene* scene = NULL;
    TEST_ASSERT_EQUAL(SN_OK, sn_scene_createScene(&scene, &params));
    TEST_ASSERT_NOT_NULL(scene);
    return scene;
}

// ---------------------------------------------------------
void test_empty_scene(void) {
    sn_scene_destroyScene(create_scene((snSceneCreateParams){0}));
}

// ---------------------------------------------------------
void test_objects(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    snMat4f model;
    sn_math_mat4fIdentity(&model);

    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));
    snSceneObject* first = g_object;
    TEST_ASSERT_NOT_NULL(first);
    TEST_ASSERT_EQUAL(
        SN_OK, sn_scene_createObject(&g_object, scene,
                                     &(snSceneObjectCreateParams){
                                         .mesh = DUMMY_MESH, .model = &model}));
    TEST_ASSERT_EQUAL(SN_OK, sn_scene_destroyObject(scene, first));

    // the second object is left for the scene to free
    sn_scene_destroyScene(scene);
}

// ---------------------------------------------------------
void test_failing_start(void) {
    snScene* scene = NULL;
    TEST_ASSERT_EQUAL(
        SN_ERR_INOP,
        sn_scene_createScene(
            &scene, &(snSceneCreateParams){.on_start = failing_start}));
    TEST_ASSERT_NULL(scene);
}

// ---------------------------------------------------------
void test_destroy_object_on_shutDown(void) {
    snScene* scene =
        create_scene((snSceneCreateParams){.on_shutDown = destroying_shutDown});
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));

    sn_scene_destroyScene(scene);
    TEST_ASSERT_EQUAL(SN_OK, g_destroy_result);
}

// ---------------------------------------------------------
void test_destroy_object_wrong_scene(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    snScene* other = create_scene((snSceneCreateParams){0});
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));

    TEST_ASSERT_EQUAL(SN_ERR_CL_LIST_REMOVE,
                      sn_scene_destroyObject(other, g_object));
    TEST_ASSERT_EQUAL(SN_OK, sn_scene_destroyObject(scene, g_object));

    sn_scene_destroyScene(other);
    sn_scene_destroyScene(scene);
}

// ---------------------------------------------------------
void test_submit_without_renderer(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    TEST_ASSERT_EQUAL(SN_OK, sn_scene_submitScene(scene));

    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));
    TEST_ASSERT_EQUAL(SN_ERR_GL_NOT_INITIALIZED, sn_scene_submitScene(scene));

    sn_scene_destroyScene(scene);
}

// ---------------------------------------------------------
void test_allocation_failure(void) {
    snMemoryAllocator* null_malloc = NULL;
    TEST_ASSERT_EQUAL(SN_OK,
                      sn_mem_allocatorNew(&null_malloc, SN_MALLOC_TYPE_NULL));
    sn_scene_shutDown();
    TEST_ASSERT_EQUAL(
        SN_OK, sn_scene_init(&(snSceneInitParams){.allocator = null_malloc}));

    snScene* scene = NULL;
    TEST_ASSERT_EQUAL(SN_ERR_MEM_NULL,
                      sn_scene_createScene(&scene, &(snSceneCreateParams){0}));
    TEST_ASSERT_NULL(scene);

    sn_mem_allocatorDestroy(null_malloc);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_empty_scene);
    RUN_TEST(test_objects);
    RUN_TEST(test_failing_start);
    RUN_TEST(test_destroy_object_on_shutDown);
    RUN_TEST(test_destroy_object_wrong_scene);
    RUN_TEST(test_submit_without_renderer);
    RUN_TEST(test_allocation_failure);
    return UNITY_END();
}

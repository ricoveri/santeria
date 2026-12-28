/*
 * t_scene.c
 * ---------------
 * Scene and scene object lifecycle test cases
 */

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/math/math_numbers.h"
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
static void assert_model(const snSceneObject* object, const snMat4f* expected) {
    snMat4f model;
    sn_scene_getObjectModel(object, &model);
    for (int i = 0; i < 16; i++) {
        TEST_ASSERT_FLOAT_WITHIN(1e-5F, expected->m[i], model.m[i]);
    }
}

// ---------------------------------------------------------
void test_object_model(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));

    snMat4f matrix;
    sn_math_mat4fRotateX(&matrix, 0.5F);
    sn_scene_setObjectModel(g_object, &matrix);
    assert_model(g_object, &matrix);

    sn_math_mat4fIdentity(&matrix);
    sn_scene_setObjectModel(g_object, NULL);
    assert_model(g_object, &matrix);

    sn_scene_destroyScene(scene);
}

// ---------------------------------------------------------
void test_translate_object(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));

    // translation follows the world axes, whatever the rotation
    sn_scene_translateObject(g_object, (snVector3f){1.0F, 0.0F, 0.0F});
    sn_scene_rotateObjectY(g_object, SN_MATH_PI / 2.0F);
    sn_scene_translateObject(g_object, (snVector3f){2.0F, 3.0F, 4.0F});

    snMat4f model;
    sn_scene_getObjectModel(g_object, &model);
    TEST_ASSERT_FLOAT_WITHIN(1e-5F, 3.0F, model.m[12]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5F, 3.0F, model.m[13]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5F, 4.0F, model.m[14]);

    sn_scene_destroyScene(scene);
}

// ---------------------------------------------------------
// rotation and scale act in the object's own space: model * op, which leaves
// the position alone
void test_rotate_and_scale_object(void) {
    snScene* scene = create_scene((snSceneCreateParams){0});
    TEST_ASSERT_EQUAL(SN_OK, create_object(scene));

    snMat4f start;
    sn_math_mat4fTranslate(&start, (snVector3f){5.0F, 1.0F, -2.0F});
    snMat4f ops[4];
    sn_math_mat4fRotateX(&ops[0], 0.3F);
    sn_math_mat4fRotateY(&ops[1], 0.7F);
    sn_math_mat4fRotateZ(&ops[2], 1.1F);
    sn_math_mat4Scale(&ops[3], (snVector3f){2.0F, 3.0F, 4.0F});

    for (int i = 0; i < 4; i++) {
        sn_scene_setObjectModel(g_object, &start);
        switch (i) {
            case 0:
                sn_scene_rotateObjectX(g_object, 0.3F);
                break;
            case 1:
                sn_scene_rotateObjectY(g_object, 0.7F);
                break;
            case 2:
                sn_scene_rotateObjectZ(g_object, 1.1F);
                break;
            default:
                sn_scene_scaleObject(g_object, (snVector3f){2.0F, 3.0F, 4.0F});
                break;
        }

        snMat4f expected;
        sn_math_mat4fMultiply(&expected, &start, &ops[i]);
        assert_model(g_object, &expected);
        TEST_ASSERT_FLOAT_WITHIN(1e-5F, 5.0F, expected.m[12]);
    }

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
    RUN_TEST(test_object_model);
    RUN_TEST(test_translate_object);
    RUN_TEST(test_rotate_and_scale_object);
    RUN_TEST(test_allocation_failure);
    return UNITY_END();
}

/*
 * t_math.c
 * ---------------
 * Test file for the math module (vectors, matrices, angles)
 */

#include "santeria/math/math_color.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"
#include "santeria/math/math_vector.h"
#include "santeria/types.h"
#include "test.h"  // IWYU pragma: keep
#include "unity/unity.h"
#include "unity/unity_internals.h"

#define EPS 1e-5F

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

// ---------------------------------------------------------
void setUp(void) {}

// ---------------------------------------------------------
void tearDown(void) {}

// Transforms the point (posX, posY, posZ, posW) by mat and writes the result
// to out
static void transform(const snMat4f* mat, snFloat32 posX, snFloat32 posY,
                      snFloat32 posZ, snFloat32 posW, snFloat32 out[4]) {
    for (int row = 0; row < 4; row++) {
        out[row] =
            (mat->m[(0 * 4) + row] * posX) + (mat->m[(1 * 4) + row] * posY) +
            (mat->m[(2 * 4) + row] * posZ) + (mat->m[(3 * 4) + row] * posW);
    }
}

static void assertVec4(snFloat32 expX, snFloat32 expY, snFloat32 expZ,
                       snFloat32 expW, const snFloat32 got[4]) {
    TEST_ASSERT_FLOAT_WITHIN(EPS, expX, got[0]);
    TEST_ASSERT_FLOAT_WITHIN(EPS, expY, got[1]);
    TEST_ASSERT_FLOAT_WITHIN(EPS, expZ, got[2]);
    TEST_ASSERT_FLOAT_WITHIN(EPS, expW, got[3]);
}

static void assertVec3(snFloat32 expX, snFloat32 expY, snFloat32 expZ,
                       snVector3f got) {
    TEST_ASSERT_FLOAT_WITHIN(EPS, expX, got.x);
    TEST_ASSERT_FLOAT_WITHIN(EPS, expY, got.y);
    TEST_ASSERT_FLOAT_WITHIN(EPS, expZ, got.z);
}

// ---------------------------------------------------------
static void test_math_layout(void) {
    TEST_ASSERT_EQUAL(12, sizeof(snVector3f));
    TEST_ASSERT_EQUAL(12, sizeof(snColor3f));
    TEST_ASSERT_EQUAL(64, sizeof(snMat4f));
}

// ---------------------------------------------------------
static void test_math_degToRad(void) {
    TEST_ASSERT_FLOAT_WITHIN(EPS, SN_MATH_PI, sn_math_degToRad(180.0F));
    TEST_ASSERT_FLOAT_WITHIN(EPS, SN_MATH_PI / 2.0F, sn_math_degToRad(90.0F));
    TEST_ASSERT_FLOAT_WITHIN(EPS, 0.0F, sn_math_degToRad(0.0F));
}

// ---------------------------------------------------------
static void test_math_vector3f(void) {
    snVector3f vecA = {1.0F, 2.0F, 3.0F};
    snVector3f vecB = {4.0F, 5.0F, 6.0F};

    assertVec3(-3.0F, -3.0F, -3.0F, sn_math_vector3fSub(vecA, vecB));
    TEST_ASSERT_FLOAT_WITHIN(EPS, 32.0F, sn_math_vector3fDot(vecA, vecB));

    // x cross y = z (right-handed)
    snVector3f axisX = {1.0F, 0.0F, 0.0F};
    snVector3f axisY = {0.0F, 1.0F, 0.0F};
    assertVec3(0.0F, 0.0F, 1.0F, sn_math_vector3fCross(axisX, axisY));
    assertVec3(-3.0F, 6.0F, -3.0F, sn_math_vector3fCross(vecA, vecB));

    snVector3f unit = sn_math_vector3fNormalize((snVector3f){3.0F, 0.0F, 4.0F});
    assertVec3(0.6F, 0.0F, 0.8F, unit);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 1.0F, sn_math_vector3fDot(unit, unit));

    // A zero vector stays zero (no NaN)
    assertVec3(0.0F, 0.0F, 0.0F,
               sn_math_vector3fNormalize((snVector3f){0.0F, 0.0F, 0.0F}));
}

// ---------------------------------------------------------
static void test_math_mat4fIdentityMultiply(void) {
    snMat4f ident;
    sn_math_mat4fIdentity(&ident);
    for (int i = 0; i < 16; i++) {
        TEST_ASSERT_FLOAT_WITHIN(EPS, (i % 5 == 0) ? 1.0F : 0.0F, ident.m[i]);
    }

    snMat4f mat;
    for (int i = 0; i < 16; i++) {
        mat.m[i] = (snFloat32)(i + 1);
    }

    // mat * I == mat and I * mat == mat
    snMat4f result;
    sn_math_mat4fMultiply(&result, &mat, &ident);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(mat.m, result.m, 16);
    sn_math_mat4fMultiply(&result, &ident, &mat);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(mat.m, result.m, 16);

    // T(1,0,0) * T(0,2,0) == T(1,2,0), with out aliasing the left operand
    snMat4f transX;
    snMat4f transY;
    snMat4f expected;
    sn_math_mat4fTranslate(&transX, (snVector3f){1.0F, 0.0F, 0.0F});
    sn_math_mat4fTranslate(&transY, (snVector3f){0.0F, 2.0F, 0.0F});
    sn_math_mat4fTranslate(&expected, (snVector3f){1.0F, 2.0F, 0.0F});
    sn_math_mat4fMultiply(&transX, &transX, &transY);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected.m, transX.m, 16);

    // Order matters: T * R rotates the point first, then translates it
    snMat4f rotZ;
    snMat4f trans;
    snMat4f composed;
    snFloat32 out[4];
    sn_math_mat4fRotateZ(&rotZ, sn_math_degToRad(90.0F));
    sn_math_mat4fTranslate(&trans, (snVector3f){10.0F, 0.0F, 0.0F});
    sn_math_mat4fMultiply(&composed, &trans, &rotZ);
    transform(&composed, 1.0F, 0.0F, 0.0F, 1.0F, out);
    assertVec4(10.0F, 1.0F, 0.0F, 1.0F, out);
}

// ---------------------------------------------------------
static void test_math_mat4fTranslate(void) {
    snMat4f trans;
    snFloat32 out[4];
    sn_math_mat4fTranslate(&trans, (snVector3f){4.0F, 5.0F, 6.0F});

    transform(&trans, 1.0F, 2.0F, 3.0F, 1.0F, out);
    assertVec4(5.0F, 7.0F, 9.0F, 1.0F, out);

    // Directions (w = 0) are not translated
    transform(&trans, 1.0F, 2.0F, 3.0F, 0.0F, out);
    assertVec4(1.0F, 2.0F, 3.0F, 0.0F, out);
}

// ---------------------------------------------------------
static void test_math_mat4fRotate(void) {
    snMat4f rot;
    snFloat32 out[4];
    snFloat32 quarter = sn_math_degToRad(90.0F);

    // Counter-clockwise looking down each axis towards the origin
    sn_math_mat4fRotateZ(&rot, quarter);
    transform(&rot, 1.0F, 0.0F, 0.0F, 1.0F, out);
    assertVec4(0.0F, 1.0F, 0.0F, 1.0F, out);  // x -> y

    sn_math_mat4fRotateX(&rot, quarter);
    transform(&rot, 0.0F, 1.0F, 0.0F, 1.0F, out);
    assertVec4(0.0F, 0.0F, 1.0F, 1.0F, out);  // y -> z

    sn_math_mat4fRotateY(&rot, quarter);
    transform(&rot, 0.0F, 0.0F, 1.0F, 1.0F, out);
    assertVec4(1.0F, 0.0F, 0.0F, 1.0F, out);  // z -> x

    // Zero angle is the identity
    snMat4f ident;
    sn_math_mat4fIdentity(&ident);
    sn_math_mat4fRotateY(&rot, 0.0F);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(ident.m, rot.m, 16);
}

// ---------------------------------------------------------
static void test_math_mat4fPerspective(void) {
    snMat4f proj;
    snFloat32 out[4];
    const snFloat32 zNear = 0.1F;
    const snFloat32 zFar = 100.0F;
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(90.0F), 1.0F, zNear, zFar);

    // Near plane -> depth 0
    transform(&proj, 0.0F, 0.0F, -zNear, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 0.0F, out[2] / out[3]);

    // Far plane -> depth 1
    transform(&proj, 0.0F, 0.0F, -zFar, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 1.0F, out[2] / out[3]);

    // w = -z
    TEST_ASSERT_FLOAT_WITHIN(EPS, zFar, out[3]);

    // With a 90 degree FOV, a point at y = -z lands on the top edge. Vulkan
    // clip space points Y down, so the top edge is y = -1.
    transform(&proj, 0.0F, 5.0F, -5.0F, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, -1.0F, out[1] / out[3]);

    // And x = -z lands on the right edge, x = +1
    transform(&proj, 5.0F, 0.0F, -5.0F, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 1.0F, out[0] / out[3]);
}

// ---------------------------------------------------------
static void test_math_mat4fOrthographic(void) {
    snMat4f proj;
    snFloat32 out[4];

    // An off-center box, to check the offsets
    sn_math_mat4fOrthographic(&proj, 0.0F, 4.0F, -1.0F, 3.0F, 2.0F, 10.0F);

    // Bottom-left on the near plane -> left edge, bottom edge (y = +1 in
    // Vulkan, which points Y down), depth 0, no perspective (w = 1)
    transform(&proj, 0.0F, -1.0F, -2.0F, 1.0F, out);
    assertVec4(-1.0F, 1.0F, 0.0F, 1.0F, out);

    // Top-right on the far plane -> right edge, top edge (y = -1), depth 1
    transform(&proj, 4.0F, 3.0F, -10.0F, 1.0F, out);
    assertVec4(1.0F, -1.0F, 1.0F, 1.0F, out);

    // GL's default view: the box from -1 to 1, +Z towards the viewer
    sn_math_mat4fOrthographic(&proj, -1.0F, 1.0F, -1.0F, 1.0F, -1.0F, 1.0F);
    transform(&proj, 0.5F, 0.5F, 1.0F, 1.0F, out);
    assertVec4(0.5F, -0.5F, 0.0F, 1.0F, out);  // nearest: z = +1
    transform(&proj, -0.5F, -0.5F, -1.0F, 1.0F, out);
    assertVec4(-0.5F, 0.5F, 1.0F, 1.0F, out);  // farthest: z = -1
}

// ---------------------------------------------------------
static void test_math_mat4fLookAt(void) {
    snMat4f view;
    snFloat32 out[4];
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 5.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});

    // The eye maps to the origin
    transform(&view, 0.0F, 0.0F, 5.0F, 1.0F, out);
    assertVec4(0.0F, 0.0F, 0.0F, 1.0F, out);

    // The target lies straight ahead, down -Z
    transform(&view, 0.0F, 0.0F, 0.0F, 1.0F, out);
    assertVec4(0.0F, 0.0F, -5.0F, 1.0F, out);

    // World +X stays to the right and world +Y stays up
    transform(&view, 1.0F, 1.0F, 0.0F, 1.0F, out);
    assertVec4(1.0F, 1.0F, -5.0F, 1.0F, out);

    // An eye on the +X axis looking at the origin: the target is ahead, and
    // world -Z is to the camera's right
    sn_math_mat4fLookAt(&view, (snVector3f){5.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    transform(&view, 0.0F, 0.0F, 0.0F, 1.0F, out);
    assertVec4(0.0F, 0.0F, -5.0F, 1.0F, out);
    transform(&view, 5.0F, 0.0F, -1.0F, 1.0F, out);
    assertVec4(1.0F, 0.0F, 0.0F, 1.0F, out);
}

// ---------------------------------------------------------
static void test_math_mat4fViewProjection(void) {
    // Camera at z = 5 looking at the origin through a 90 degree lens
    snMat4f view;
    snMat4f proj;
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 5.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(90.0F), 1.0F, 0.1F,
                             100.0F);

    // Same as proj * view
    snMat4f viewProj;
    snMat4f expected;
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);
    sn_math_mat4fMultiply(&expected, &proj, &view);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected.m, viewProj.m, 16);

    // The swapped product is a different matrix
    snMat4f swapped;
    sn_math_mat4fMultiply(&swapped, &view, &proj);
    snBool differs = false;
    for (int i = 0; i < 16; i++) {
        snFloat32 diff = swapped.m[i] - viewProj.m[i];
        if (diff > EPS || diff < -EPS) {
            differs = true;
        }
    }
    TEST_ASSERT_TRUE(differs);

    // The look-at target lands in the middle of the screen, inside the depth
    // range
    snFloat32 out[4];
    transform(&viewProj, 0.0F, 0.0F, 0.0F, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 5.0F, out[3]);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 0.0F, out[0] / out[3]);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 0.0F, out[1] / out[3]);
    TEST_ASSERT_TRUE(out[2] / out[3] > 0.0F && out[2] / out[3] < 1.0F);

    // Perspective: x = 1 at distance 5 lands at x = 1/5
    transform(&viewProj, 1.0F, 0.0F, 0.0F, 1.0F, out);
    TEST_ASSERT_FLOAT_WITHIN(EPS, 0.2F, out[0] / out[3]);

    // out may alias view or proj
    snMat4f aliased = view;
    sn_math_mat4fViewProjection(&aliased, &aliased, &proj);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected.m, aliased.m, 16);
    aliased = proj;
    sn_math_mat4fViewProjection(&aliased, &view, &aliased);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected.m, aliased.m, 16);
}

// Signed area of a triangle after the perspective divide:
// sum of (x_i * y_{i+1} - x_{i+1} * y_i) over the 3 edges, in NDC.
static snFloat32 ndcSignedArea(const snMat4f* viewProj,
                               const snVector3f tri[3]) {
    snFloat32 ndcX[3];
    snFloat32 ndcY[3];
    for (int i = 0; i < 3; i++) {
        snFloat32 out[4];
        transform(viewProj, tri[i].x, tri[i].y, tri[i].z, 1.0F, out);
        ndcX[i] = out[0] / out[3];
        ndcY[i] = out[1] / out[3];
    }
    snFloat32 area = 0.0F;
    for (int i = 0; i < 3; i++) {
        int next = (i + 1) % 3;
        area += (ndcX[i] * ndcY[next]) - (ndcX[next] * ndcY[i]);
    }
    return area;
}

// ---------------------------------------------------------
// Math-level guard for the pipeline's frontFace
// (VK_FRONT_FACE_COUNTER_CLOCKWISE): a triangle wound counter-clockwise as
// seen from the camera must stay counter-clockwise on screen. NDC Y points
// down, so counter-clockwise on screen means a negative signed area here.
static void test_math_windingThroughCamera(void) {
    // Counter-clockwise seen from +Z
    const snVector3f tri[3] = {
        {0.0F, 0.0F, 0.0F},
        {1.0F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
    };

    snMat4f view;
    snMat4f proj;
    snMat4f viewProj;
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F), 1.0F, 0.1F,
                             100.0F);

    // Seen from the front (+Z): counter-clockwise on screen, front-facing
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 5.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);
    TEST_ASSERT_TRUE(ndcSignedArea(&viewProj, tri) < 0.0F);

    // Seen from the back (-Z): clockwise on screen, culled
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, -5.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);
    TEST_ASSERT_TRUE(ndcSignedArea(&viewProj, tri) > 0.0F);
}

// ---------------------------------------------------------
// The default view (no camera) must follow the same winding rule as a real
// camera: counter-clockwise seen from +Z is front-facing.
static void test_math_windingDefaultView(void) {
    const snVector3f tri[3] = {
        {0.0F, 0.0F, 0.0F},
        {1.0F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
    };
    snMat4f viewProj;
    sn_math_mat4fOrthographic(&viewProj, -1.0F, 1.0F, -1.0F, 1.0F, -1.0F, 1.0F);
    TEST_ASSERT_TRUE(ndcSignedArea(&viewProj, tri) < 0.0F);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_math_layout);
    RUN_TEST(test_math_degToRad);
    RUN_TEST(test_math_vector3f);
    RUN_TEST(test_math_mat4fIdentityMultiply);
    RUN_TEST(test_math_mat4fTranslate);
    RUN_TEST(test_math_mat4fRotate);
    RUN_TEST(test_math_mat4fPerspective);
    RUN_TEST(test_math_mat4fOrthographic);
    RUN_TEST(test_math_mat4fLookAt);
    RUN_TEST(test_math_mat4fViewProjection);
    RUN_TEST(test_math_windingThroughCamera);
    RUN_TEST(test_math_windingDefaultView);
    return UNITY_END();
}

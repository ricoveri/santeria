/*
 * t_pal_gfx.c
 * ---------------
 * Test for PAL graphics context management
 */

#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

apGfxCtx *ctx = NULL;
apGfxCtxOpts opts = {
    .title = "Test",
    .width = 800,
    .height = 600,
};

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    ap_pal_init(NULL);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    ap_pal_shutDown();
}

// ---------------------------------------------------------
void test_gfxCtxNew(void) {
    apMemoryAllocator *null_allocator = NULL;

    // should return AP_ERR_PAL_GFX_CTX_NEW if ctx is NULL
    TEST_ASSERT(ap_pal_gfxCtxNew(NULL, &opts) == AP_ERR_PAL_GFX_CTX_NEW);

    // should return AP_ERR_PAL_GFX_CTX_NEW if opts is NULL
    TEST_ASSERT(ap_pal_gfxCtxNew(&ctx, NULL) == AP_ERR_PAL_GFX_CTX_NEW);

    // should return AP_ERR_PAL_GFX_CTX_NEW if PAL has not been initialized
    ap_pal_shutDown();
    TEST_ASSERT(ap_pal_gfxCtxNew(&ctx, &opts) == AP_ERR_PAL_GFX_CTX_NEW);

    // should return AP_ERR_PAL_GFX_CTX_NEW if memory allocation fails for the
    // new context
    ap_mem_allocNew(&null_allocator, AP_MALLOC_NULL);
    ap_pal_init(&(apPALInitParams){
        .core_allocator = null_allocator,
        .gfx_allocator = null_allocator,
    });
    TEST_ASSERT(ap_pal_gfxCtxNew(&ctx, &opts) == AP_ERR_PAL_GFX_CTX_NEW);
    ap_pal_shutDown();
    ap_mem_allocDestroy(null_allocator);
}

// ---------------------------------------------------------
void test_gfxCtxDestroy(void) {
    // should return AP_ERR_PAL_GFX_CTX_DESTROY if ctx is NULL
    TEST_ASSERT(ap_pal_gfxCtxDestroy(NULL) == AP_ERR_PAL_GFX_CTX_DESTROY);

    // should return AP_ERR_PAL_GFX_CTX_DESTROY if PAL has not been initialized
    ap_pal_gfxCtxNew(&ctx, &opts);
    ap_pal_shutDown();
    TEST_ASSERT(ap_pal_gfxCtxDestroy(ctx) == AP_ERR_PAL_GFX_CTX_DESTROY);
}

// ---------------------------------------------------------
void test_gfxCtxShow(void) {
    // should return AP_ERR_PAL_GFX_CTX_SHOW if ctx is NULL
    TEST_ASSERT(ap_pal_gfxCtxShow(NULL) == AP_ERR_PAL_GFX_CTX_SHOW);

    // should return AP_ERR_PAL_GFX_CTX_SHOW if PAL has not been initialized
    ap_pal_gfxCtxNew(&ctx, &opts);
    ap_pal_shutDown();
    TEST_ASSERT(ap_pal_gfxCtxShow(ctx) == AP_ERR_PAL_GFX_CTX_SHOW);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_gfxCtxNew);
    RUN_TEST(test_gfxCtxDestroy);
    RUN_TEST(test_gfxCtxShow);
    return UNITY_END();
}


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
 * gl_queue.c
 * ---------------
 * Renderer: what the next frame will draw
 */

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "gl/gl_queue.h"
#include "santeria/memory/memory.h"
// clang-format on

enum { SN_GL_QUEUE_INITIAL_CAPACITY = 16 };

static snGLQueue g_gl_queue = {0};
static snMemoryAllocator* g_gl_queue_allocator = NULL;

// Makes room for one more item, doubling the array when it is full
static snError sn_gl_queue_reserve(void** items, snUInt32* capacity,
                                   snUInt32 count, size_t itemSize) {
    if (count < *capacity) {
        return SN_OK;
    }

    snUInt32 newCapacity =
        *capacity == 0 ? SN_GL_QUEUE_INITIAL_CAPACITY : *capacity * 2;
    void* newItems = NULL;
    snError err = sn_mem_malloc(g_gl_queue_allocator, &newItems,
                                (size_t)newCapacity * itemSize);
    if (err != SN_OK) {
        return err;
    }

    if (*items != NULL) {
        SN_MEM_COPY(newItems, *items, (size_t)count * itemSize);
        sn_mem_free(g_gl_queue_allocator, *items);
    }
    *items = newItems;
    *capacity = newCapacity;
    return SN_OK;
}

// ---------------------------------------------------------
void sn_gl_queue_init(snMemoryAllocator* allocator) {
    SN_ASSERT(allocator != NULL);
    g_gl_queue_allocator = allocator;
    sn_gl_queue_reset();
}

// ---------------------------------------------------------
void sn_gl_queue_shutDown(void) {
    if (g_gl_queue.draws != NULL) {
        sn_mem_free(g_gl_queue_allocator, g_gl_queue.draws);
    }
    if (g_gl_queue.views != NULL) {
        sn_mem_free(g_gl_queue_allocator, g_gl_queue.views);
    }
    SN_MEM_ZERO(&g_gl_queue, sizeof(g_gl_queue));
    g_gl_queue_allocator = NULL;
    sn_gl_queue_reset();
}

// ---------------------------------------------------------
void sn_gl_queue_reset(void) {
    g_gl_queue.drawCount = 0;
    g_gl_queue.viewCount = 0;

    // No light: ambient 1 leaves vertex colors as they are
    SN_MEM_ZERO(&g_gl_queue.light, sizeof(g_gl_queue.light));
    g_gl_queue.light.ambient[0] = 1.0F;
    g_gl_queue.light.ambient[1] = 1.0F;
    g_gl_queue.light.ambient[2] = 1.0F;
}

// ---------------------------------------------------------
snError sn_gl_queue_pushDraw(const snGLMesh* mesh, const snMat4f* model) {
    snError err =
        sn_gl_queue_reserve((void**)&g_gl_queue.draws, &g_gl_queue.drawCapacity,
                            g_gl_queue.drawCount, sizeof(snGLQueuedDraw));
    if (err != SN_OK) {
        return err;
    }

    g_gl_queue.draws[g_gl_queue.drawCount++] = (snGLQueuedDraw){
        .mesh = mesh,
        .model = *model,
        .view = g_gl_queue.viewCount,
    };
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_gl_queue_pushView(const snMat4f* viewProj) {
    snError err =
        sn_gl_queue_reserve((void**)&g_gl_queue.views, &g_gl_queue.viewCapacity,
                            g_gl_queue.viewCount, sizeof(snMat4f));
    if (err != SN_OK) {
        return err;
    }

    g_gl_queue.views[g_gl_queue.viewCount++] = *viewProj;
    return SN_OK;
}

// ---------------------------------------------------------
void sn_gl_queue_setLight(const snVkLightUBO* light) {
    g_gl_queue.light = *light;
}

// ---------------------------------------------------------
const snGLQueue* sn_gl_queue_get(void) { return &g_gl_queue; }

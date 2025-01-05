// FIXME: doc me

#include <SDL3/SDL.h>

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/log.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_input.h"
#include "pal_internal.h"
// clang-format on

typedef struct {
    apInputActionType type;
    apInputActionStatus status;
} apInputActionMapRecord;

// // FIXME: move me to a more general game state structure
// static apInputActionMapRecord *g_input_action_map[AP_IN_ACTION_ID_MAX + 1] =
// {
//     0};

// CONTINUEHERE: implement
// * an input callback
// * an input context (or at least how to create them or something)
typedef struct {
    apInputActionId id;
    apUInt32 SDL_event_type;
    union {
        SDL_Scancode key_scancode;
    } SDL_event_source;
} apInputBinding;

typedef struct apInputContext {
    apInputBinding *bindings;
    apUInt32 num_bindings;
    apInputActionMapRecord *action_map[AP_IN_ACTION_ID_MAX + 1];
} apInputContext;

static apInputContext *g_input_context_active = NULL;

static apMemoryAllocator *g_input_allocator = NULL;
static apBool g_input_init = false;

// FIXME: doc me
static void ap_input_SDLInputEventsCallback(const SDL_Event *evt) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_context_active);
    AP_ASSERT(evt != NULL);
}

// ---------------------------------------------------------
void ap_input_setActiveContext(apInputContext *context) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(context != NULL);

    g_input_context_active = context;
}

// ---------------------------------------------------------
apError ap_input_init(apMemoryAllocator *allocator) {
    AP_ASSERT(allocator != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // Initialize the memory allocator.
    g_input_allocator = allocator;

    // Set the initialization flag.
    g_input_init = true;

    // FIXME: set the input callback on PAL_core
    ap_pal_setInputEventsCallback(ap_input_SDLInputEventsCallback);

    // log it
    AP_LOG_INFO("PAL: input: initialized");

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_input_wasInit(void) { return g_input_init; }

// ---------------------------------------------------------
void ap_input_shutDown(void) {
    AP_LOG_DEBUG("PAL: input: shutting down");
    // Reset the global variables.
    g_input_allocator = NULL;
    g_input_init = false;
}

#define AP_IN_ACTION_STR(t) \
    case t:                 \
        return #t

static const char *ap_input_actionTypeToString(apInputActionType type) {
    switch (type) {
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_NONE);
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_BUTTON);
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_AXIS);
    }
    return "AP_IN_ACTION_TYPE_UNKNOWN";
}

// ---------------------------------------------------------
apError ap_input_contextNew(apInputContext **context) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(context != NULL);

    // Allocate a new input context.
    apError err = ap_mem_malloc(g_input_allocator, (void **)context,
                                sizeof(apInputContext));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*context, sizeof(apInputContext));

    // all good
    return AP_OK;
}

// ---------------------------------------------------------
void ap_input_contextDestroy(apInputContext *context) {
    // Clear the action map.
    for (apInputActionId i = 0; i != AP_IN_ACTION_ID_MAX; i++) {
        AP_MEM_FREE(g_input_allocator, context->action_map[i]);
    }

    // Free the context.
    AP_MEM_FREE(g_input_allocator, context);
}

// ---------------------------------------------------------
apError ap_input_bindAction(apInputBindActionParams *params) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(params != NULL);

    // Check if the action ID is within the valid range.
    if (params->id <= AP_IN_ACTION_ID_MIN ||
        params->id == AP_IN_ACTION_ID_MAX) {
        AP_RETURN_ERR(
            AP_ERR_IN_BIND_ACTION,
            "PAL: input: invalid action ID: %d: action IDs must be specified "
            "between %d and %d",
            params->id, AP_IN_ACTION_ID_MIN + 1, AP_IN_ACTION_ID_MAX - 1);
    }

    apInputContext *context = params->context;

    // Check whether the action ID has already been registered.
    if (context->action_map[params->id] != NULL) {
        AP_RETURN_ERR(AP_ERR_IN_BIND_ACTION,
                      "PAL: input: action ID %d has already been bound",
                      params->id);
    }

    // Allocate a new action map record.
    apError err = ap_mem_malloc(g_input_allocator,
                                (void **)&context->action_map[params->id],
                                sizeof(apInputActionMapRecord));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(context->action_map[params->id],
                sizeof(apInputActionMapRecord));

    // Set the action type.
    // at this point, status is zeroed out
    context->action_map[params->id]->type = params->type;

    // FIXME: implement me: insert the new action on the specified input context

    AP_LOG_DEBUG("PAL: input: bound action, id: %d: type: %s", params->id,
                 ap_input_actionTypeToString(params->type));

    // all good
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_input_getActionStatus(apInputContext *context,
                                 apInputActionId action,
                                 apInputActionStatus *status) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(status != NULL);

    // is action even registered?
    if (context->action_map[action] == NULL) {
        AP_RETURN_ERR(AP_ERR_IN_GET_ACTION_STATUS,
                      "PAL: input: action ID %d hasn't been bound to anything",
                      action);
    }

    // copy the status
    *status = context->action_map[action]->status;

    return AP_OK;
}

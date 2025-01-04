// FIXME: doc me

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/log.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_input.h"
// clang-format on

typedef struct {
    apInputActionId id;
    apInputActionType type;
    apInputActionStatus status;
} apInputActionMapRecord;

static apMemoryAllocator *g_input_allocator = NULL;
static apBool g_input_init = false;

// FIXME: move me to a more general game state structure
static apInputActionMapRecord *g_input_action_map[AP_IN_ACTION_ID_MAX + 1] = {
    0};

// ---------------------------------------------------------
apError ap_input_init(apMemoryAllocator *allocator) {
    AP_ASSERT(allocator != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // Initialize the memory allocator.
    g_input_allocator = allocator;

    // Set the initialization flag.
    g_input_init = true;

    // FIXME: set the input callback on PAL_core

    // log it
    AP_LOG_INFO("PAL: input: initialized");

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_input_wasInit(void) { return g_input_init; }

// ---------------------------------------------------------
void ap_input_shutDown(void) {
    AP_LOG_DEBUG("PAL: input: shutting down");
    // Clear the action map.
    for (apInputActionId i = 0; i <= AP_IN_ACTION_ID_MAX; ++i) {
        AP_MEM_FREE(g_input_allocator, g_input_action_map[i]);
    }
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
apError ap_input_registerAction(apInputRegisterActionParams *params) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(params != NULL);

    // Check if the action ID is within the valid range.
    if (params->id <= AP_IN_ACTION_ID_MIN ||
        params->id >= AP_IN_ACTION_ID_MAX) {
        AP_RETURN_ERR(
            AP_ERR_IN_REGISTER_ACTION,
            "PAL: input: invalid action ID: %d: action IDs must be specified "
            "between %d and %d",
            params->id, AP_IN_ACTION_ID_MIN, AP_IN_ACTION_ID_MAX);
    }
    return AP_OK;

    // Check whether the action ID has already been registered.
    if (g_input_action_map[params->id] != NULL) {
        AP_RETURN_ERR(AP_ERR_IN_REGISTER_ACTION,
                      "PAL: input: action ID %d has already been registered",
                      params->id);
    }

    // Allocate a new action map record.
    apError err = ap_mem_malloc(g_input_allocator,
                                (void **)&g_input_action_map[params->id],
                                sizeof(apInputActionMapRecord));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(g_input_action_map[params->id], sizeof(apInputActionMapRecord));

    // Set the action ID.
    // at this point, status is zeroed out
    g_input_action_map[params->id]->id = params->id;

    // Set the action type.
    g_input_action_map[params->id]->type = params->type;

    // FIXME: implement me: insert the new action on the specified input context

    AP_LOG_DEBUG("PAL: input: registered action, id: %d: type: %s", params->id,
                 ap_input_actionTypeToString(params->type));

    // all good
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_input_getActionStatus(apInputActionId action,
                                 apInputActionStatus *status) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(status != NULL);

    // is action even registered?
    if (g_input_action_map[action] == NULL) {
        AP_RETURN_ERR(AP_ERR_IN_GET_ACTION_STATUS,
                      "PAL: input: action ID %d is not registered", action);
    }

    // copy the status
    *status = g_input_action_map[action]->status;

    return AP_OK;
}

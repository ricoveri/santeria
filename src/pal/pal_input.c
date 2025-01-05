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
    apInputActionState state;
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
    apUInt32 SDL_input_event_source_type;
    union {
        SDL_Scancode key_scancode;
    } SDL_input_event_source;
} apInputBinding;

// FIXME: move me to limits.h
#define AP_ACTION_INPUT_BINDING_MAX 512U

typedef struct apInputContext {
    apInputBinding bindings[AP_ACTION_INPUT_BINDING_MAX];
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

// FIXME: doc me
static apError ap_input_actionMapRecordNew(apInputActionMapRecord **record,
                                           apInputActionType type) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(record != NULL);

    // Allocate a new action map record.
    apError err = ap_mem_malloc(g_input_allocator, (void **)record,
                                sizeof(apInputActionMapRecord));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*record, sizeof(apInputActionMapRecord));

    // Set the action type.
    (*record)->type = type;

    // all good
    return AP_OK;
}

#define AP_IN_RETURN_SDL_INPUT_EVENT(t, sdl_t) \
    case t:                                    \
        return sdl_t

static apInt32 ap_input_actionTriggerToSDLInputEvent(
    apInputActionType type, apInputActionTrigger *trigger) {
    AP_ASSERT(trigger != NULL);

    if (type == AP_IN_ACTION_TYPE_BUTTON) {
        switch (trigger->button) {
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_ESCAPE, SDL_SCANCODE_ESCAPE);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_X, SDL_SCANCODE_X);
            default:
                break;
        }
    }

    // FIXME: no support for axis triggers yet
    if (type == AP_IN_ACTION_TYPE_AXIS) {
        switch (trigger->axis) {
            default:
                break;
        }
    }

    return -1;
}

typedef struct {
    apInputContext *context;
    apInputActionId action_id;
    apInputActionType action_type;
    apInputActionTrigger *action_trigger;
} apInputContextBindInsertParams;

static apError ap_input_contextBindingInsert(
    apInputContextBindInsertParams *params) {
    apInt32 binding_index = 0;

    // get the binding index
    // this will translate the action trigger to an SDL input event
    binding_index = ap_input_actionTriggerToSDLInputEvent(
        params->action_type, params->action_trigger);
    if (binding_index < 0) {
        AP_RETURN_ERR(
            AP_ERR_IN_BIND_ACTION,
            "PAL: input: failed to bind action ID %d: unknown trigger",
            params->action_id);
    }

    // check if an action is already bound to this input event
    if (params->context->bindings[binding_index].id != AP_IN_ACTION_ID_NOOP) {
        AP_RETURN_ERR(AP_ERR_IN_BIND_ACTION,
                      "PAL: input: failed to bind action ID %d: input event "
                      "already bound",
                      params->action_id);
    }

    // proceed with the binding
    params->context->bindings[binding_index].id = params->action_id;
    if (params->action_type == AP_IN_ACTION_TYPE_BUTTON) {
        params->context->bindings[binding_index]
            .SDL_input_event_source.key_scancode = binding_index;
    }

    return AP_OK;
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
    apError err = ap_input_actionMapRecordNew(&context->action_map[params->id],
                                              params->type);
    if (err != AP_OK) {
        return err;
    }

    // insert binding(s) into the context for the action
    for (apUInt32 i = 0; i < params->num_triggers; i++) {
        apInputActionTrigger *trigger = &params->triggers[i];
        err = ap_input_contextBindingInsert(&(apInputContextBindInsertParams){
            .context = context,
            .action_id = params->id,
            .action_type = params->type,
            .action_trigger = trigger,
        });
        if (err != AP_OK) {
            return err;
        }
    }

    AP_LOG_DEBUG("PAL: input: bound action, id: %d: type: %s", params->id,
                 ap_input_actionTypeToString(params->type));

    // all good
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_input_getActionState(apInputContext *context, apInputActionId action,
                                apInputActionState *state) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(state != NULL);

    // is action even registered?
    if (context->action_map[action] == NULL) {
        AP_RETURN_ERR(AP_ERR_IN_GET_ACTION_STATUS,
                      "PAL: input: action ID %d hasn't been bound to anything",
                      action);
    }

    // copy the status
    *state = context->action_map[action]->state;

    return AP_OK;
}

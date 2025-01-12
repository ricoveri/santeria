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
 * pal_input.c
 * ---------------
 * PAL: Input system
 */

#include <SDL3/SDL.h>

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/limits.h"
#include "aperture/log.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_input.h"
#include "pal_internal.h"
// clang-format on

/**
 * @struct apInputActionMapRecord
 * @brief Represents a record in the input action map.
 *
 * This structure is used to map input actions to their corresponding types and
 * states.
 *
 * @var apInputActionMapRecord::type
 * The type of the input action.
 *
 * @var apInputActionMapRecord::state
 * The state of the input action.
 */
typedef struct {
    apInputActionType type;
    apInputActionState state;
} apInputActionMapRecord;

/**
 * @struct apInputBinding
 * @brief Represents an input binding in the application.
 *
 * This structure is used to map an input action to a specific SDL input event
 * source (e.g. keyboard scancode presses, mouse button presses, etc.).
 *
 * @var apInputBinding::action_id
 * The identifier for the input action.
 *
 * @var apInputBinding::SDL_input_event_source
 * A union representing the SDL input event source.
 *
 * @var apInputBinding::SDL_input_event_source.key_scancode
 * The scancode of the key if the input event source is a keyboard.
 */
typedef struct {
    apInputActionId action_id;
    union {
        SDL_Scancode key_scancode;
    } SDL_input_event_source;
} apInputBinding;

/**
 * @struct apInputContext
 * @brief Represents the input context for the application.
 *
 * An input context carries a set of input bindings and actions associated with
 * them as well as the current state of the input actions.
 * This is meant to be contantly updated by the input events callback function
 * set on PAL_core by calling ap_pal_setInputEventsCallback.
 * see: ap_pal_setInputEventsCallback
 * see: ap_pal_pollEvents see:
 * see: ap_input_SDLInputEventsCallback
 *
 * @var apInputContext::bindings
 * Array of input bindings. The size of the array is defined by
 * AP_ACTION_INPUT_BINDING_MAX.
 *
 * @var apInputContext::action_map
 * Array of pointers to action map records. The size of the array is defined by
 * AP_IN_ACTION_ID_MAX + 1.
 */
typedef struct apInputContext {
    apInputBinding bindings[AP_ACTION_INPUT_BINDING_MAX];
    apInputActionMapRecord *action_map[AP_IN_ACTION_ID_MAX + 1];
} apInputContext;

// Currently active input context.
static apInputContext *g_input_context_active = NULL;

// Memory allocator for the input system.
static apMemoryAllocator *g_input_allocator = NULL;

// Initialization flag for the input system.
static apBool g_input_init = false;

/**
 * @brief Callback function to handle SDL input events.
 *
 * This function processes SDL input events and updates the input context
 * accordingly. It handles keyboard events and updates the state of the
 * corresponding actions based on the event type in the currently active
 * input context.
 *
 * @param evt Pointer to the SDL_Event structure containing the event data.
 *
 * @note This function assumes that the input system has been initialized
 *       and that there is an active input context.
 *
 * @pre g_input_init must be true.
 * @pre g_input_context_active must not be NULL.
 * @pre evt must not be NULL.
 */
static void ap_input_SDLInputEventsCallback(const SDL_Event *evt) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_context_active);
    AP_ASSERT(evt != NULL);

    apInputContext *context = g_input_context_active;
    if (!context) {
        AP_LOG_ERROR("PAL: input: no active input context set");
        return;
    }

    // process the incoming input event
    switch (evt->type) {
        // keyboard events
        // ----------------
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            AP_LOG_DEBUG(
                "PAL: input: keyboard event received: %s: scancode: %03d",
                evt->type == SDL_EVENT_KEY_DOWN ? "SDL_EVENT_KEY_DOWN"
                                                : "SDL_EVENT_KEY_UP",
                evt->key.scancode);

            apUInt32 binding_index = evt->key.scancode;

            // check if the input event is bound to an action
            apInputActionId action_id =
                context->bindings[binding_index].action_id;
            if (action_id == AP_IN_ACTION_ID_NOOP) {
                break;
            }

            // get the action map record in current context
            apInputActionMapRecord *record = context->action_map[action_id];
            if (record == NULL) {
                break;
            }

            // update the action state
            record->state.button_pressed = (evt->type == SDL_EVENT_KEY_DOWN);
        } break;
        default:
            break;
    }

    // FIMXE: implement mouse input events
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

    // set the input callback on PAL_core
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

SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-function")
/**
 * @brief Converts an apInputActionType enum value to its corresponding string
 * representation.
 *
 * This function takes an apInputActionType enum value and returns a string that
 * represents the type of input action. If the input action type is not
 * recognized, it returns "AP_IN_ACTION_TYPE_UNKNOWN".
 *
 * @param type The apInputActionType enum value to be converted to a string.
 * @return A constant character pointer to the string representation of the
 * input action type.
 */
static const char *ap_input_actionTypeToString(apInputActionType type) {
    switch (type) {
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_NONE);
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_BUTTON);
        AP_IN_ACTION_STR(AP_IN_ACTION_TYPE_AXIS);
    }
    return "AP_IN_ACTION_TYPE_UNKNOWN";
}
SANTERIA_CLANG_SUPPRESS_WARNING_POP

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

/**
 * @brief Allocates and initializes a new action map record.
 *
 * This function allocates memory for a new action map record and initializes
 * it with the specified action type.
 *
 * @param[out] record A pointer to the location where the new action map record
 *                    pointer will be stored.
 * @param[in] type The action type to be set in the new action map record.
 *
 * @return AP_OK on success, or an error code on failure.
 */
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

/**
 * @brief Translates an input action trigger to an SDL input event.
 *
 * This function takes an input action type and a trigger, and translates
 * the trigger to the corresponding SDL input event. Currently, it supports
 * button triggers and returns the corresponding SDL scancode for specific
 * buttons. Axis triggers are not yet supported.
 *
 * @param type The type of the input action (button or axis).
 * @param trigger Pointer to the input action trigger.
 * @return The SDL scancode corresponding to the input action trigger, or -1 if
 *         the trigger is not supported or invalid.
 */
static apInt32 ap_input_translateActionTriggerToSDLInputEvent(
    apInputActionType type, apInputActionTrigger *trigger) {
    AP_ASSERT(trigger != NULL);

    if (type == AP_IN_ACTION_TYPE_BUTTON) {
        switch (trigger->button) {
            // -- Escape key
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_ESCAPE, SDL_SCANCODE_ESCAPE);

            // -- Backtick key
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_GRAVE, SDL_SCANCODE_GRAVE);

            // -- Number keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_0, SDL_SCANCODE_0);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_1, SDL_SCANCODE_1);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_2, SDL_SCANCODE_2);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_3, SDL_SCANCODE_3);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_4, SDL_SCANCODE_4);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_5, SDL_SCANCODE_5);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_6, SDL_SCANCODE_6);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_7, SDL_SCANCODE_7);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_8, SDL_SCANCODE_8);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_9, SDL_SCANCODE_9);

            // -- Right side symbol keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_PLUS, SDL_SCANCODE_KP_PLUS);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_MINUS,
                                         SDL_SCANCODE_KP_MINUS);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_LEFTBRACKET,
                                         SDL_SCANCODE_LEFTBRACKET);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_RIGHTBRACKET,
                                         SDL_SCANCODE_RIGHTBRACKET);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_BACKSLASH,
                                         SDL_SCANCODE_BACKSLASH);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_SEMICOLON,
                                         SDL_SCANCODE_SEMICOLON);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_APOSTROPHE,
                                         SDL_SCANCODE_APOSTROPHE);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_COMMA, SDL_SCANCODE_COMMA);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_PERIOD, SDL_SCANCODE_PERIOD);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_SLASH, SDL_SCANCODE_SLASH);

            // -- Right side modifier keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_BACKSPACE,
                                         SDL_SCANCODE_BACKSPACE);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_ENTER, SDL_SCANCODE_RETURN);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_RSHIFT, SDL_SCANCODE_RSHIFT);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_RCTRL, SDL_SCANCODE_RCTRL);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_RMETA, SDL_SCANCODE_RGUI);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_RALT, SDL_SCANCODE_RALT);

            // -- The space key
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_SPACE, SDL_SCANCODE_SPACE);

            // -- Function keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F1, SDL_SCANCODE_F1);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F2, SDL_SCANCODE_F2);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F3, SDL_SCANCODE_F3);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F4, SDL_SCANCODE_F4);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F5, SDL_SCANCODE_F5);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F6, SDL_SCANCODE_F6);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F7, SDL_SCANCODE_F7);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F8, SDL_SCANCODE_F8);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F9, SDL_SCANCODE_F9);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F10, SDL_SCANCODE_F10);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F11, SDL_SCANCODE_F11);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F12, SDL_SCANCODE_F12);

            // -- Left side modifier keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_TAB, SDL_SCANCODE_TAB);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_CAPSLOCK,
                                         SDL_SCANCODE_CAPSLOCK);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_LSHIFT, SDL_SCANCODE_LSHIFT);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_LCTRL, SDL_SCANCODE_LCTRL);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_LMETA, SDL_SCANCODE_LGUI);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_LALT, SDL_SCANCODE_LALT);

            // -- Letter keys
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_A, SDL_SCANCODE_A);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_B, SDL_SCANCODE_B);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_C, SDL_SCANCODE_C);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_D, SDL_SCANCODE_D);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_E, SDL_SCANCODE_E);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_F, SDL_SCANCODE_F);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_G, SDL_SCANCODE_G);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_H, SDL_SCANCODE_H);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_I, SDL_SCANCODE_I);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_J, SDL_SCANCODE_J);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_K, SDL_SCANCODE_K);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_L, SDL_SCANCODE_L);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_M, SDL_SCANCODE_M);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_N, SDL_SCANCODE_N);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_O, SDL_SCANCODE_O);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_P, SDL_SCANCODE_P);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_Q, SDL_SCANCODE_Q);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_R, SDL_SCANCODE_R);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_S, SDL_SCANCODE_S);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_T, SDL_SCANCODE_T);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_U, SDL_SCANCODE_U);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_V, SDL_SCANCODE_V);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_W, SDL_SCANCODE_W);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_X, SDL_SCANCODE_X);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_Y, SDL_SCANCODE_Y);
            AP_IN_RETURN_SDL_INPUT_EVENT(AP_IN_KEY_Z, SDL_SCANCODE_Z);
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

/**
 * @struct apInputContextBindInsertParams
 * @brief Structure to hold parameters for inserting a binding into an input
 * context.
 *
 * This structure contains the necessary parameters to insert a new binding into
 * an input context.
 *
 * @var apInputContextBindInsertParams::context
 * Pointer to the input context where the binding will be inserted.
 *
 * @var apInputContextBindInsertParams::action_id
 * Identifier for the input action to be bound.
 *
 * @var apInputContextBindInsertParams::action_type
 * Type of the input action to be bound.
 *
 * @var apInputContextBindInsertParams::action_trigger
 * Pointer to the trigger associated with the input action.
 */
typedef struct {
    apInputContext *context;
    apInputActionId action_id;
    apInputActionType action_type;
    apInputActionTrigger *action_trigger;
} apInputContextBindInsertParams;

/**
 * @brief Inserts a binding into the input context.
 *
 * This function translates an action trigger to an SDL input event and inserts
 * the corresponding binding into the input context. It ensures that the input
 * event is not already bound to another action before proceeding with the
 * binding.
 *
 * @param params Pointer to the parameters required for binding insertion.
 *               - action_type: The type of action to bind.
 *               - action_trigger: The trigger for the action.
 *               - action_id: The ID of the action to bind.
 *               - context: The input context where the binding will be
 * inserted.
 *
 * @return apError AP_OK on success, or an error code on failure.
 *         - AP_ERR_IN_BIND_ACTION: If the action trigger is unknown or the
 * input event is already bound to another action.
 */
static apError ap_input_contextBindingInsert(
    apInputContextBindInsertParams *params) {
    // get the binding index
    // this will translate the action trigger to an SDL input event
    apInt32 binding_index = 0;
    binding_index = ap_input_translateActionTriggerToSDLInputEvent(
        params->action_type, params->action_trigger);
    if (binding_index < 0) {
        AP_RETURN_ERR(
            AP_ERR_IN_BIND_ACTION,
            "PAL: input: failed to bind action ID %d: unknown trigger",
            params->action_id);
    }

    // check if an action is already bound to this input event
    if (params->context->bindings[binding_index].action_id !=
        AP_IN_ACTION_ID_NOOP) {
        AP_RETURN_ERR(AP_ERR_IN_BIND_ACTION,
                      "PAL: input: failed to bind action ID %d: input event "
                      "already bound",
                      params->action_id);
    }

    // proceed with the binding
    params->context->bindings[binding_index].action_id = params->action_id;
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
    if (params->action_id <= AP_IN_ACTION_ID_MIN ||
        params->action_id == AP_IN_ACTION_ID_MAX) {
        AP_RETURN_ERR(
            AP_ERR_IN_BIND_ACTION,
            "PAL: input: invalid action ID: %d: action IDs must be specified "
            "between %d and %d",
            params->action_id, AP_IN_ACTION_ID_MIN + 1,
            AP_IN_ACTION_ID_MAX - 1);
    }

    apInputContext *context = params->context;

    // Check whether the action ID has already been registered.
    if (context->action_map[params->action_id] != NULL) {
        AP_RETURN_ERR(AP_ERR_IN_BIND_ACTION,
                      "PAL: input: action ID %d has already been bound",
                      params->action_id);
    }

    apError err = AP_OK;

    // insert binding(s) into the context for the action
    for (apUInt32 i = 0; i < params->num_action_triggers; i++) {
        apInputActionTrigger *action_trigger = &params->action_triggers[i];
        err = ap_input_contextBindingInsert(&(apInputContextBindInsertParams){
            .context = context,
            .action_id = params->action_id,
            .action_type = params->action_type,
            .action_trigger = action_trigger,
        });
        if (err != AP_OK) {
            return err;
        }
    }

    // Allocate a new action map record.
    err = ap_input_actionMapRecordNew(&context->action_map[params->action_id],
                                      params->action_type);
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("PAL: input: bound action, id: %d: type: %s",
                 params->action_id,
                 ap_input_actionTypeToString(params->action_type));

    // all good
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_input_getActionState(apInputContext *context, apInputActionId action,
                                apInputActionState *state) {
    AP_ASSERT(g_input_init);
    AP_ASSERT(g_input_allocator != NULL);
    AP_ASSERT(state != NULL);

    // is action even bound?
    if (context->action_map[action] == NULL) {
        AP_RETURN_ERR(AP_ERR_IN_GET_ACTION_STATUS,
                      "PAL: input: action ID %d hasn't been bound to anything",
                      action);
    }

    // copy the status
    *state = context->action_map[action]->state;

    return AP_OK;
}

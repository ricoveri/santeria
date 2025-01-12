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
 * pal_input.h
 * ---------------
 * PAL: Input system
 */

// FIXME: implement gamepad support
// FIXME: implement mouse support

#ifndef SN_PAL_INPUT_H
#define SN_PAL_INPUT_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/math/math_vector.h"
// clang-format on

/**
 * @typedef snInputActionId
 * @brief A type definition for input action identifiers.
 *
 * This type is used to represent unique identifiers for input actions
 * within the application. It is defined as an unsigned 8-bit integer.
 */
typedef snUInt8 snInputActionId;

/**
 * @enum snInputActionType
 * @brief Enumeration for different types of input actions.
 *
 * This enumeration defines the types of input actions that can be
 * recognized by the system. It includes:
 * - SN_IN_ACTION_TYPE_NONE: No action.
 * - SN_IN_ACTION_TYPE_BUTTON: Button press action.
 * - SN_IN_ACTION_TYPE_AXIS: Axis movement action.
 */
typedef enum {
    SN_IN_ACTION_TYPE_NONE = 0,
    SN_IN_ACTION_TYPE_BUTTON,
    SN_IN_ACTION_TYPE_AXIS
} snInputActionType;

// NOLINTBEGIN(misc-confusable-identifiers)
/**
 * @enum snInputSourceButton
 * @brief Enumeration for input source buttons.
 *
 * This enumeration defines constants for various input source buttons,
 * including keyboard keys and mouse buttons.
 */
typedef enum {
    SN_IN_KEY_UNKNOWN = 0,

    // Keyboard keys
    // ----------------

    // Escape key
    SN_IN_KEY_ESCAPE,

    // -- Backtick key
    SN_IN_KEY_GRAVE,

    // -- Number keys
    SN_IN_KEY_0,
    SN_IN_KEY_1,
    SN_IN_KEY_2,
    SN_IN_KEY_3,
    SN_IN_KEY_4,
    SN_IN_KEY_5,
    SN_IN_KEY_6,
    SN_IN_KEY_7,
    SN_IN_KEY_8,
    SN_IN_KEY_9,

    // -- Right side symbol keys
    SN_IN_KEY_PLUS,
    SN_IN_KEY_MINUS,
    SN_IN_KEY_LEFTBRACKET,
    SN_IN_KEY_RIGHTBRACKET,
    SN_IN_KEY_BACKSLASH,
    SN_IN_KEY_SEMICOLON,
    SN_IN_KEY_APOSTROPHE,
    SN_IN_KEY_COMMA,
    SN_IN_KEY_PERIOD,
    SN_IN_KEY_SLASH,

    // -- right side modifier keys
    SN_IN_KEY_BACKSPACE,
    SN_IN_KEY_ENTER,
    SN_IN_KEY_RSHIFT,
    SN_IN_KEY_RCTRL,
    SN_IN_KEY_RMETA,  // windows key normally
    SN_IN_KEY_RALT,

    // -- the space key
    SN_IN_KEY_SPACE,

    // -- Function keys
    SN_IN_KEY_F1,
    SN_IN_KEY_F2,
    SN_IN_KEY_F3,
    SN_IN_KEY_F4,
    SN_IN_KEY_F5,
    SN_IN_KEY_F6,
    SN_IN_KEY_F7,
    SN_IN_KEY_F8,
    SN_IN_KEY_F9,
    SN_IN_KEY_F10,
    SN_IN_KEY_F11,
    SN_IN_KEY_F12,

    // -- Left side modifier keys
    SN_IN_KEY_TAB,
    SN_IN_KEY_CAPSLOCK,
    SN_IN_KEY_LSHIFT,
    SN_IN_KEY_LCTRL,
    SN_IN_KEY_LMETA,  // windows key normally
    SN_IN_KEY_LALT,

    // -- Alphabet keys
    SN_IN_KEY_A,
    SN_IN_KEY_B,
    SN_IN_KEY_C,
    SN_IN_KEY_D,
    SN_IN_KEY_E,
    SN_IN_KEY_F,
    SN_IN_KEY_G,
    SN_IN_KEY_H,
    SN_IN_KEY_I,
    SN_IN_KEY_J,
    SN_IN_KEY_K,
    SN_IN_KEY_L,
    SN_IN_KEY_M,
    SN_IN_KEY_N,
    SN_IN_KEY_O,
    SN_IN_KEY_P,
    SN_IN_KEY_Q,
    SN_IN_KEY_R,
    SN_IN_KEY_S,
    SN_IN_KEY_T,
    SN_IN_KEY_U,
    SN_IN_KEY_V,
    SN_IN_KEY_W,
    SN_IN_KEY_X,
    SN_IN_KEY_Y,
    SN_IN_KEY_Z,

    // Mouse buttons
    // ----------------
    SN_IN_MOUSE_BUTTON_LEFT,
    SN_IN_MOUSE_BUTTON_MIDDLE,
    SN_IN_MOUSE_BUTTON_RIGHT,
    SN_IN_MOUSE_BUTTON_M1,
    SN_IN_MOUSE_BUTTON_M2,
} snInputSourceButton;
// NOLINTEND(misc-confusable-identifiers)

/**
 * @enum snInputSourceAxis
 * @brief Enumeration of input source axes.
 *
 * This enumeration defines various input source axes that can be used
 * in the application. Currently, it includes mouse position and mouse
 * wheel axes. Future implementations may include other devices such as
 * gamepads and joysticks.
 */
typedef enum {
    SN_IN_AXIS_UNKNOWN = 0,

    // Mouse axes
    SN_IN_AXIS_MOUSE_POSITION,
    SN_IN_AXIS_MOUSE_WHEEL,

    // FIXME: Other devices include gamepads, joysticks, etc.
    // FIXME: implement this when the time comes
} snInputSourceAxis;

/**
 * @union snInputActionTrigger
 * @brief Represents an input action trigger, an abstraction which can be either
 * a button or an axis.
 *
 * The specific type of input source can be determined by the context in which
 * this union is used.
 */
typedef union {
    snInputSourceButton button;
    snInputSourceAxis axis;
} snInputActionTrigger;

/**
 * @brief an input context represents a set of input bindings and actions
 * associated with them. Everything input-wise happens within an input context.
 * So they must be created and set as active before any input can be processed.
 * see: sn_input_contextNew
 * see: ap_input contextDestroy
 * see: sn_input_setActiveContext
 */
typedef struct snInputContext snInputContext;

/**
 * @struct snInputBindActionParams
 * @brief Structure to hold parameters for binding an input action.
 *
 * This structure contains the necessary parameters to bind an input action,
 * including the action ID, type, triggers, number of triggers, and the context
 * to be bound to.
 * see: sn_input_bindAction
 */
typedef struct {
    snInputActionId action_id;              // action ID
    snInputActionType action_type;          // action type
    snInputActionTrigger* action_triggers;  // action triggers
    snUInt32 num_action_triggers;           // number of action triggers
    snInputContext* context;  // input context to bind the action to
} snInputBindActionParams;

/**
 * @union snInputActionState
 * @brief Represents the state of an input action.
 *
 * This union can represent different types of input actions, such as button
 * presses or axis movements.
 *
 * @var snInputActionState::button_pressed
 * Indicates whether a button is pressed.
 *
 * @var snInputActionState::axis_position
 * Represents the position of an axis (e.g., joystick or mouse).
 * Note: Mouse support is not implemented at the time of writing.
 *
 * @var snInputActionState::axis_value
 * Represents the value of an axis (e.g., joystick or analog stick).
 */
typedef union {
    snBool button_pressed;

    // FIXME: implement this when the time comes
    // FIXME: at the time of writing, mouse support is not implemented
    apVector2u axis_position;
    apVector2f axis_value;
} snInputActionState;

/**
 * @brief Initializes the input system.
 *
 * This function initializes the input system using the provided memory
 * allocator.
 *
 * @param allocator A pointer to the memory allocator to be used for input
 * system allocations.
 * @return Returns an snError code indicating the success or failure of the
 * initialization.
 */
snError sn_input_init(snMemoryAllocator* allocator);

/**
 * @brief Checks if the input system was initialized.
 *
 * This function returns a boolean value indicating whether the input system
 * has been successfully initialized.
 *
 * @return snBool True if the input system was initialized, false otherwise.
 */
snBool sn_input_wasInit(void);

/**
 * @brief Shuts down the input system.
 *
 * This function is responsible for performing any necessary cleanup
 * and shutdown procedures for the input system. It should be called
 * when the input system is no longer needed, typically during the
 * application's shutdown process.
 */
void sn_input_shutDown(void);

/**
 * @brief Binds an action to an input.
 *
 * This function binds a specified action to one or more input triggers.
 *
 * @param params A pointer to a structure containing the parameters for the
 * action binding. This structure should be of type `snInputBindActionParams`.
 *
 * @return Returns an `snError` code indicating the success or failure of the
 * binding operation.
 */
snError sn_input_bindAction(snInputBindActionParams* params);

/**
 * @brief Retrieves the state of a specified input action.
 *
 * @param context Pointer to the input context.
 * @param action The ID of the input action to query.
 * @param state Pointer to a variable where the state of the input action will
 * be stored.
 * @return An error code indicating the success or failure of the operation.
 */
snError sn_input_getActionState(snInputContext* context, snInputActionId action,
                                snInputActionState* state);
/**
 * @brief Creates a new input context.
 *
 * This function allocates and initializes a new input context.
 *
 * @param[out] context A pointer to a pointer that will receive the newly
 * created input context.
 * @return An error code indicating the success or failure of the operation.
 */
snError sn_input_contextNew(snInputContext** context);

/**
 * @brief Destroys the given input context.
 *
 * This function releases all resources associated with the specified
 * input context. After calling this function, the input context should
 * not be used again.
 *
 * @param context A pointer to the input context to be destroyed.
 */
void sn_input_contextDestroy(snInputContext* context);

/**
 * @brief Sets the active input context.
 *
 * This function sets the specified input context as the active context.
 * The active context is used to process input events.
 *
 * @param context A pointer to the input context to be set as active.
 */
void sn_input_setActiveContext(snInputContext* context);
#endif  // SN_PAL_INPUT_H

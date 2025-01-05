/*
 * Aperture - A simple game engine in C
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

#ifndef APERTURE_PAL_INPUT_H
#define APERTURE_PAL_INPUT_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/math/math_vector.h"
// clang-format on

/**
 * @typedef apInputActionId
 * @brief A type definition for input action identifiers.
 *
 * This type is used to represent unique identifiers for input actions
 * within the application. It is defined as an unsigned 8-bit integer.
 */
typedef apUInt8 apInputActionId;

/**
 * @enum apInputActionType
 * @brief Enumeration for different types of input actions.
 *
 * This enumeration defines the types of input actions that can be
 * recognized by the system. It includes:
 * - AP_IN_ACTION_TYPE_NONE: No action.
 * - AP_IN_ACTION_TYPE_BUTTON: Button press action.
 * - AP_IN_ACTION_TYPE_AXIS: Axis movement action.
 */
typedef enum {
    AP_IN_ACTION_TYPE_NONE = 0,
    AP_IN_ACTION_TYPE_BUTTON,
    AP_IN_ACTION_TYPE_AXIS
} apInputActionType;

// NOLINTBEGIN(misc-confusable-identifiers)
/**
 * @enum apInputSourceButton
 * @brief Enumeration for input source buttons.
 *
 * This enumeration defines constants for various input source buttons,
 * including keyboard keys and mouse buttons.
 */
typedef enum {
    AP_IN_KEY_UNKNOWN = 0,

    // Keyboard keys
    // ----------------

    // Escape key
    AP_IN_KEY_ESCAPE,

    // -- Backtick key
    AP_IN_KEY_GRAVE,

    // -- Number keys
    AP_IN_KEY_0,
    AP_IN_KEY_1,
    AP_IN_KEY_2,
    AP_IN_KEY_3,
    AP_IN_KEY_4,
    AP_IN_KEY_5,
    AP_IN_KEY_6,
    AP_IN_KEY_7,
    AP_IN_KEY_8,
    AP_IN_KEY_9,

    // -- Right side symbol keys
    AP_IN_KEY_PLUS,
    AP_IN_KEY_MINUS,
    AP_IN_KEY_LEFTBRACKET,
    AP_IN_KEY_RIGHTBRACKET,
    AP_IN_KEY_BACKSLASH,
    AP_IN_KEY_SEMICOLON,
    AP_IN_KEY_APOSTROPHE,
    AP_IN_KEY_COMMA,
    AP_IN_KEY_PERIOD,
    AP_IN_KEY_SLASH,

    // -- right side modifier keys
    AP_IN_KEY_BACKSPACE,
    AP_IN_KEY_ENTER,
    AP_IN_KEY_RSHIFT,
    AP_IN_KEY_RCTRL,
    AP_IN_KEY_RMETA,  // windows key normally
    AP_IN_KEY_RALT,

    // -- the space key
    AP_IN_KEY_SPACE,

    // -- Function keys
    AP_IN_KEY_F1,
    AP_IN_KEY_F2,
    AP_IN_KEY_F3,
    AP_IN_KEY_F4,
    AP_IN_KEY_F5,
    AP_IN_KEY_F6,
    AP_IN_KEY_F7,
    AP_IN_KEY_F8,
    AP_IN_KEY_F9,
    AP_IN_KEY_F10,
    AP_IN_KEY_F11,
    AP_IN_KEY_F12,

    // -- Left side modifier keys
    AP_IN_KEY_TAB,
    AP_IN_KEY_CAPSLOCK,
    AP_IN_KEY_LSHIFT,
    AP_IN_KEY_LCTRL,
    AP_IN_KEY_LMETA,  // windows key normally
    AP_IN_KEY_LALT,

    // -- Alphabet keys
    AP_IN_KEY_A,
    AP_IN_KEY_B,
    AP_IN_KEY_C,
    AP_IN_KEY_D,
    AP_IN_KEY_E,
    AP_IN_KEY_F,
    AP_IN_KEY_G,
    AP_IN_KEY_H,
    AP_IN_KEY_I,
    AP_IN_KEY_J,
    AP_IN_KEY_K,
    AP_IN_KEY_L,
    AP_IN_KEY_M,
    AP_IN_KEY_N,
    AP_IN_KEY_O,
    AP_IN_KEY_P,
    AP_IN_KEY_Q,
    AP_IN_KEY_R,
    AP_IN_KEY_S,
    AP_IN_KEY_T,
    AP_IN_KEY_U,
    AP_IN_KEY_V,
    AP_IN_KEY_W,
    AP_IN_KEY_X,
    AP_IN_KEY_Y,
    AP_IN_KEY_Z,

    // Mouse buttons
    // ----------------
    AP_IN_MOUSE_BUTTON_LEFT,
    AP_IN_MOUSE_BUTTON_MIDDLE,
    AP_IN_MOUSE_BUTTON_RIGHT,
    AP_IN_MOUSE_BUTTON_M1,
    AP_IN_MOUSE_BUTTON_M2,
} apInputSourceButton;
// NOLINTEND(misc-confusable-identifiers)

/**
 * @enum apInputSourceAxis
 * @brief Enumeration of input source axes.
 *
 * This enumeration defines various input source axes that can be used
 * in the application. Currently, it includes mouse position and mouse
 * wheel axes. Future implementations may include other devices such as
 * gamepads and joysticks.
 */
typedef enum {
    AP_IN_AXIS_UNKNOWN = 0,

    // Mouse axes
    AP_IN_AXIS_MOUSE_POSITION,
    AP_IN_AXIS_MOUSE_WHEEL,

    // FIXME: Other devices include gamepads, joysticks, etc.
    // FIXME: implement this when the time comes
} apInputSourceAxis;

/**
 * @union apInputActionTrigger
 * @brief Represents an input action trigger, an abstraction which can be either
 * a button or an axis.
 *
 * The specific type of input source can be determined by the context in which
 * this union is used.
 */
typedef union {
    apInputSourceButton button;
    apInputSourceAxis axis;
} apInputActionTrigger;

/**
 * @brief an input context represents a set of input bindings and actions
 * associated with them. Everything input-wise happens within an input context.
 * So they must be created and set as active before any input can be processed.
 * see: ap_input_contextNew
 * see: ap_input contextDestroy
 * see: ap_input_setActiveContext
 */
typedef struct apInputContext apInputContext;

/**
 * @struct apInputBindActionParams
 * @brief Structure to hold parameters for binding an input action.
 *
 * This structure contains the necessary parameters to bind an input action,
 * including the action ID, type, triggers, number of triggers, and the context
 * to be bound to.
 * see: ap_input_bindAction
 */
typedef struct {
    apInputActionId action_id;              // action ID
    apInputActionType action_type;          // action type
    apInputActionTrigger* action_triggers;  // action triggers
    apUInt32 num_action_triggers;           // number of action triggers
    apInputContext* context;  // input context to bind the action to
} apInputBindActionParams;

/**
 * @union apInputActionState
 * @brief Represents the state of an input action.
 *
 * This union can represent different types of input actions, such as button
 * presses or axis movements.
 *
 * @var apInputActionState::button_pressed
 * Indicates whether a button is pressed.
 *
 * @var apInputActionState::axis_position
 * Represents the position of an axis (e.g., joystick or mouse).
 * Note: Mouse support is not implemented at the time of writing.
 *
 * @var apInputActionState::axis_value
 * Represents the value of an axis (e.g., joystick or analog stick).
 */
typedef union {
    apBool button_pressed;

    // FIXME: implement this when the time comes
    // FIXME: at the time of writing, mouse support is not implemented
    apVector2u axis_position;
    apVector2f axis_value;
} apInputActionState;

/**
 * @brief Initializes the input system.
 *
 * This function initializes the input system using the provided memory
 * allocator.
 *
 * @param allocator A pointer to the memory allocator to be used for input
 * system allocations.
 * @return Returns an apError code indicating the success or failure of the
 * initialization.
 */
apError ap_input_init(apMemoryAllocator* allocator);

/**
 * @brief Checks if the input system was initialized.
 *
 * This function returns a boolean value indicating whether the input system
 * has been successfully initialized.
 *
 * @return apBool True if the input system was initialized, false otherwise.
 */
apBool ap_input_wasInit(void);

/**
 * @brief Shuts down the input system.
 *
 * This function is responsible for performing any necessary cleanup
 * and shutdown procedures for the input system. It should be called
 * when the input system is no longer needed, typically during the
 * application's shutdown process.
 */
void ap_input_shutDown(void);

/**
 * @brief Binds an action to an input.
 *
 * This function binds a specified action to one or more input triggers.
 *
 * @param params A pointer to a structure containing the parameters for the
 * action binding. This structure should be of type `apInputBindActionParams`.
 *
 * @return Returns an `apError` code indicating the success or failure of the
 * binding operation.
 */
apError ap_input_bindAction(apInputBindActionParams* params);

/**
 * @brief Retrieves the state of a specified input action.
 *
 * @param context Pointer to the input context.
 * @param action The ID of the input action to query.
 * @param state Pointer to a variable where the state of the input action will
 * be stored.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_input_getActionState(apInputContext* context, apInputActionId action,
                                apInputActionState* state);
/**
 * @brief Creates a new input context.
 *
 * This function allocates and initializes a new input context.
 *
 * @param[out] context A pointer to a pointer that will receive the newly
 * created input context.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_input_contextNew(apInputContext** context);

/**
 * @brief Destroys the given input context.
 *
 * This function releases all resources associated with the specified
 * input context. After calling this function, the input context should
 * not be used again.
 *
 * @param context A pointer to the input context to be destroyed.
 */
void ap_input_contextDestroy(apInputContext* context);

/**
 * @brief Sets the active input context.
 *
 * This function sets the specified input context as the active context.
 * The active context is used to process input events.
 *
 * @param context A pointer to the input context to be set as active.
 */
void ap_input_setActiveContext(apInputContext* context);
#endif  // APERTURE_PAL_INPUT_H

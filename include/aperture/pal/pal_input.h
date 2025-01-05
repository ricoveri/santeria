// FIXME: doc me

#ifndef APERTURE_PAL_INPUT_H
#define APERTURE_PAL_INPUT_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/math/math_vector.h"
// clang-format on

// FIXME: doc me
// FIXME: move me to limits.h
#define AP_IN_ACTION_ID_NOOP 0U   //
#define AP_IN_ACTION_ID_MIN 15U   //
#define AP_IN_ACTION_ID_MAX 255U  //

typedef apUInt8 apInputActionId;

typedef enum {
    AP_IN_ACTION_TYPE_NONE = 0,
    AP_IN_ACTION_TYPE_BUTTON,
    AP_IN_ACTION_TYPE_AXIS
} apInputActionType;

typedef enum {
    AP_IN_KEY_UNKNOWN = 0,

    // Keyboard keys
    AP_IN_KEY_ESCAPE,
    AP_IN_KEY_X,

    // Mouse buttons
    AP_IN_MOUSE_BUTTON_LEFT = 0,
    AP_IN_MOUSE_BUTTON_MIDDLE,
    AP_IN_MOUSE_BUTTON_RIGHT,
    AP_IN_MOUSE_BUTTON_X1,
    AP_IN_MOUSE_BUTTON_X2,
} apInputSourceButton;

typedef enum {
    AP_IN_AXIS_UNKNOWN = 0,

    // Mouse axes
    AP_IN_AXIS_MOUSE_POSITION,
    AP_IN_AXIS_MOUSE_WHEEL,

    // FIXME: Other devices include gamepads, joysticks, etc.
    // FIXME: implement this when the time comes
} apInputSourceAxis;

typedef union {
    apInputSourceButton button;
    apInputSourceAxis axis;
} apInputActionTrigger;

typedef struct apInputContext apInputContext;

typedef struct {
    apInputActionId id;
    apInputActionType type;
    apInputActionTrigger* triggers;
    apUInt32 num_triggers;
    apInputContext* context;
} apInputBindActionParams;

typedef union {
    apBool button_pressed;

    // FIXME: implement this when the time comes
    // FIXME: at the time of writing, mouse support is not implemented
    apVector2u axis_position;
    apVector2f axis_value;
} apInputActionState;
apError ap_input_init(apMemoryAllocator* allocator);
apBool ap_input_wasInit(void);
void ap_input_shutDown(void);
apError ap_input_bindAction(apInputBindActionParams* params);
apError ap_input_getActionState(apInputContext* context, apInputActionId action,
                                apInputActionState* status);
apError ap_input_contextNew(apInputContext** context);
void ap_input_contextDestroy(apInputContext* context);
void ap_input_setActiveContext(apInputContext* context);
// apBool ap_input_isActionPressed(apInputActionId action);
#endif  // APERTURE_PAL_INPUT_H

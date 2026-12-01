# PAL: input

Action-based keyboard input. The game binds numeric **action ids** to physical keys inside an **input context**, and polls the action state each frame. Mouse and gamepad types exist in the headers but are not implemented.

Header: `santeria/pal/pal_input.h` · Source: `src/pal/pal_input.c`

Depends on: [PAL core](README.md) (must be initialized; the input module registers itself as the PAL input-event callback), [Memory](../Memory.md), `math_vector.h` (`snVector2u`, `snVector2f`).

## Concepts

```mermaid
flowchart LR
    SDL[SDL key event] --> P[sn_pal_pollEvents]
    P --> CB[input callback]
    CB --> B[context->bindings scancode]
    B --> A[context->action_map action_id]
    A --> S[state.button_pressed]
    G[game: sn_input_getActionState] --> S
```

1. `sn_input_init` hooks the module into `sn_pal_pollEvents` via `sn_pal_setInputEventsCallback`.
2. The game creates a context (`sn_input_contextNew`), binds actions to it (`sn_input_bindAction`) and makes it active (`sn_input_setActiveContext`).
3. Every key down/up SDL event reaches the callback, which looks up the key's action in the **active** context and updates that action's state.
4. The game reads `sn_input_getActionState`.

Only one context is active at a time; contexts let you swap whole binding sets (menu vs gameplay). Contexts are independent: states are per context.

State is **level-based**: `button_pressed` is `true` between key-down and key-up (OS key repeat re-sends key-down, harmless). There is no "just pressed" edge detection and no event queue: a press and release between two reads is lost.

## Implementation

```c
typedef struct snInputContext {
    snInputBinding bindings[SN_ACTION_INPUT_BINDING_MAX];          // 512; indexed by SDL scancode
    snInputActionMapRecord *action_map[SN_IN_ACTION_ID_MAX + 1];   // 256; indexed by action id
} snInputContext;

typedef struct { snInputActionId action_id; union { SDL_Scancode key_scancode; } SDL_input_event_source; } snInputBinding;
typedef struct { snInputActionType type; snInputActionState state; } snInputActionMapRecord;
```

- Module globals: active context, allocator (from `sn_input_init`), init flag. The whole context (~4 KB+) and each action record are heap allocated from that allocator.
- The key → action lookup is a direct array index by SDL scancode, so the callback is O(1) and allocation-free.
- `SN_IN_ACTION_ID_NOOP` (0) in `bindings[]` means "unbound".
- **Action id range:** valid ids are `SN_IN_ACTION_ID_MIN + 1` … `SN_IN_ACTION_ID_MAX - 1`, i.e. **16 … 254** (`<= 15` and `255` are rejected). Ids 1–15 are reserved.
- **One action per key:** a key already bound to another action is rejected. One action may have several triggers (keys).
- `snInputSourceButton` → SDL scancode mapping is a fixed table in `sn_input_translateActionTriggerToSDLInputEvent`. Notable mappings: `SN_IN_KEY_PLUS`/`SN_IN_KEY_MINUS` map to the **keypad** `+`/`-`; `SN_IN_KEY_ENTER` → `SDL_SCANCODE_RETURN`; `*_META` → left/right GUI key. Mouse buttons are in the enum but have no mapping yet, so binding them fails with "unknown trigger". Axis triggers (`SN_IN_AXIS_*`) likewise fail.
- Thread safety: none. Call from the thread that polls events.

### Known limitations

- `sn_input_bindAction` with several triggers is not atomic: if trigger *n* fails (unknown or already bound), the first *n-1* bindings stay in `bindings[]` without an action record, and the action id remains unbound.
- `sn_input_contextDestroy` frees records using the allocator given to `sn_input_init`, so call it **before** `sn_input_shutDown`. It does not clear the active-context pointer; do not leave a destroyed context active.
- `sn_input_contextDestroy` and `sn_input_getActionState` do not assert their `context` argument.
- If key events arrive with no active context: asserts in debug builds; in release it logs an error and ignores the event.
- Mouse (`SN_IN_AXIS_MOUSE_*`, `SN_IN_MOUSE_BUTTON_*`), gamepad/joystick and `snInputActionState.axis_*` are declared but marked `FIXME`: not implemented.

## API reference

### Types

```c
typedef snUInt8 snInputActionId;

typedef enum {
    SN_IN_ACTION_TYPE_NONE = 0,
    SN_IN_ACTION_TYPE_BUTTON,
    SN_IN_ACTION_TYPE_AXIS,       // not implemented
} snInputActionType;

typedef enum { SN_IN_AXIS_UNKNOWN = 0, SN_IN_AXIS_MOUSE_POSITION, SN_IN_AXIS_MOUSE_WHEEL } snInputSourceAxis;  // unimplemented

typedef union { snInputSourceButton button; snInputSourceAxis axis; } snInputActionTrigger;

typedef struct snInputContext snInputContext;     // opaque

typedef struct {
    snInputActionId action_id;
    snInputActionType action_type;
    snInputActionTrigger *action_triggers;   // array
    snUInt32 num_action_triggers;
    snInputContext *context;                 // context that owns the binding
} snInputBindActionParams;

typedef union {
    snBool button_pressed;
    snVector2u axis_position;                // unimplemented
    snVector2f axis_value;                   // unimplemented
} snInputActionState;
```

`snInputSourceButton` values (all keyboard keys have a mapping):

| Group | Values |
|-------|--------|
| Misc | `SN_IN_KEY_UNKNOWN` (0), `ESCAPE`, `GRAVE`, `SPACE`, `TAB`, `CAPSLOCK`, `BACKSPACE`, `ENTER` |
| Digits | `SN_IN_KEY_0` … `SN_IN_KEY_9` |
| Letters | `SN_IN_KEY_A` … `SN_IN_KEY_Z` |
| Function | `SN_IN_KEY_F1` … `SN_IN_KEY_F12` |
| Symbols | `PLUS` (keypad), `MINUS` (keypad), `LEFTBRACKET`, `RIGHTBRACKET`, `BACKSLASH`, `SEMICOLON`, `APOSTROPHE`, `COMMA`, `PERIOD`, `SLASH` |
| Modifiers | `LSHIFT`, `RSHIFT`, `LCTRL`, `RCTRL`, `LALT`, `RALT`, `LMETA`, `RMETA` |
| Mouse (unmapped) | `SN_IN_MOUSE_BUTTON_LEFT`, `MIDDLE`, `RIGHT`, `M1`, `M2` |

(Cursor/arrow keys are not in the enum.)

### Functions

```c
snError sn_input_init(snMemoryAllocator *allocator);
snBool  sn_input_wasInit(void);
void    sn_input_shutDown(void);
```
`init` asserts the allocator and that PAL is initialized, stores the allocator and installs the callback. Always returns `SN_OK`. `shutDown` clears the allocator and flag.

```c
snError sn_input_contextNew(snInputContext **context);
void    sn_input_contextDestroy(snInputContext *context);
void    sn_input_setActiveContext(snInputContext *context);
```
`contextNew` allocates a zeroed context (returns the allocator's error on failure). `setActiveContext` asserts a non-NULL context.

```c
snError sn_input_bindAction(snInputBindActionParams *params);
```
Registers the action and its key bindings. Error `SN_ERR_IN_BIND_ACTION` for: id out of range, id already bound, unknown/unsupported trigger, key already bound. Allocation failure of the record returns the allocator's error.

```c
snError sn_input_getActionState(snInputContext *context, snInputActionId action, snInputActionState *state);
```
Copies the state. Error `SN_ERR_IN_GET_ACTION_STATUS` if the action id was never bound in that context.

## Usage

From `examples/ex_pal_input.c`:

```c
#define ACTION_QUIT 20   // must be in 16..254

sn_input_init(alloc);
snInputContext *ctx;
sn_input_contextNew(&ctx);

snInputActionTrigger triggers[] = {{.button = SN_IN_KEY_ESCAPE}};
sn_input_bindAction(&(snInputBindActionParams){
    .action_id = ACTION_QUIT,
    .action_type = SN_IN_ACTION_TYPE_BUTTON,
    .action_triggers = triggers,
    .num_action_triggers = 1,
    .context = ctx,
});
sn_input_setActiveContext(ctx);

/* each frame, after sn_pal_pollEvents: */
snInputActionState st;
if (sn_input_getActionState(ctx, ACTION_QUIT, &st) == SN_OK && st.button_pressed) { /* ... */ }

sn_input_contextDestroy(ctx);
sn_input_shutDown();
```

Limit macros live in [`limits.h`](../Core.md#limits-limitsh): `SN_ACTION_INPUT_BINDING_MAX`, `SN_IN_ACTION_ID_*`.

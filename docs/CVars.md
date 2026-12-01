# Configuration variables (CVars)

Typed, named engine settings. Values come from three sources, applied in this order: **registered defaults → TOML config file → direct `sn_cvar_set*` calls**. Command-line parsing currently only recognises the help flag and the config-file path.

| Header | Source | Role |
|--------|--------|------|
| `santeria/cvar/cvar_core.h` | `src/cvar/cvar_core.c` | Registry, typed get/set, flags |
| `santeria/cvar/cvar_args.h` | `src/cvar/cvar_args.c`, `src/cvar/parse_args.h` | Command-line parsing |
| `santeria/cvar/cvar_configfile.h` | `src/cvar/cvar_configfile.c`, `src/cvar/toml.{c,h}` | TOML loader |
| – | `src/cvar/cvar_defaults.c` | Built-in cvars (`sn_cvar_setDefaults`) |

`parse_args.h` (erik nyquist's `parse_args`) and `toml.{c,h}` (tomlc99) are vendored third-party code; do not restyle them.

## Concepts

- A cvar has a **name** (≤ 64 chars), a **type** (int, float, string, bool), a **value**, an **info** string and **flags**.
- Cvars must be **registered** before they can be read or written. Setting an unknown name fails with `SN_ERR_CVAR_NOT_FOUND`; it never creates one.
- A cvar's type is fixed at registration. Typed accessors of the wrong type fail with `SN_ERR_CVAR_INTEGRITY` ("incompatible type").
- `SN_CVAR_READONLY` blocks every `sn_cvar_set*` call (`SN_ERR_CVAR_INTEGRITY`, "cvar is read-only"). The value given at registration stays. There is no setter bypass.
- `SN_CVAR_ARCHIVE` is defined but nothing reads it: cvars are never written back to a file.

### Initialization flow (`sn_cvar_init`)

```mermaid
flowchart TD
    A[sn_cvar_init] --> B{parse_cmd_line?}
    B -- yes --> C[sn_cvar_parseArgs]
    C -- error/help --> X[return SN_ERR_CVAR_HELP_REQUESTED or error]
    B -- no --> D
    C -- ok --> D[create hash map: SN_CVAR_MAP_SIZE]
    D --> E{setup_defaults?}
    E -- yes --> F[sn_cvar_setDefaults]
    E -- no --> G
    F --> G{config file given?}
    G -- yes --> H[sn_cvar_setFromConfigFile]
    G -- no --> I[warn: no configuration file]
    H -- failure --> J[warn, continue]
    H --> K[SN_OK]
    I --> K
    J --> K
```

A missing or unreadable config file is **not fatal**: it is logged as a warning and init still returns `SN_OK`.

## Implementation

### Storage

State is global to the module:

```c
static snMemoryAllocator *g_cvar_malloc;   // set from params->mem_allocator
static snHashMap         *g_cvar_map;      // name -> apConfigVariable*, SN_CVAR_MAP_SIZE (128) buckets
static snBool             g_cvar_init;
```

Each cvar is one heap block:

```c
typedef struct apConfigVariable {
    char name[SN_CVAR_MAX_NAME_LEN];       // 64
    apConfigVariableValue value;           // union { i64 i; f64 f; char s[64]; bool b; }
    snConfigVariableType type;
    snConfigVariableString info;           // char[64]
    snUInt32 flags;
} apConfigVariable;
```

The [hash map](Collections.md#hash-map) stores pointers to these blocks; `sn_cvar_shutDown` iterates it, frees every block, then destroys the map. Updating a value mutates the block in place (the map is not touched).

### Limits and truncation

- Strings are limited to `SN_CVAR_MAX_STR_SIZE` (64) **including** the NUL. `sn_cvar_set*String` rejects values of length ≥ 64 (`SN_ERR_CVAR_INTEGRITY`, "string too long"). `sn_cvar_register` does not check: it `strncpy`s up to 64 bytes, so a 64+ character name, info or string value is stored **without a NUL terminator**.
- At most `SN_CVAR_MAP_SIZE` cvars are intended; the map does not grow, extra cvars just lengthen chains.
- Registering a name twice is not guarded: the hash map's upsert comparison gap (see [Collections](Collections.md)) can leave the first block shadowing the second.

### Thread safety

None. Initialize, register and shut down from one thread, before workers start; get/set are unsynchronized.

### Logging

Register logs `INFO` "cvar: <name>: registered cvar". Debug builds also log init limits and every set.

## API reference

### Macros

| Macro | Value / effect |
|-------|----------------|
| `SN_CVAR_NONE` | `0x00` |
| `SN_CVAR_READONLY` | `0x01` |
| `SN_CVAR_ARCHIVE` | `0x02` (reserved, unused) |
| `SN_CVAR_REG_INT(name, info, value, flags)` | Register an int cvar |
| `SN_CVAR_REG_FLT(name, info, value, flags)` | Register a float cvar |
| `SN_CVAR_REG_STR(name, info, value, flags)` | Register a string cvar |
| `SN_CVAR_REG_BOOL(name, info, value, flags)` | Register a bool cvar |

Each `SN_CVAR_REG_*` expands to `sn_cvar_register(&(snConfigVariableRegisterParams){...})` and evaluates to its `snError`.

### Types

```c
typedef snInt64   snConfigVariableInt;
typedef snFloat64 snConfigVariableFloat;
typedef char      snConfigVariableString[SN_CVAR_MAX_STR_SIZE];

typedef enum snConfigVariableType {
    SN_CVAR_TYPE_NONE = 0,   // returned for unknown cvars; never register with it
    SN_CVAR_TYPE_INT,
    SN_CVAR_TYPE_FLOAT,
    SN_CVAR_TYPE_STRING,
    SN_CVAR_TYPE_BOOL,
} snConfigVariableType;

typedef struct snConfigInitParams {
    snMemoryAllocator *mem_allocator;  // required
    char **argv;                       // used only if parse_cmd_line
    int argc;                          // must be > 0 if parse_cmd_line
    snBool parse_cmd_line;
    snBool setup_defaults;             // register built-in cvars
} snConfigInitParams;

typedef struct snConfigVariableRegisterParams {
    const char *name;
    const char *info;                  // must be non-NULL
    snConfigVariableType type;
    snUInt32 flags;
    union { snConfigVariableInt i; snConfigVariableFloat f; char *s; snBool b; } value;
} snConfigVariableRegisterParams;

typedef struct snConfigOptions {       // cvar_args.h
    char *config_file;                 // points into argv, not copied
    snBool help;
} snConfigOptions;
```

(The forward declaration `apCVar` in `prereqs.h` is a legacy name and has no definition.)

### Lifecycle

```c
snError sn_cvar_init(snConfigInitParams *params);
```
Runs the flow above. Errors: any `sn_cvar_parseArgs` error (`SN_ERR_CVAR_PARSE_ARGS`), `SN_ERR_CVAR_HELP_REQUESTED` if the help flag was set or parsing failed, or the hash map creation error (`SN_ERR_CL_HMAP_NEW`). Asserts `params`, `mem_allocator`, and `argc > 0`/`argv != NULL` when parsing. Calling it twice without `sn_cvar_shutDown` overwrites the globals and leaks the first map.

```c
void sn_cvar_shutDown(void);
```
Frees all cvars and the map, resets the module. Safe to call when not initialized.

### Registration and queries

```c
snError sn_cvar_register(snConfigVariableRegisterParams *params);
```
Allocates and stores a cvar. Asserts `params`, `params->name` and that init ran. Errors: `SN_ERR_CVAR_INIT` (allocation failure) or the hash map error (`SN_ERR_CL_HMAP_INSERT`).

```c
snBool sn_cvar_exists(const char *name);
snConfigVariableType sn_cvar_getType(const char *name);   // SN_CVAR_TYPE_NONE if unknown
```

### Setters

```c
snError sn_cvar_setInt(const char *name, snConfigVariableInt value);
snError sn_cvar_setFloat(const char *name, snConfigVariableFloat value);
snError sn_cvar_setString(const char *name, const char *value);
snError sn_cvar_setBool(const char *name, snBool value);
```
| Error | Cause |
|-------|-------|
| `SN_ERR_CVAR_NOT_FOUND` | Not registered |
| `SN_ERR_CVAR_INTEGRITY` | Read-only, wrong type, or string ≥ 64 chars |

### Getters

```c
snError sn_cvar_getInt(const char *name, snConfigVariableInt *value);
snError sn_cvar_getFloat(const char *name, snConfigVariableFloat *value);
snError sn_cvar_getString(const char *name, snConfigVariableString value);  // caller buffer, 64 bytes
snError sn_cvar_getBool(const char *name, snBool *value);
```
Errors: `SN_ERR_CVAR_NOT_FOUND`, `SN_ERR_CVAR_INTEGRITY` (wrong type). All getters assert init.

### Defaults

```c
void sn_cvar_setDefaults(void);
```
Registers the built-in cvars. Currently one:

| Name | Type | Flags | Value |
|------|------|-------|-------|
| `core.version` | string | `SN_CVAR_READONLY` | `"<major>.<minor>.<patch>-<git hash>"` from `config.h` |

The string is built with `sprintf` into a 64-byte buffer (about 46 characters with a 40-character git hash). `sn_cvar_init` calls this when `setup_defaults` is true.

### Command-line parsing

```c
snError sn_cvar_parseArgs(int argc, char **argv, snConfigOptions *options);
```
Resets `options`, then parses with `parse_arguments`:

| Option | Meaning |
|--------|---------|
| `-h`, `--help` | Sets `options->help` |
| `-c <path>`, `--config <path>` | Sets `options->config_file` (pointer into `argv`) |

On a parse failure it clears `config_file`, sets `help = true` and returns `SN_ERR_CVAR_PARSE_ARGS` with the parser's message, so the caller prints help. Note: `parse_args` writes flags as `int` while `help` is an `snBool`; this works only because of struct padding after `help`.

### Config file

```c
snError sn_cvar_setFromConfigFile(const char *config_file);
```
Reads a TOML file with `fopen`/`toml_parse_file` and applies the keys of the `[config]` table:

```toml
[config]
test_bool = true
test_int = 42
```

For each key: the cvar must exist (else skipped with a warning), and the TOML value must match the cvar's registered type, then it goes through the normal `sn_cvar_set*` path (so read-only rules apply). Failures on individual keys are logged at `WARN` and the remaining keys are still processed; the function still returns `SN_OK`. Key lookup is flat: dotted names like `core.version` must be written as quoted keys.

Whole-file failures return `SN_ERR_CVAR_CONFIG_FILE`: cannot open, TOML syntax error, or no `[config]` table. Fixtures in `test/files/` cover each case (`config_ideal`, `config_invalid_cvar`, `config_invalid_table`, `config_invalid_toml`, `config_non_registered`).

## Usage

```c
sn_cvar_init(&(snConfigInitParams){
    .mem_allocator = alloc,
    .argc = argc, .argv = argv,
    .parse_cmd_line = true,
    .setup_defaults = true,
});

SN_CVAR_REG_INT("r.width", "Window width", 1280, SN_CVAR_NONE);

snConfigVariableInt w;
sn_cvar_getInt("r.width", &w);
sn_cvar_setInt("r.width", 1920);

sn_cvar_shutDown();
```

Run the engine with `santeria -c config.toml`.

## Tests

`test/t_cvar_core.c`, `test/t_cvar_args.c`, `test/t_cvar_configfile.c`.

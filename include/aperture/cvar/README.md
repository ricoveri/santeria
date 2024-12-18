# Configuration Management (Config)

## Overview

The `cvar.h` module provides a system for managing engine configuration through variables.

## Key Responsibilities

### 1. Managing CVars (Configuration Variables)

- **Purpose**: CVars are key-value pairs that define runtime configurations.
- **Data Types**: Supported types include:
  - **String**
  - **Boolean**
  - **Float (64-bit)**
  - **Integer (64-bit)**
- **Registration**: CVars must be registered before they can be accessed.
- **Flags**: CVars can include flags upon creation, such as marking them as read-only.

### 2. Command-Line Argument Parsing

- **Functionality**: Processes command-line arguments (`argc` and `argv`) and parses them appropriately.

### 3. Configuration via TOML Files

- **Integration**: CVars can be initialized and updated using a TOML configuration file.
- **Behavior**: When a TOML file is provided:
  - The module reads the `[config]` table within the file.
  - It applies values to any registered CVars defined in the configuration file.

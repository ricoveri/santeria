# PAL (Platform Abstraction Layer)

## Introduction

PAL is an API designed to offer a layer of abstraction to other components of the engine that need to access I/O resources on the platform where the engine operates.

## Responsibilities

- Provide graphics context (to be used by the renderer)
- Facilitate low-level input device access
- Manage memory allocation
- Multithreading abstraction via workers

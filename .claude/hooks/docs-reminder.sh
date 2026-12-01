#!/usr/bin/env bash
# PostToolUse hook (Edit|Write|MultiEdit): after a source or public header
# changes, remind the agent to update the matching page under docs/.
# Reads the hook JSON on stdin; prints hook JSON with additionalContext, or
# nothing when the file is not covered by the docs.

f=$(jq -r '.tool_input.file_path // .tool_response.filePath // empty') || exit 0
[ -n "$f" ] || exit 0

root="${CLAUDE_PROJECT_DIR:-$(git rev-parse --show-toplevel 2>/dev/null)}"
rel="${f#"$root"/}"

case "$rel" in
    src/*|include/santeria/*) ;;
    *) exit 0 ;;
esac

# generated or vendored files: nothing to document
case "$rel" in
    include/santeria/config.h|src/gl/vk/shaders/vk_shader_*.h) exit 0 ;;
    src/cvar/toml.c|src/cvar/toml.h|src/cvar/parse_args.h) exit 0 ;;
esac

case "$rel" in
    */collection/*)                 page="docs/Collections.md" ;;
    */cvar/*)                       page="docs/CVars.md" ;;
    */memory/*)                     page="docs/Memory.md" ;;
    */math/*)                       page="docs/Math.md" ;;
    src/pal/pal_gfx.*|src/pal/pal_vulkan.*|*/pal/pal_gfx.h) page="docs/pal/gfx.md" ;;
    */pal/pal_input.*)              page="docs/pal/input.md" ;;
    */pal/pal_thread.*)             page="docs/pal/thread.md" ;;
    */pal/pal_job.*)                page="docs/pal/job.md" ;;
    */pal/pal_cpu.*|*/pal/pal_time.*) page="docs/pal/cpu-time.md" ;;
    */pal/*)                        page="docs/pal/README.md" ;;
    src/gl/vk/vk_core.*|src/gl/vk/vk_layers.*|src/gl/vk/vk_extensions.*|src/gl/vk/vk_debug.*|src/gl/vk/vk_window_surface.*)
                                    page="docs/gl/vulkan/instance.md" ;;
    src/gl/vk/vk_devices.*)         page="docs/gl/vulkan/devices.md" ;;
    src/gl/vk/vk_swapchain.*)       page="docs/gl/vulkan/swapchain.md" ;;
    src/gl/vk/vk_pipeline.*|src/gl/vk/vk_shader.*|src/gl/vk/shaders/*)
                                    page="docs/gl/vulkan/pipeline.md" ;;
    src/gl/vk/vk_command.*|src/gl/vk/vk_draw.*) page="docs/gl/vulkan/draw.md" ;;
    */gl/*)                         page="docs/gl/README.md" ;;
    src/frontend.c|*/frontend.h|src/sys/*) page="docs/Frontend.md" ;;
    src/error.c|src/log.c|src/file.c|*/error.h|*/log.h|*/file.h|*/types.h|*/limits.h|*/prereqs.h)
                                    page="docs/Core.md" ;;
    *)                              page="docs/README.md (module map)" ;;
esac

msg="Docs reminder: you changed ${rel}. If its public API, behavior, limits or internals changed, update ${page} in the same change (module map: docs/README.md). Skip only if the edit does not alter documented behavior."

jq -n --arg m "$msg" '{hookSpecificOutput: {hookEventName: "PostToolUse", additionalContext: $m}}'

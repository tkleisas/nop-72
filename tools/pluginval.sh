#!/usr/bin/env bash
# Validate the built VST3 with pluginval. Set PLUGINVAL to the binary path if
# it is not on PATH.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
plugin="$root/build-vst3/plugin/NOP72_artefacts/RelWithDebInfo/VST3/NOP-72.vst3"
pluginval="${PLUGINVAL:-pluginval}"

if [[ ! -d "$plugin" ]]; then
    echo "missing VST3 bundle: $plugin" >&2
    echo "run: cmake -S . -B build-vst3 -DNOP_BUILD_VST3=ON && cmake --build build-vst3 -j" >&2
    exit 1
fi

if ! command -v "$pluginval" >/dev/null 2>&1; then
    echo "pluginval not found; set PLUGINVAL=/path/to/pluginval" >&2
    exit 1
fi

run=( "$pluginval" --validate "$plugin" --strictness-level 5 "$@" )
if [[ -z "${DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
    exec xvfb-run -a "${run[@]}"
fi
exec "${run[@]}"

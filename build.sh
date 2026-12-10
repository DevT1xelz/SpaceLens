#!/usr/bin/env bash
set -euo pipefail

command -v cargo >/dev/null 2>&1 || { printf '%s\n' "Rust is missing. Install rustup from https://rustup.rs."; exit 1; }
command -v cmake >/dev/null 2>&1 || { printf '%s\n' "CMake is missing."; exit 1; }

if [[ -n "${CMAKE_PREFIX_PATH:-}" ]]; then
    cmake -S . -B build "-DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}" -DCMAKE_BUILD_TYPE=Release
else
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
fi

cmake --build build --parallel
printf '\nBuild complete: build/bin/SpaceLens\n'

#!/usr/bin/env bash

# install-vcpkg-slow.sh
# Reduce vcpkg download pressure to mitigate NAT gateway egress IP bottlenecks.

invoke_vcpkg_slow() {
    local delay_seconds="${1:-15}"
    local project_root
    project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

    if ! [[ "$delay_seconds" =~ ^[0-9]+$ ]]; then
        echo "DelaySeconds must be a non-negative integer, got: $delay_seconds" >&2
        return 2
    fi

    local cache_dir="${VCPKG_CACHE_DIR:-$HOME/.cache/vcpkg/binary-cache}"
    mkdir -p "$cache_dir"

    export VCPKG_MAX_CONCURRENCY="1"
    export VCPKG_BINARY_SOURCES="clear;files,${cache_dir},readwrite"

    echo "=== Starting cmake --preset linux with low concurrency ==="
    echo "Project Root: $project_root"
    echo "Binary Cache: $cache_dir"
    echo "Max Concurrency: 1"

    if ! command -v cmake >/dev/null 2>&1; then
        echo "cmake command not found. Please ensure cmake is installed and in PATH." >&2
        return 127
    fi

    # Run CMake preset from project root so vcpkg manifest mode resolves correctly.
    (
        cd "$project_root" || exit 1
        cmake --preset linux
    )
    local exit_code=$?

    if [[ $exit_code -eq 0 ]]; then
        echo "Installation completed successfully."
    else
        echo "Installation failed or partially completed. Check logs above."
    fi

    sleep "$delay_seconds"
    return "$exit_code"
}

# Execute function
invoke_vcpkg_slow "$@"
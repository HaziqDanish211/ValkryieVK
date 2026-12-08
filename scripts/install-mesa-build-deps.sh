#!/usr/bin/env bash
set -euo pipefail

if [[ ! -r /etc/os-release ]]; then
    echo "Cannot identify the host operating system." >&2
    exit 1
fi

. /etc/os-release
if [[ "${ID:-}" != "ubuntu" || "${VERSION_ID:-}" != "24.04" ]]; then
    echo "This dependency installer currently supports Ubuntu 24.04 only." >&2
    exit 1
fi

packages=(
    bison
    build-essential
    clang-18
    curl
    flex
    glslang-tools
    libclang-18-dev
    libclang-cpp18-dev
    libdrm-dev
    libelf-dev
    libexpat1-dev
    libllvmspirvlib-18-dev
    libvulkan-dev
    libzstd-dev
    llvm-18-dev
    ninja-build
    pkg-config
    python3
    python3-mako
    python3-pip
    python3-ply
    python3-venv
    python3-yaml
    spirv-headers
    spirv-tools
    unzip
    vulkan-tools
    zlib1g-dev
)

if [[ "$(id -u)" -eq 0 ]]; then
    apt-get update
    DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends "${packages[@]}"
else
    if ! command -v sudo >/dev/null 2>&1; then
        echo "sudo is required to install system build dependencies." >&2
        exit 1
    fi
    sudo -A apt-get update
    sudo -A env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends "${packages[@]}"
fi

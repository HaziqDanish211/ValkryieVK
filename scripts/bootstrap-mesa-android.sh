#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tools_dir="$repo_root/.tools"
python_venv="$tools_dir/venv"
ndk_version="30.0.16248370"
ndk_archive="$tools_dir/android-ndk-r30-linux.zip"
ndk_dir="$tools_dir/android-ndk-r30"
ndk_url="https://dl.google.com/android/repository/android-ndk-r30-linux.zip"
ndk_sha1="5107f898313790e449e87eee2183d9a20602dee9"

if [[ "$(uname -s)" != "Linux" || "$(uname -m)" != "x86_64" ]]; then
    echo "The pinned Android NDK bootstrap currently supports Linux x86_64 only." >&2
    exit 1
fi

mkdir -p "$tools_dir"

if [[ ! -x "$python_venv/bin/python" ]]; then
    python3 -m venv "$python_venv"
fi
"$python_venv/bin/python" -m pip install --disable-pip-version-check --no-input \
    "meson==1.5.0" "ninja==1.11.1.1"

if [[ ! -x "$ndk_dir/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android35-clang" ]]; then
    if [[ ! -f "$ndk_archive" ]]; then
        curl --fail --location --retry 3 "$ndk_url" --output "$ndk_archive"
    fi
    printf '%s  %s\n' "$ndk_sha1" "$ndk_archive" | sha1sum --check -
    unzip -q "$ndk_archive" -d "$tools_dir"
fi

if [[ ! -x "$ndk_dir/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android35-clang" ]]; then
    echo "Android NDK $ndk_version did not install at the expected path." >&2
    exit 1
fi

"$python_venv/bin/meson" --version | grep -Fx '1.5.0'
"$python_venv/bin/ninja" --version | grep -E '^1\.11\.1([.]|$)'
"$ndk_dir/toolchains/llvm/prebuilt/linux-x86_64/bin/clang" --version | head -1
printf 'Android NDK %s ready at %s\n' "$ndk_version" "$ndk_dir"

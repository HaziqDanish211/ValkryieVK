#!/usr/bin/env bash
# Build "malisx2 0.7.1 + Valhall fix": bmdhacks/malisx2 tag v0.7.1 with
# NeeKinG-bot's commit 65a6e6c (AFBC format_list/v10+ mips,
# VK_EXT_astc_decode_mode, VK_EXT_graphics_pipeline_library fast-link)
# cherry-picked on top, for Android arm64 with this repo's NDK r30.
#
# malisx2 (MIT) is not Mesa. It compiles Mesa sources from
# bmdhacks/armsx2-turnip at the commit its meson.build pins; those sources
# are used unmodified (their AGENTS.md restricts src/panfrost changes).
#
# Usage: scripts/build-malisx2-valhall.sh [WORKDIR]
#   WORKDIR (default .work/malisx2-build) holds toolchains, sources and build;
#   put it on a large disk. Output: WORKDIR/libvulkan_malisx2.so (stripped).
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mkdir -p "${1:-$repo_root/.work/malisx2-build}" && cd "${1:-$repo_root/.work/malisx2-build}" && pwd)"
ndk="$repo_root/.tools/android-ndk-r30"
base_tag=v0.7.1
base_commit=11f03ca291aa19fe2c26e88abe80a50e3ba20859
fix_commit=65a6e6c6959aa2ad3aa2bbea59c636753eb85f91
mesa_commit=2b7d7b56958ec5d5eecf30ca49df443085645fd1

export RUSTUP_HOME="$work/rustup" CARGO_HOME="$work/cargo"
export PATH="$work/cargo/bin:$work/venv/bin:$PATH"
export LIBCLANG_PATH="${LIBCLANG_PATH:-/usr/lib/llvm-18/lib}"

# Toolchain: rustc + aarch64-linux-android std, bindgen 0.71.1, meson >= 1.7.
if ! command -v rustc >/dev/null || [[ "$(command -v rustc)" != "$work/cargo/bin/rustc" ]]; then
    curl -sSf https://sh.rustup.rs -o "$work/rustup.sh"
    sh "$work/rustup.sh" -y -q --no-modify-path --profile minimal --default-toolchain stable
fi
rustup target add aarch64-linux-android >/dev/null
[[ "$(bindgen --version 2>/dev/null)" == "bindgen 0.71.1" ]] ||
    cargo install -q --locked bindgen-cli --version 0.71.1
if [[ ! -x "$work/venv/bin/meson" ]]; then
    python3 -m venv "$work/venv"
    "$work/venv/bin/pip" -q install "meson>=1.7" mako pyyaml packaging
fi

# Sources: v0.7.1 + the Valhall fix commit.
src="$work/malisx2"
if [[ ! -d "$src/.git" ]]; then
    git clone -q --filter=blob:none https://github.com/NeeKinG-bot/malisx2 "$src"
    git -C "$src" remote add bmd https://github.com/bmdhacks/malisx2
fi
git -C "$src" fetch -q bmd --tags
git -C "$src" fetch -q origin
[[ "$(git -C "$src" rev-parse "$base_tag^{commit}")" == "$base_commit" ]] ||
    { echo "tag $base_tag is not $base_commit" >&2; exit 1; }
git -C "$src" checkout -q -B valkyrie-0.7.1-valhall "$base_commit"
git -C "$src" -c user.name=ValkyrieVK -c user.email=valkyrievk@invalid \
    cherry-pick -x "$fix_commit" >/dev/null

if [[ ! -d "$work/mesa/.git" ]]; then
    git init -q "$work/mesa"
    git -C "$work/mesa" fetch -q --depth 1 https://github.com/bmdhacks/armsx2-turnip.git "$mesa_commit"
    git -C "$work/mesa" checkout -q FETCH_HEAD
fi
[[ "$(git -C "$work/mesa" rev-parse HEAD)" == "$mesa_commit" ]] ||
    { echo "mesa/ is not at $mesa_commit" >&2; exit 1; }
ln -sfn "$work/mesa" "$src/mesa"

# Cross file: upstream's, with our NDK. NDK r30's cdefs.h needs
# __ANDROID_MIN_SDK_VERSION__, which bindgen's unversioned triple lacks.
cross="$work/android-aarch64-r30.ini"
sed -e "s|^ndk = .*|ndk = '$ndk'|" \
    -e "s|'-D__ANDROID_API__=' + api\]|'-D__ANDROID_API__=' + api, '-D__ANDROID_MIN_SDK_VERSION__=' + api]|" \
    "$src/cross/android-aarch64.ini" > "$cross"

meson setup --wipe "$work/build-android" "$src" --cross-file "$cross" --buildtype=release \
    > "$work/setup.log"
ninja -C "$work/build-android" > "$work/build.log"

out="$work/libvulkan_malisx2.so"
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" \
    -o "$out" "$work/build-android/src/libvulkan_malisx2.so"
echo "source: $(git -C "$src" log --oneline -1) on $base_tag; mesa $mesa_commit"
sha256sum "$out"

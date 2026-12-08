# Mesa Android build tools

This toolchain builds the clean Mesa 26.3.1 baseline for Android arm64/API 35.
It does not add G57 support to upstream PanVK and does not build or install a
phone system driver.

## Install

On Ubuntu 24.04 x86_64, run:

```sh
./scripts/install-mesa-build-deps.sh
./scripts/build-mesa-android-api35.sh
```

The first script installs host build dependencies with APT (`sudo -A` when
needed). The build script downloads the official Android NDK r30 archive,
checks its published SHA-1, and installs pinned Meson/Ninja Python packages
inside `.tools/`. It builds native shader/code-generation tools, then cross
compiles Mesa. Build directories and downloaded toolchains stay local and are
ignored by Git. Mesa wrap dependencies may be downloaded by Meson during the
first build.

To run setup without compiling, use:

```sh
./scripts/bootstrap-mesa-android.sh
```

Pinned versions are in [`build-versions.txt`](build-versions.txt). Review the NDK's `NOTICE` and `NOTICE.toolchain` files under
`.tools/android-ndk-r30/` before use. Toolchain binaries are deliberately not
committed or redistributed in this repository.

## Outputs and validation

- Host tools: `mesa/builds/valkyrie-host/`
- Android cross-build: `mesa/builds/valkyrie-android-api35/`
- Driver library: `mesa/builds/valkyrie-android-api35/src/panfrost/vulkan/libvulkan_panfrost.so`

Compilation proves only that the selected source/configuration builds. It does
not prove G57 device discovery, driver loading, rendering, `vkcube`, stability,
or Vulkan conformance. The host must also have enough free disk space for the
NDK and Mesa build outputs (allow at least 8 GB).

## Verified baseline build

On 2026-12-08, the scripts built Mesa 26.3.1 for Android API 35 using the
pinned NDK r30 and the host dependencies above. The output was ELF64 AArch64,
SHA-256
`42a3965829aa27475f79f25569d539ef66c02b3c8635514772e9d76b0322a08c`.
This is the unmodified upstream PanVK baseline; it does not add G57 support.

`vulkan-tools` (including `vkcube` and `vulkaninfo`) is installed for later
smoke testing. This workspace has no Mali device/render node, so no cube test
was run.

#!/usr/bin/env bash
set -eu

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SOURCE_DIR="$ROOT/mesa/mesa-26.3.1"
NDK_ROOT="${ANDROID_NDK_HOME:-}"
API="${ANDROID_API_LEVEL:-35}"
BUILD_DIR="${VALKYRIEVK_BUILD_DIR:-/tmp/valkyrievk-g57-android-api${API}}"
ARTIFACT_DIR="${VALKYRIEVK_ARTIFACT_DIR:-$ROOT/artifacts/g57-android-api${API}}"
HOST_TOOLS="${VALKYRIEVK_HOST_TOOLS:-$ROOT/mesa/build-headless}"

if [ -z "$NDK_ROOT" ] || [ ! -x "$NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android${API}-clang" ]; then
  echo "Set ANDROID_NDK_HOME to an installed Android NDK r30 (API ${API} compiler required)." >&2
  exit 1
fi
if ! command -v meson >/dev/null 2>&1 || ! command -v ninja >/dev/null 2>&1; then
  echo "Meson and Ninja are required in PATH." >&2
  exit 1
fi
if [ ! -x "$HOST_TOOLS/src/compiler/clc/mesa_clc" ] || [ ! -x "$HOST_TOOLS/src/panfrost/clc/panfrost_compile" ]; then
  echo "Mesa host tools are missing from $HOST_TOOLS; build mesa_clc and panfrost_compile first." >&2
  exit 1
fi

TOOLCHAIN="$NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64"
CROSS_FILE="${BUILD_DIR}.cross"
mkdir -p "$(dirname "$BUILD_DIR")"

cat >"$CROSS_FILE" <<EOF
[binaries]
c = '$TOOLCHAIN/bin/aarch64-linux-android${API}-clang'
cpp = '$TOOLCHAIN/bin/aarch64-linux-android${API}-clang++'
ar = '$TOOLCHAIN/bin/llvm-ar'
strip = '$TOOLCHAIN/bin/llvm-strip'
pkg-config = '/usr/bin/pkg-config'

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'

[properties]
needs_exe_wrapper = true
sys_root = '$TOOLCHAIN/sysroot'
EOF

export PATH="$HOST_TOOLS/src/compiler/clc:$HOST_TOOLS/src/panfrost/clc:$HOST_TOOLS/src/compiler/spirv:$PATH"
if [ -n "${LLVM_SPIRV_LIB_DIR:-}" ]; then
  export LD_LIBRARY_PATH="$LLVM_SPIRV_LIB_DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
MESON_OPTIONS=(
  -Dbuildtype=release \
  -Dplatforms=android \
  -Dandroid-stub=true \
  -Dgallium-drivers= \
  -Dvulkan-drivers=panfrost \
  -Dopengl=false \
  -Dglx=disabled \
  -Degl=disabled \
  -Dgles1=disabled \
  -Dgles2=disabled \
  -Dllvm=disabled \
  -Dzstd=disabled \
  -Dlibunwind=disabled \
  -Dvalgrind=disabled \
  -Dallow-fallback-for=libdrm \
  -Dlibdrm:intel=disabled \
  -Dlibdrm:radeon=disabled \
  -Dlibdrm:amdgpu=disabled \
  -Dlibdrm:nouveau=disabled \
  -Dlibdrm:vmwgfx=disabled \
  -Dlibdrm:freedreno=disabled \
  -Dlibdrm:vc4=disabled \
  -Dlibdrm:etnaviv=disabled \
  -Dlibdrm:valgrind=disabled \
  -Dlibdrm:tests=false \
  -Dmesa-clc=system \
  -Dprecomp-compiler=system \
  -Dpanfrost-kbase=true
)

if [ -f "$BUILD_DIR/meson-private/coredata.dat" ] && [ ! -f "$BUILD_DIR/.valkyrievk-cross-configured" ]; then
  meson setup --wipe --cross-file "$CROSS_FILE" "$BUILD_DIR" "$SOURCE_DIR" "${MESON_OPTIONS[@]}"
elif [ -f "$BUILD_DIR/meson-private/coredata.dat" ]; then
  meson setup --reconfigure --cross-file "$CROSS_FILE" "$BUILD_DIR" "$SOURCE_DIR" "${MESON_OPTIONS[@]}"
else
  meson setup --cross-file "$CROSS_FILE" "$BUILD_DIR" "$SOURCE_DIR" "${MESON_OPTIONS[@]}"
fi
touch "$BUILD_DIR/.valkyrievk-cross-configured"

ninja -C "$BUILD_DIR" -j "${BUILD_JOBS:-2}"

ICD="$BUILD_DIR/src/panfrost/vulkan/libvulkan_panfrost.so"
ICD_JSON="$BUILD_DIR/src/panfrost/vulkan/panfrost_icd.aarch64.json"
LIBDRM="$(find "$BUILD_DIR/subprojects" -type f -name libdrm.so -print -quit)"
if [ ! -f "$ICD" ] || [ ! -f "$ICD_JSON" ]; then
  echo "Expected Vulkan ICD outputs were not produced." >&2
  exit 1
fi
if [ -z "$LIBDRM" ] || [ ! -f "$LIBDRM" ]; then
  echo "Expected Android libdrm runtime was not produced." >&2
  exit 1
fi
if ! readelf -Ws "$ICD" | awk '$5 == "GLOBAL" && $7 != "UND" && $8 == "vk_icdGetInstanceProcAddr" { found = 1 } END { exit !found }'; then
  echo "Android ICD does not export vk_icdGetInstanceProcAddr for the Termux loader." >&2
  exit 1
fi

# Guard against shipping an ICD whose KBase discovery was compiled out.
if ! grep -aqF '/dev/mali%u' "$ICD"; then
  echo "Android ICD has no /dev/mali discovery code; check HAVE_PAN_KMOD_KBASE." >&2
  exit 1
fi

mkdir -p "$ARTIFACT_DIR"
cp "$ICD" "$ICD_JSON" "$ROOT/scripts/g57-vulkan-enumerate.c" "$ARTIFACT_DIR/"
cp "$LIBDRM" "$ARTIFACT_DIR/libdrm.so"
cp "$TOOLCHAIN/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$ARTIFACT_DIR/"
cp "$TOOLCHAIN/NOTICE" "$ARTIFACT_DIR/ANDROID-NDK-LLVM-NOTICE"
cp "$SOURCE_DIR/licenses/MIT" "$SOURCE_DIR/licenses/GPL-2.0-only" \
  "$SOURCE_DIR/licenses/exceptions/Linux-Syscall-Note" "$ARTIFACT_DIR/"
python3 - "$ARTIFACT_DIR/panfrost_icd.termux.json" "$ICD_JSON" <<'PY'
import json
import sys

output_path, source_path = sys.argv[1:]
with open(source_path, encoding="utf-8") as source:
    manifest = json.load(source)
manifest["ICD"]["library_path"] = "libvulkan_panfrost.so"
with open(output_path, "w", encoding="utf-8") as output:
    json.dump(manifest, output, indent=2)
    output.write("\n")
PY
{
  printf 'source_revision=%s\n' "$(git -C "$ROOT" rev-parse HEAD)"
  printf 'mesa_source=mesa-26.3.1 with ValkyrieVK KBase JM integration\n'
  printf 'android_api=%s\n' "$API"
  printf 'kbase_backend=true\n'
  printf 'termux_icd_entrypoint_export=vk_icdGetInstanceProcAddr\n'
  printf 'android_symbol_map_sha256='
  sha256sum "$SOURCE_DIR/src/vulkan/vulkan-android.sym"
  printf 'android_symbols_file_sha256='
  sha256sum "$SOURCE_DIR/src/vulkan/vulkan-icd-android-symbols.txt"
  printf 'ndk_revision=%s\n' "$(sed -n 's/^Pkg.Revision = //p' "$NDK_ROOT/source.properties")"
  printf 'ndk_archive_sha1=5107f898313790e449e87eee2183d9a20602dee9\n'
  printf 'meson_version=%s\n' "$(meson --version)"
  printf 'ninja_version=%s\n' "$(ninja --version)"
  printf 'elf='
  file "$ARTIFACT_DIR/libvulkan_panfrost.so"
  printf 'sha256='
  sha256sum "$ARTIFACT_DIR/libvulkan_panfrost.so"
  printf 'libcxx_sha256='
  sha256sum "$ARTIFACT_DIR/libc++_shared.so"
  printf 'libdrm_sha256='
  sha256sum "$ARTIFACT_DIR/libdrm.so"
  printf 'termux_manifest=panfrost_icd.termux.json (relative library path)\n'
} >"$ARTIFACT_DIR/build-info.txt"

cat >"$ARTIFACT_DIR/meta.json" <<'EOF'
{
  "name": "ValkyrieVK PanVK G57",
  "driverVersion": "Mesa 26.3.1 KBase experimental",
  "vendor": "ARM",
  "libraryName": "libvulkan_panfrost.so"
}
EOF

python3 - "$ARTIFACT_DIR" "$ROOT/artifacts/ValkyrieVK-G57-PanVK-Android-driver.zip" <<'PY'
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile

artifact_dir, zip_path = map(Path, sys.argv[1:])
package_files = (
    "meta.json",
    "libvulkan_panfrost.so",
    "libdrm.so",
    "libc++_shared.so",
    "NOTICES.txt",
    "MIT",
    "GPL-2.0-only",
    "Linux-Syscall-Note",
    "ANDROID-NDK-LLVM-NOTICE",
)
with ZipFile(zip_path, "w", compression=ZIP_DEFLATED, compresslevel=6) as archive:
    for name in package_files:
        path = artifact_dir / name
        if not path.is_file():
            raise SystemExit(f"Missing driver package file: {path}")
        archive.write(path, arcname=name)
print(f"Importable-format driver ZIP written to {zip_path}")
PY
{
  printf 'driver_zip_package_format=meta.json with libraryName\n'
  printf 'driver_zip_sha256='
  sha256sum "$ROOT/artifacts/ValkyrieVK-G57-PanVK-Android-driver.zip"
} >>"$ARTIFACT_DIR/build-info.txt"

echo "Experimental artifact, Termux manifest, and driver ZIP written to $ARTIFACT_DIR and $ROOT/artifacts"

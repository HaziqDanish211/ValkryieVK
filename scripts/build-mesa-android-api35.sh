#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# --tree baseline (default): unmodified mesa-26.3.1, as recorded in Phase 1.
# --tree valkyrie: .work/mesa-valkyrie from scripts/prepare-valkyrie-tree.sh,
#                  with libdrm linked statically so the ICD does not need a
#                  libdrm.so that Android does not guarantee to provide.
tree="baseline"
if [[ "${1:-}" == "--tree" ]]; then
    tree="${2:?--tree needs baseline or valkyrie}"
fi
extra_android_options=()
case "$tree" in
    baseline)
        source_dir="$repo_root/mesa/mesa-26.3.1"
        android_build="$repo_root/mesa/builds/valkyrie-android-api35"
        ;;
    valkyrie)
        source_dir="$repo_root/.work/mesa-valkyrie"
        android_build="$repo_root/mesa/builds/valkyrie-android-api35-patched"
        extra_android_options=(-Dlibdrm:default_library=static)
        ;;
    *) echo "Unknown tree: $tree (use baseline or valkyrie)" >&2; exit 1 ;;
esac
tools_dir="$repo_root/.tools"
python_venv="$tools_dir/venv"
ndk_dir="$tools_dir/android-ndk-r30"
host_build="$repo_root/mesa/builds/valkyrie-host"
cross_file="$tools_dir/android-aarch64-api35.ini"
ndk_bin="$ndk_dir/toolchains/llvm/prebuilt/linux-x86_64/bin"
sysroot="$ndk_dir/toolchains/llvm/prebuilt/linux-x86_64/sysroot"
host_tools_path="$host_build/src/compiler/clc:$host_build/src/compiler/spirv:$host_build/src/panfrost/clc"

if [[ ! -f "$source_dir/meson.build" ]]; then
    echo "Mesa source is missing: $source_dir" >&2
    exit 1
fi

"$repo_root/scripts/bootstrap-mesa-android.sh"

meson="$python_venv/bin/meson"
ninja="$python_venv/bin/ninja"
export PATH="$host_tools_path:$python_venv/bin:$PATH"

if [[ ! -f "$host_build/build.ninja" ]]; then
    "$meson" setup "$host_build" "$source_dir" \
        --prefix="$tools_dir/host-install" \
        --buildtype=release \
        -Dvulkan-drivers=panfrost \
        -Dgallium-drivers=panfrost \
        -Dplatforms= \
        -Dopengl=false \
        -Dglx=disabled \
        -Degl=disabled \
        -Dgles1=disabled \
        -Dgles2=disabled \
        -Dllvm=enabled \
        -Dmesa-clc=enabled \
        -Dinstall-mesa-clc=true \
        -Dprecomp-compiler=enabled \
        -Dinstall-precomp-compiler=true
fi

"$ninja" -C "$host_build"

for tool in mesa_clc vtn_bindgen2 panfrost_compile; do
    if ! find "$host_build" -type f -name "$tool" -perm -u+x -print -quit | grep -q .; then
        echo "Required host code-generation tool was not built: $tool" >&2
        exit 1
    fi
done

cat > "$cross_file" <<EOF
[binaries]
ar = '$ndk_bin/llvm-ar'
c = '$ndk_bin/aarch64-linux-android35-clang'
cpp = ['$ndk_bin/aarch64-linux-android35-clang++', '-static-libstdc++']
c_ld = 'lld'
cpp_ld = 'lld'
strip = '$ndk_bin/llvm-strip'
pkg-config = '/usr/bin/pkg-config'

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'

[properties]
needs_exe_wrapper = true
sys_root = '$sysroot'
bindgen_clang_arguments = ['-target', 'aarch64-linux-android', '--sysroot', '$sysroot']
pkg_config_libdir = ['$sysroot/usr/lib/aarch64-linux-android/pkgconfig']
EOF

if [[ ! -f "$android_build/build.ninja" ]]; then
    "$meson" setup "$android_build" "$source_dir" \
        --cross-file "$cross_file" \
        --buildtype=release \
        -Dplatforms=android \
        -Dandroid-stub=true \
        -Dgallium-drivers= \
        -Dvulkan-drivers=panfrost \
        -Dallow-fallback-for=libdrm \
        -Dmesa-clc=system \
        -Dprecomp-compiler=system \
        -Dopengl=false \
        -Dglx=disabled \
        -Degl=disabled \
        -Dgles1=disabled \
        -Dgles2=disabled \
        -Dgbm=disabled \
        -Dlibunwind=disabled \
        -Dzstd=disabled \
        -Dcpp_link_args=-static-libstdc++ \
        "${extra_android_options[@]}"
fi

"$ninja" -C "$android_build"

driver="$android_build/src/panfrost/vulkan/libvulkan_panfrost.so"
if [[ ! -s "$driver" ]]; then
    echo "Android Vulkan ICD was not produced: $driver" >&2
    exit 1
fi

"$ndk_bin/llvm-readelf" -h "$driver" | grep -E 'Class:|Machine:'
sha256sum "$driver"
"$ndk_bin/llvm-readelf" -d "$driver" | grep NEEDED
printf 'Android Mesa (%s tree) built: %s\n' "$tree" "$driver"

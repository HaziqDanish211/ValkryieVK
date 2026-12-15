#!/usr/bin/env bash
# Build and unit-test the ValkyrieVK G1 kbase probe.
#   host:    tools/kbase-g1-probe/build/host/test_gpuprops (run immediately)
#   android: tools/kbase-g1-probe/build/android-arm64/kbase-g1-probe (NDK r30, API 35)
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
src="$repo_root/tools/kbase-g1-probe"
out="$src/build"
ndk_bin="$repo_root/.tools/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin"
cflags=(-std=c11 -O2 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes)

mkdir -p "$out/host" "$out/android-arm64"

host_cc="${HOST_CC:-cc}"
"$host_cc" "${cflags[@]}" -fsanitize=address,undefined -I"$src" \
    "$src/gpuprops.c" "$src/test_gpuprops.c" -o "$out/host/test_gpuprops"
"$out/host/test_gpuprops"

"$host_cc" "${cflags[@]}" -I"$src" "$src/gpuprops.c" "$src/kbase_g1_probe.c" \
    -o "$out/host/kbase-g1-probe"
"$host_cc" "${cflags[@]}" -U_FORTIFY_SOURCE -shared -fPIC -I"$src" "$src/fake_kbase.c" \
    -o "$out/host/fake_kbase.so" -ldl

# Run the host probe against the fake kbase node: each mode must give the
# expected verdict and check results.
fake_run() {
    local mode="$1" want_rc="$2"; shift 2
    local log="$out/host/fake-$mode.txt" rc=0
    FAKE_KBASE_MODE="$mode" LD_PRELOAD="$out/host/fake_kbase.so" \
        "$out/host/kbase-g1-probe" --device /fake/mali0 --heap /fake/dma_heap --all "$@" > "$log" 2>&1 || rc=$?
    if [[ "$rc" != "$want_rc" ]]; then
        echo "fake kbase mode $mode: exit $rc, expected $want_rc" >&2
        cat "$log" >&2
        exit 1
    fi
    echo "fake kbase mode $mode: exit $rc as expected ($(tail -1 "$log"))"
}
fake_run g57 0
grep -q '^\[PASS\] G3-02' "$out/host/fake-g57.txt"
grep -q '^\[PASS\] G1-16' "$out/host/fake-g57.txt"
for id in G2-01 G2-02 G3-03 G3-04 G3-05 G1-17 G1-18; do
    grep -q "^\[PASS\] $id" "$out/host/fake-g57.txt"
done
grep -q '^\[INFO\] G1-19 .*extres optional' "$out/host/fake-g57.txt"
fake_run csf 1
grep -q 'CSF VERSION_CHECK 1.22' "$out/host/fake-csf.txt"
fake_run noprops 1
grep -q '^\[FAIL\] G1-02' "$out/host/fake-noprops.txt"
fake_run badorder 1
grep -q '^\[FAIL\] G3-02' "$out/host/fake-badorder.txt"

android_cc="$ndk_bin/aarch64-linux-android35-clang"
if [[ ! -x "$android_cc" ]]; then
    echo "NDK clang missing: $android_cc (run scripts/bootstrap-mesa-android.sh)" >&2
    exit 1
fi
"$android_cc" "${cflags[@]}" -fPIE -pie -I"$src" \
    "$src/gpuprops.c" "$src/kbase_g1_probe.c" -o "$out/android-arm64/kbase-g1-probe"
"$ndk_bin/llvm-strip" "$out/android-arm64/kbase-g1-probe"

file "$out/android-arm64/kbase-g1-probe" 2>/dev/null || true
sha256sum "$out/android-arm64/kbase-g1-probe"

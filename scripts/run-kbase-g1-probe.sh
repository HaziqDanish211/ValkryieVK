#!/usr/bin/env bash
# Push the G1 kbase probe to a device over (Tailscale) ADB, run it from
# /data/local/tmp and store the output under logs/g1/<UTC>/.
# Usage: scripts/run-kbase-g1-probe.sh [-s serial] [probe args, e.g. --events]
# The probe only touches /data/local/tmp; it does not replace any driver.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
bin="$repo_root/tools/kbase-g1-probe/build/android-arm64/kbase-g1-probe"
adb=(adb)
if [[ "${1:-}" == "-s" ]]; then
    adb+=(-s "${2:?-s needs a serial}")
    shift 2
fi
[[ -x "$bin" ]] || { echo "Build first: scripts/build-kbase-g1-probe.sh" >&2; exit 1; }
command -v adb >/dev/null || { echo "adb not found in PATH" >&2; exit 1; }

stamp="$(date -u +%Y%m%dT%H%M%SZ)"
dest="$repo_root/logs/g1/kbase-probe-$stamp"
mkdir -p "$dest"

"${adb[@]}" get-state >/dev/null
"${adb[@]}" push "$bin" /data/local/tmp/kbase-g1-probe >/dev/null
"${adb[@]}" shell chmod 755 /data/local/tmp/kbase-g1-probe
{
    echo "host_sha256=$(sha256sum "$bin" | cut -d' ' -f1)"
    echo "args=$*"
    for p in ro.product.model ro.soc.model ro.build.fingerprint ro.hardware.vulkan; do
        echo "$p=$("${adb[@]}" shell getprop "$p" | tr -d '\r')"
    done
    echo "kernel=$("${adb[@]}" shell uname -r | tr -d '\r')"
    echo "mali_nodes=$("${adb[@]}" shell 'ls -lZ /dev/mali* 2>&1' | tr -d '\r' | tr '\n' ';')"
} > "$dest/device.txt"

set +e
"${adb[@]}" shell /data/local/tmp/kbase-g1-probe "$@" > "$dest/probe.txt" 2>&1
rc=$?
set -e
tr -d '\r' < "$dest/probe.txt" > "$dest/probe.tmp" && mv "$dest/probe.tmp" "$dest/probe.txt"
echo "exit_code=$rc" >> "$dest/device.txt"
"${adb[@]}" logcat -d -t 400 > "$dest/logcat-tail.txt" 2>&1 || true
(cd "$dest" && sha256sum device.txt probe.txt > SHA256SUMS)

cat "$dest/probe.txt"
echo "Saved: $dest (exit $rc)"
exit "$rc"

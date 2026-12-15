#!/usr/bin/env bash
# Collect read-only Phase 4 evidence from an Android device over (Tailscale) ADB.
#
#   scripts/phase4_collect.sh <label> [serial]
#
# Writes logs/phase4/<label>-<UTC timestamp>/. Never installs, deletes or
# changes anything on the device.
set -euo pipefail

label="${1:?usage: phase4_collect.sh <label> [serial]}"
serial="${2:-${ANDROID_SERIAL:-100.104.68.4:34903}}"
adb_bin="${ADB:-$HOME/Downloads/ValkyrieVK-tools/platform-tools/adb}"
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$repo_root/logs/phase4/${label}-$(date -u +%Y%m%dT%H%M%SZ)"
mkdir -p "$out"

adb() { "$adb_bin" -s "$serial" "$@"; }

"$adb_bin" devices -l | tee "$out/adb-devices.txt"
if ! grep -q "^${serial}[[:space:]]\+device" "$out/adb-devices.txt"; then
  echo "error: $serial is not in 'device' state" >&2
  exit 1
fi

{
  for p in ro.product.model ro.product.device ro.build.fingerprint \
           ro.build.version.release ro.build.version.sdk ro.board.platform \
           ro.soc.model ro.hardware.vulkan ro.hardware.egl ro.debuggable; do
    echo "$p=$(adb shell getprop "$p" | tr -d '\r')"
  done
  echo "kernel=$(adb shell uname -r | tr -d '\r')"
  echo "system_vulkan=$(adb shell readlink -f /vendor/lib64/hw/vulkan.mali.so | tr -d '\r')"
  echo "system_vulkan_sha256=$(adb shell sha256sum /vendor/lib64/hw/vulkan.mali.so | awk '{print $1}')"
} > "$out/device-facts.txt"

pkgs=(dev.nxnative.android.peanuts dev.nxnative.peanutmali.m9b4.test dev.nxnative.android.mali
      dev.eden.eden_emulator.nightly org.vita3kplus.emulator)
for p in "${pkgs[@]}"; do
  echo "== $p"
  adb shell dumpsys package "$p" | grep -E -m3 'versionName|versionCode|lastUpdateTime' || echo "not installed"
done > "$out/packages.txt"

primary=/sdcard/Download/logs/peanutsnatice-peanutsnativemali
fallback=/sdcard/Download/logs/peanutsnative-peanutsnativemali
mkdir -p "$out/peanuts-report"
for d in "$primary" "$fallback"; do
  if [ -n "$(adb shell "ls -A $d 2>/dev/null" | tr -d '\r')" ]; then
    adb pull "$d/." "$out/peanuts-report/$(basename "$d")" || true
  else
    echo "$d: missing or empty" >> "$out/peanuts-report/README.txt"
  fi
done

for p in dev.nxnative.android.peanuts dev.nxnative.peanutmali.m9b4.test dev.nxnative.android.mali; do
  base=/sdcard/Android/data/$p/files
  mkdir -p "$out/$p"
  adb pull "$base/logs/." "$out/$p/logs" >/dev/null 2>&1 || true
  adb pull "$base/reports/." "$out/$p/reports" >/dev/null 2>&1 || true
  for f in ctl.txt env.txt; do
    adb pull "$base/$f" "$out/$p/" >/dev/null 2>&1 || true
  done
  adb shell "ls $base/readiness-*.txt 2>/dev/null" | tr -d '\r' | while read -r f; do
    [ -n "$f" ] && adb pull "$f" "$out/$p/" >/dev/null 2>&1 || true
  done
done

adb logcat -d > "$out/logcat.txt"

if ! find "$out" -type f \( -name '*.txt' -o -name '*.log' -o -name '*.csv' \) \
     ! -name logcat.txt ! -name adb-devices.txt ! -name device-facts.txt \
     ! -name packages.txt ! -name README.txt | grep -q .; then
  adb exec-out screencap -p > "$out/peanuts_screen.png"
fi

(cd "$out" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
echo "$out"

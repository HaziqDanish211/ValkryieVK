#!/usr/bin/env bash
set -eu

OUT_DIR="${1:-g57-device-$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT_DIR"

if ! command -v adb >/dev/null 2>&1; then
  echo "adb is required but was not found in PATH" >&2
  exit 1
fi

if ! adb get-state >/dev/null 2>&1; then
  echo "No ADB device is available. Use 'adb devices' and enable USB debugging." >&2
  exit 1
fi

adb shell getprop ro.product.manufacturer >"$OUT_DIR/product_manufacturer.txt"
adb shell getprop ro.product.model >"$OUT_DIR/product_model.txt"
adb shell getprop ro.product.device >"$OUT_DIR/product_device.txt"
adb shell getprop ro.build.fingerprint >"$OUT_DIR/build_fingerprint.txt"
adb shell getprop ro.build.version.release >"$OUT_DIR/android_release.txt"
adb shell getprop ro.build.version.sdk >"$OUT_DIR/android_api.txt"
adb shell uname -a >"$OUT_DIR/kernel.txt"
adb shell 'for f in /sys/class/misc/mali*/uevent /sys/class/misc/mali*/device/uevent /sys/bus/platform/drivers/mali*/uevent; do [ -f "$f" ] && cat "$f"; done' >"$OUT_DIR/mali_sysfs.txt"
adb shell 'ls -l /dev/mali* 2>/dev/null || true' >"$OUT_DIR/mali_nodes.txt"
adb shell 'dmesg 2>/dev/null | grep -i -E "mali|kbase" | tail -n 300 || true' >"$OUT_DIR/mali_dmesg.txt"
adb shell 'getprop | grep -i -E "mali|kbase|gpu|vulkan" || true' >"$OUT_DIR/gpu_properties.txt"
adb logcat -d -t 30000 >"$OUT_DIR/logcat.txt"

echo "Read-only G57 device inventory written to $OUT_DIR"

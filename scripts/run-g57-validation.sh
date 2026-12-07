#!/usr/bin/env bash
set -eu

ARTIFACT="${1:-}"
OUT_DIR="${2:-g57-validation-$(date -u +%Y%m%dT%H%M%SZ)}"

if ! command -v adb >/dev/null 2>&1; then
  echo "adb is required but was not found in PATH" >&2
  exit 1
fi

DEVICE_COUNT="$(adb devices | awk '$2 == "device" { count++ } END { print count + 0 }')"
if [ "$DEVICE_COUNT" -ne 1 ]; then
  echo "Expected exactly one authorized ADB device, found $DEVICE_COUNT." >&2
  adb devices >&2 || true
  exit 1
fi

mkdir -p "$OUT_DIR"
scripts/collect-g57-device-info.sh "$OUT_DIR/inventory"

git rev-parse HEAD >"$OUT_DIR/revision.txt"
git --no-pager status --porcelain=v1 >"$OUT_DIR/worktree.txt"

if [ -n "$ARTIFACT" ]; then
  if [ ! -f "$ARTIFACT" ]; then
    echo "Artifact not found: $ARTIFACT" >&2
    exit 1
  fi
  cp "$ARTIFACT" "$OUT_DIR/"
  sha256sum "$ARTIFACT" >"$OUT_DIR/artifact.sha256.txt"
  file "$ARTIFACT" >"$OUT_DIR/artifact.file.txt"
fi

adb shell 'getprop ro.hardware 2>/dev/null; getprop ro.board.platform 2>/dev/null' \
  >"$OUT_DIR/platform_properties.txt"
adb shell 'ls -l /dev/mali* 2>/dev/null || true' \
  >"$OUT_DIR/mali_nodes.txt"
adb shell 'dmesg 2>/dev/null | grep -i -E "mali|kbase" | tail -n 500 || true' \
  >"$OUT_DIR/mali_dmesg.txt"

if adb shell 'command -v vulkaninfo >/dev/null 2>&1'; then
  adb shell vulkaninfo -j >"$OUT_DIR/vulkaninfo.json" 2>"$OUT_DIR/vulkaninfo.stderr.txt" || \
    echo "vulkaninfo failed; inspect stderr and logcat" >"$OUT_DIR/vulkaninfo.failure.txt"
else
  echo "vulkaninfo was not found on the device." >"$OUT_DIR/vulkaninfo.unavailable.txt"
fi

adb logcat -d -t 50000 >"$OUT_DIR/logcat.txt"

cat >"$OUT_DIR/result-template.txt" <<EOF
session: $OUT_DIR
revision: $(git rev-parse HEAD)
artifact: ${ARTIFACT:-not-provided}
gate-4.2: blocked-or-pass
gate-4.3: not-run
gate-4.4: not-run
gate-4.5: not-run
gate-4.6: not-run
gate-4.7: not-run
classification:
primary-failure-category: unknown
reproduction-count: 0
EOF

echo "Phase 4 evidence session written to $OUT_DIR"

#!/usr/bin/env bash
# ValkyrieVK G1–G3 gate on Mesa 26.3.1.
#
#   1. kernel ABI gate: build kbase-g1-probe (host tests + fake kbase) and
#      run it with --all on the device (G1-01..16, G2-01..02, G3-01..05)
#   2. policy gate: every patch in patches/valkyrie/series passes
#      scripts/check-patch-policy.sh (human authorship for src/panfrost)
#   3. Mesa gate (--mesa): build .work/mesa-valkyrie for Android API 35 and
#      report whether the driver contains a kbase backend
#      (--prepare additionally recreates the tree from the series first)
#
# Usage: scripts/g1g3-gate.sh [-s serial] [--no-device] [--mesa] [--prepare]
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
serial="" device=1 mesa=0 prepare=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        -s) serial="${2:?}"; shift 2 ;;
        --no-device) device=0; shift ;;
        --mesa) mesa=1; shift ;;
        --prepare) mesa=1; prepare=1; shift ;;
        *) echo "unknown option: $1" >&2; exit 2 ;;
    esac
done

declare -A gate
echo "== 1. kernel ABI gate"
"$repo_root/scripts/build-kbase-g1-probe.sh"
if [[ $device -eq 1 ]]; then
    args=(); [[ -n "$serial" ]] && args=(-s "$serial")
    if "$repo_root/scripts/run-kbase-g1-probe.sh" "${args[@]}" --all | grep -E '^\[(PASS|FAIL|WARN)\]|^RESULT|^Saved'; then
        gate[kernel]=PASS
    else
        gate[kernel]=FAIL
    fi
else
    gate[kernel]=SKIPPED
fi

echo "== 2. policy gate"
series=()
while IFS= read -r name; do
    [[ -z "$name" || "$name" == \#* ]] && continue
    series+=("$repo_root/patches/valkyrie/$name")
done < "$repo_root/patches/valkyrie/series"
if "$repo_root/scripts/check-patch-policy.sh" "${series[@]}"; then gate[policy]=PASS; else gate[policy]=FAIL; fi

echo "== 3. Mesa 26.3.1 gate"
gate[mesa]=SKIPPED
gate[kbase_backend]=SKIPPED
if [[ $mesa -eq 1 ]]; then
    [[ $prepare -eq 1 ]] && "$repo_root/scripts/prepare-valkyrie-tree.sh"
    if "$repo_root/scripts/build-mesa-android-api35.sh" --tree valkyrie; then
        gate[mesa]=PASS
        so="$repo_root/mesa/builds/valkyrie-android-api35-patched/src/panfrost/vulkan/libvulkan_panfrost.so"
        sha256sum "$so"
        if grep -qa '/dev/mali' "$so"; then
            gate[kbase_backend]=PRESENT
        else
            gate[kbase_backend]=ABSENT
        fi
    else
        gate[mesa]=FAIL
    fi
fi

echo "== summary (Mesa 26.3.1)"
for k in kernel policy mesa kbase_backend; do printf '%-14s %s\n' "$k" "${gate[$k]}"; done
[[ "${gate[kernel]}" != FAIL && "${gate[policy]}" != FAIL && "${gate[mesa]}" != FAIL ]]

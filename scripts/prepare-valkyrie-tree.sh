#!/usr/bin/env bash
# Create the ValkyrieVK Mesa work tree: a copy of the clean mesa-26.3.1 source
# with patches/valkyrie/series applied in order.
#
# Strict: a patch that does not apply exactly (offset, fuzz or conflict) stops
# the script. The clean baseline in mesa/mesa-26.3.1 is never modified.
#
# Usage: scripts/prepare-valkyrie-tree.sh [work-tree-dir]
#   default work tree: .work/mesa-valkyrie (ignored by Git)
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
base="$repo_root/mesa/mesa-26.3.1"
series_dir="$repo_root/patches/valkyrie"
work="${1:-$repo_root/.work/mesa-valkyrie}"

[[ -f "$base/meson.build" ]] || { echo "Clean Mesa source missing: $base" >&2; exit 1; }
[[ -f "$series_dir/series" ]] || { echo "Missing $series_dir/series" >&2; exit 1; }

rm -rf "$work"
mkdir -p "$(dirname "$work")"
cp -a "$base" "$work"

git_q() { git -C "$work" -c user.name=ValkyrieVK -c user.email=valkyrievk@localhost "$@"; }
git_q init -q -b valkyrie
git_q add -A
git_q commit -q -m "mesa-26.3.1 (fec8830e9c94b1d67f3d8469467d5529fb2978cd)"

applied=0
while IFS= read -r name; do
    [[ -z "$name" || "$name" == \#* ]] && continue
    patch="$series_dir/$name"
    [[ -f "$patch" ]] || { echo "Missing patch: $patch" >&2; exit 1; }
    "$repo_root/scripts/check-patch-policy.sh" --mesa "$base" "$patch"
    if ! out="$(git -C "$work" apply --check -v "$patch" 2>&1)"; then
        echo "$out" >&2
        echo "PATCH-DRIFT: $name does not apply" >&2
        exit 1
    fi
    if grep -qiE 'offset|fuzz' <<<"$out"; then
        echo "$out" >&2
        echo "PATCH-DRIFT: $name applies only with offset/fuzz" >&2
        exit 1
    fi
    git -C "$work" apply "$patch"
    git_q add -A
    git_q commit -q -m "valkyrie: $name"
    printf 'APPLIED %s\n' "$name"
    applied=$((applied + 1))
done < "$series_dir/series"

printf 'ValkyrieVK tree ready: %s (%d patches, HEAD %s)\n' \
    "$work" "$applied" "$(git -C "$work" rev-parse --short HEAD)"

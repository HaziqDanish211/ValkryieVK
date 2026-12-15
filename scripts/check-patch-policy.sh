#!/usr/bin/env bash
# Enforce Mesa's AI policy on ValkyrieVK patches before they are applied.
#
# The restricted directories are read from the Mesa tree's own AGENTS.md
# ("Do not make changes to the following directories"), so the upstream
# file stays the single source of truth. A patch that touches one of them
# must:
#   - have a From: author header (git format-patch), and
#   - NOT carry "Generated-by: LLM" (AI-written code is not allowed there);
#     "Assisted-by: LLM" or no AI trailer is accepted.
# Patches outside restricted directories that were AI-written must carry
# "Generated-by: LLM" (AGENTS.md labelling rule); that is reported as a
# warning, because older patches predate this check.
#
# Usage: scripts/check-patch-policy.sh [--mesa DIR] PATCH...
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mesa="$repo_root/mesa/mesa-26.3.1"
if [[ "${1:-}" == "--mesa" ]]; then
    mesa="${2:?--mesa needs a directory}"
    shift 2
fi
agents="$mesa/AGENTS.md"
[[ -f "$agents" ]] || { echo "POLICY: $agents not found" >&2; exit 2; }
[[ $# -gt 0 ]] || { echo "usage: $0 [--mesa DIR] PATCH..." >&2; exit 2; }

mapfile -t restricted < <(sed -n 's/^\* \[`\([^`]*\)`\].*/\1/p' "$agents")
[[ ${#restricted[@]} -gt 0 ]] || { echo "POLICY: no restricted list parsed from $agents" >&2; exit 2; }
# The pinned Mesa 26.3.1 AGENTS.md lists both Panfrost paths; if either is
# missing the file was edited, and the gate must not run on a weakened list.
for required in src/panfrost src/gallium/drivers/panfrost; do
    printf '%s\n' "${restricted[@]}" | grep -qxF "$required" || {
        echo "POLICY: $agents no longer lists $required; restore the upstream file" \
             "(git checkout -- mesa/mesa-26.3.1/AGENTS.md)" >&2
        exit 2
    }
done

status=0
for patch in "$@"; do
    name="$(basename "$patch")"
    mapfile -t files < <(grep -E '^(\+\+\+|---) [ab]/' "$patch" | sed -E 's#^(\+\+\+|---) [ab]/##' | sort -u)
    hits=()
    for f in "${files[@]}"; do
        for d in "${restricted[@]}"; do
            [[ "$f" == "$d"/* ]] && hits+=("$f")
        done
    done
    generated=0
    grep -qE '^Generated-by: LLM' "$patch" && generated=1
    if [[ ${#hits[@]} -gt 0 ]]; then
        if [[ $generated -eq 1 ]]; then
            echo "POLICY-REJECT: $name is Generated-by: LLM and touches restricted paths:" >&2
            printf '  %s\n' "${hits[@]}" >&2
            echo "  Rule: $agents (restricted directory list); see docs/drivers/panfrost.rst 'AI policy'." >&2
            status=1
            continue
        fi
        if ! grep -qE '^From: .+' "$patch"; then
            echo "POLICY-REJECT: $name touches restricted paths but has no From: author header" >&2
            status=1
            continue
        fi
        echo "POLICY-OK: $name (human-authored, restricted paths: ${#hits[@]} files)"
    else
        [[ $generated -eq 1 ]] || echo "POLICY-WARN: $name has no Generated-by/Assisted-by trailer" >&2
        echo "POLICY-OK: $name (no restricted paths)"
    fi
done
exit "$status"

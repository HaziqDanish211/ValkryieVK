#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
releases_dir="$repo_root/releases"
mkdir -p "$releases_dir"

mkdir -p "$repo_root/scripts/meta/switch-peanuts" \
         "$repo_root/scripts/meta/winlator" \
         "$repo_root/scripts/meta/vita3k" \
         "$repo_root/scripts/meta/malisx2"

cat > "$repo_root/scripts/meta/switch-peanuts/meta.json" <<'META'
{
  "name": "ValkyrieVK Mali-G57 Switch/Peanuts",
  "description": "Nintendo Switch Emulator, Peanuts Native, Valhall Native and Peanuts Native Mali profile",
  "package": "ValkyrieVK-MaliG57-Switch-Peanuts",
  "driver": "libvulkan_panfrost.so",
  "profiles": ["switch-emulator", "peanuts-native", "peanuts-native-mali", "valhall-native"],
  "architecture": "arm64-v8a",
  "mesa": "26.x"
}
META

cat > "$repo_root/scripts/meta/winlator/meta.json" <<'META'
{
  "name": "ValkyrieVK Mali-G57 Winlator",
  "description": "Winlator and WinlatorMali profile",
  "package": "ValkyrieVK-MaliG57-Winlator",
  "driver": "libvulkan_panfrost.so",
  "profiles": ["winlator", "winlator-mali"],
  "architecture": "arm64-v8a",
  "mesa": "26.x"
}
META

cat > "$repo_root/scripts/meta/vita3k/meta.json" <<'META'
{
  "name": "ValkyrieVK Mali-G57 Vita3K",
  "description": "Vita3K and Vita3K-Plus profile",
  "package": "ValkyrieVK-MaliG57-Vita3K",
  "driver": "libvulkan_panfrost.so",
  "profiles": ["vita3k", "vita3k-plus"],
  "architecture": "arm64-v8a",
  "mesa": "26.x"
}
META

cat > "$repo_root/scripts/meta/malisx2/meta.json" <<'META'
{
  "name": "ValkyrieVK Mali-G57 MaliSX2",
  "description": "MaliSX2 and PCSX2 Android profile",
  "package": "ValkyrieVK-MaliG57-MaliSX2",
  "driver": "libvulkan_panfrost.so",
  "profiles": ["malisx2", "pcsx2-android"],
  "architecture": "arm64-v8a",
  "mesa": "26.x"
}
META

driver="${1:-$repo_root/mesa/builds/valkyrie-android-api35/src/panfrost/vulkan/libvulkan_panfrost.so}"
if [[ ! -s "$driver" ]]; then
    echo "Mesa Android Vulkan driver not found: $driver" >&2
    echo "Build Mesa first or pass the libvulkan_panfrost.so path as the first argument." >&2
    exit 1
fi

if ! command -v zip >/dev/null 2>&1; then
    echo "zip is required to create Adrenotools packages." >&2
    exit 1
fi

package_profile() {
    local meta="$1"
    local output="$2"
    local staging
    staging="$(mktemp -d)"
    trap 'rm -rf "$staging"' RETURN

    cp "$meta" "$staging/meta.json"
    cp "$driver" "$staging/libvulkan_panfrost.so"
    mkdir -p "$releases_dir"
    (cd "$staging" && zip -q -r "$releases_dir/$output" meta.json libvulkan_panfrost.so)
    printf 'Created %s\n' "$releases_dir/$output"
}

package_profile "$repo_root/scripts/meta/switch-peanuts/meta.json" "ValkyrieVK-MaliG57-Switch-Peanuts.zip"
package_profile "$repo_root/scripts/meta/winlator/meta.json" "ValkyrieVK-MaliG57-Winlator.zip"
package_profile "$repo_root/scripts/meta/vita3k/meta.json" "ValkyrieVK-MaliG57-Vita3K.zip"
package_profile "$repo_root/scripts/meta/malisx2/meta.json" "ValkyrieVK-MaliG57-MaliSX2.zip"

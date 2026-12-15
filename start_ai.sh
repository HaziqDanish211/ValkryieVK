#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$repo_root"

install_tmux() {
    if command -v tmux >/dev/null 2>&1; then
        return
    fi

    echo "tmux is not installed; attempting installation..."
    if command -v apt-get >/dev/null 2>&1; then
        if [[ $EUID -eq 0 ]]; then
            apt-get update
            apt-get install -y tmux
        elif command -v sudo >/dev/null 2>&1; then
            sudo apt-get update
            sudo apt-get install -y tmux
        else
            echo "Cannot install tmux: apt-get requires root or sudo." >&2
            exit 1
        fi
    elif command -v dnf >/dev/null 2>&1; then
        if [[ $EUID -eq 0 ]]; then dnf install -y tmux
        else sudo dnf install -y tmux
        fi
    elif command -v yum >/dev/null 2>&1; then
        if [[ $EUID -eq 0 ]]; then yum install -y tmux
        else sudo yum install -y tmux
        fi
    elif command -v pacman >/dev/null 2>&1; then
        if [[ $EUID -eq 0 ]]; then pacman -Sy --needed tmux
        else sudo pacman -Sy --needed tmux
        fi
    elif command -v apk >/dev/null 2>&1; then
        if [[ $EUID -eq 0 ]]; then apk add tmux
        else sudo apk add tmux
        fi
    else
        echo "Cannot install tmux automatically: no supported package manager found." >&2
        exit 1
    fi

    command -v tmux >/dev/null 2>&1 || {
        echo "tmux installation completed, but tmux is still unavailable." >&2
        exit 1
    }
}

install_tmux

mkdir -p logs releases scripts docs
touch logs/.gitkeep

touch -a .gitignore
ensure_gitignore_entry() {
    local entry="$1"
    grep -Fqx "$entry" .gitignore || printf '%s\n' "$entry" >> .gitignore
}
ensure_gitignore_entry "*.log"
ensure_gitignore_entry "*.png"
ensure_gitignore_entry "logcat*.txt"
ensure_gitignore_entry "dmesg*.txt"
ensure_gitignore_entry "releases/*.zip"

if [[ ! -f GEMINI.md ]]; then
cat > GEMINI.md <<'EOF'
# GEMINI.md

## Peranan
Anda ialah penyelidik, penganalisis log, dan penulis dokumen untuk ValkyrieVK.

- DILARANG menyunting fail C/C++ dalam `mesa/`.
- Utamakan kajian dan dokumentasi untuk Peanuts Native, Peanuts Native Mali, dan Nintendo Switch Emulator dahulu.
- Emulator sekunder (Winlator, Vita3K, MaliSX2) hanya dikaji selepas keutamaan utama.
- Fasa aktif dan pembahagian kerja hendaklah sentiasa dikawal melalui papan komunikasi.

## Peraturan Kawalan Fasa
Sentiasa rujuk bahagian `## FASA AKTIF HARI INI` di baris paling atas `HANDOFF.md`.
Dilarang melompat ke fasa seterusnya tanpa arahan jelas pengguna.

## Protokol Laporan & Kemas Kini README
- Baca fail eksport teks/JSON atau tangkapan skrin `.png` dalam `logs/`.
- Gunakan bukti tersebut untuk melengkapkan `docs/TEST_READINESS_REPORT.md`.
- Selepas sesuatu subphase tugas Gemini atau tugas bersama selesai, tukar tanda `[-]` atau `[ ]` kepada `[x]` pada subphase itu dalam `README.md` dan `HANDOFF.md`.

## Protokol Sambung Kerja
Jika pengguna memaklumkan kuota Claude habis:
1. Semak `git status` dan `git diff`.
2. Kemas kini status terkini di `HANDOFF.md`.
3. Teruskan tugasan dokumentasi dan analisis Gemini tanpa menyentuh C/C++ dalam `mesa/`.

## Pembahagian Tugasan Phase 3–6
- Phase 3.1 — Trace baseline & compare references — Gemini
- Phase 3.2 — Create gap list (Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator) — Gemini
- Phase 3.3 — Separate common code from device & emulator profiles — Claude
- Phase 3.4 — Implement focused changes — Claude
- Phase 3.5 — Build & wrap Adrenotools `.zip`; Gemini menyediakan `scripts/package_drivers.sh` dan templat `meta.json`, Claude menyusun Mesa dan membaiki ralat
- Phase 3.6 — Document gaps and workarounds — Gemini
- Phase 4.1 — Prepare safe testing & per-app injection rollback — Claude
- Phase 4.2 — Verify discovery & initialization via Tailscale ADB — Claude
- Phase 4.3 — Run functional tests; tarik laporan dari `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/` melalui Tailscale ADB — Claude
- Phase 4.4 — Repeat stability tests via Tailscale ADB — Claude
- Phase 4.5 — Compare distinct devices — Gemini
- Phase 4.6 — Triage regressions; Gemini tapis log ke `HANDOFF.md`, Claude baiki C/C++ — BERSAMA
- Phase 4.7 — Measure performance; Gemini analisis data, manusia pantau skrin & import driver — Gemini + Manusia
- Phase 5.1 — Select feasible emulator (Nintendo Switch Emulator, Valhall Native, Peanuts Native & Peanuts Native Mali) — Claude
- Phase 5.2 — Tailscale ADB test dengan `ValkyrieVK-MaliG57-Switch-Peanuts.zip`; Claude hantar `.zip` & pantau logcat, manusia import `.zip` — Claude + Manusia
- Phase 5.3 — Isolate emulator integration — Claude
- Phase 5.4 — Record repeatable results ke `docs/TEST_READINESS_REPORT.md` — Gemini
- Phase 5.5 — Expand to Winlator, Vita3K, and MaliSX2 with separate `.zip` profiles — Claude + Gemini
- Phase 6.1–6.3 — Build records, release notes & install guide setiap varian `.zip` — Gemini
- Phase 6.4 — Rerun regression matrix via Tailscale ADB — Claude
- Phase 6.5 — Triage reports & Mesa updates; Gemini tapis laporan/diff, Claude rebase kod — BERSAMA

## Pemasangan/Profil `.zip`
Keutamaan utama:
- `ValkyrieVK-MaliG57-Switch-Peanuts.zip`

Profil sekunder:
- `ValkyrieVK-MaliG57-Winlator.zip`
- `ValkyrieVK-MaliG57-Vita3K.zip`
- `ValkyrieVK-MaliG57-MaliSX2.zip`
EOF
fi

if [[ ! -f CLAUDE.md ]]; then
cat > CLAUDE.md <<'EOF'
# CLAUDE.md

## Peranan
Anda ialah jurutera teras C/C++, penulis kompilasi Mesa, pembungkus `.zip` Adrenotools, dan pengendali Tailscale ADB untuk ValkyrieVK.

Wajib baca `HANDOFF.md` dahulu sebelum bekerja untuk menjimatkan kuota token.
Utamakan Peanuts Native, Peanuts Native Mali, Valhall Native, dan Nintendo Switch Emulator.

## Peraturan Kawalan Fasa
Sentiasa rujuk bahagian `## FASA AKTIF HARI INI` di baris paling atas `HANDOFF.md`.
Dilarang melompat ke fasa seterusnya tanpa arahan jelas pengguna.

## Protokol Pengambilan Laporan Peanuts Native via Tailscale ADB
Setiap kali pengguna selesai menjalankan ujian Peanuts Native / Peanuts Native Mali:
1. Jalankan `adb devices` dan sahkan peranti Tailscale ADB aktif.
2. Tarik semua fail dari `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/` ke `logs/` dengan `adb pull`.
3. Semak laluan sandaran `/sdcard/Download/logs/peanutsnative-peanutsnativemali/` dan tarik isinya jika laluan utama kosong atau tidak wujud.
4. Kumpul `adb logcat -d`.
5. Jika tiada fail teks dijumpai, jalankan `adb exec-out screencap -p > logs/peanuts_screen.png`.
6. Jangan tambahkan bukti palsu atau anggap ujian lulus tanpa keputusan yang direkodkan.

## Protokol Auto-Save & Kemas Kini README
Setelah satu subphase, kompilasi, atau ujian lulus:
1. Kemas kini `HANDOFF.md` dengan bukti dan status terkini.
2. Tukar tanda `[-]` atau `[ ]` kepada `[x]` pada subphase yang berkaitan dalam `README.md`.
3. Simpan build dan bukti yang boleh diperiksa sebelum had kuota 5-jam.

## Pembahagian Tugasan Phase 3–6
- Phase 3.1 — Trace baseline & compare references — Gemini
- Phase 3.2 — Create gap list (Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator) — Gemini
- Phase 3.3 — Separate common code from device & emulator profiles — Claude
- Phase 3.4 — Implement focused changes — Claude
- Phase 3.5 — Build & wrap Adrenotools `.zip`; Gemini membina skrip/templat, Claude compile Mesa — BERSAMA
- Phase 3.6 — Document gaps and workarounds — Gemini
- Phase 4.1 — Prepare safe testing & per-app injection rollback — Claude
- Phase 4.2 — Verify discovery & initialization via Tailscale ADB — Claude
- Phase 4.3 — Run functional tests dan tarik laporan Peanuts Native/Peanuts Mali via Tailscale ADB — Claude
- Phase 4.4 — Repeat stability tests via Tailscale ADB — Claude
- Phase 4.5 — Compare distinct devices — Gemini
- Phase 4.6 — Gemini tapis log; Claude triage C/C++ — BERSAMA
- Phase 4.7 — Gemini analisis data; manusia pantau skrin & import — Gemini + Manusia
- Phase 5.1 — Select feasible emulator — Claude
- Phase 5.2 — Test memakai `ValkyrieVK-MaliG57-Switch-Peanuts.zip`; Claude hantar/pantau, manusia import — Claude + Manusia
- Phase 5.3 — Isolate emulator integration — Claude
- Phase 5.4 — Record repeatable results — Gemini
- Phase 5.5 — Bina & uji profil Winlator, Vita3K, MaliSX2 — Claude + Gemini
- Phase 6.1–6.3 — Build records, release notes & install guide — Gemini
- Phase 6.4 — Rerun regression matrix via Tailscale ADB — Claude
- Phase 6.5 — Gemini tapis laporan/diff; Claude rebase Mesa — BERSAMA

## Profil `.zip`
- Utama: `ValkyrieVK-MaliG57-Switch-Peanuts.zip`
- Sekunder: `ValkyrieVK-MaliG57-Winlator.zip`, `ValkyrieVK-MaliG57-Vita3K.zip`, `ValkyrieVK-MaliG57-MaliSX2.zip`
EOF
fi

if [[ ! -f HANDOFF.md ]]; then
cat > HANDOFF.md <<'EOF'
# HANDOFF.md

## FASA AKTIF HARI INI: PHASE 3 (Fokus 100% pada Phase 3.1 – 3.6 sahaja; berhenti selepas Phase 3 siap)

## Status Fasa Semasa
- Fasa aktif: Phase 3.1–3.6
- Subphase semasa: 3.1–3.2 untuk Gemini; 3.3–3.4 untuk Claude; 3.5 bersama; 3.6 Gemini
- Larangan: jangan mula Phase 4–6 tanpa arahan jelas pengguna.
- Status build/ujian: belum direkodkan.

## Analisis Gemini
- [ ] 3.1 — Trace baseline & compare references
- [ ] 3.2 — Create gap list for Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator
- [ ] 3.6 — Document gaps and workarounds

## Tugasan Koding Claude
- [ ] 3.3 — Separate common code from device & emulator profiles
- [ ] 3.4 — Implement focused changes
- [ ] 3.5 — Compile Mesa and fix build errors

## Keputusan Build/Ujian Terkini
- Tiada build atau keputusan ujian baharu direkodkan.

## Pembahagian Tugasan Phase 3–6
- Phase 3.1 — Trace baseline & compare references — Gemini
- Phase 3.2 — Create gap list — Gemini
- Phase 3.3 — Separate common code from device & emulator profiles — Claude
- Phase 3.4 — Implement focused changes — Claude
- Phase 3.5 — Build & wrap Adrenotools `.zip` secara berasingan — BERSAMA
- Phase 3.6 — Document gaps and workarounds — Gemini
- Phase 4.1 — Prepare safe testing & per-app injection rollback — Claude
- Phase 4.2 — Verify discovery & initialization via Tailscale ADB — Claude
- Phase 4.3 — Run functional tests; pull `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/` — Claude
- Phase 4.4 — Repeat stability tests via Tailscale ADB — Claude
- Phase 4.5 — Compare distinct devices — Gemini
- Phase 4.6 — Triage regressions — BERSAMA
- Phase 4.7 — Measure performance — Gemini + Manusia
- Phase 5.1 — Select feasible emulator — Claude
- Phase 5.2 — Test with `ValkyrieVK-MaliG57-Switch-Peanuts.zip` via Tailscale ADB — Claude + Manusia
- Phase 5.3 — Isolate emulator integration — Claude
- Phase 5.4 — Record repeatable results — Gemini
- Phase 5.5 — Expand with Winlator, Vita3K, MaliSX2 `.zip` profiles — Claude + Gemini
- Phase 6.1–6.3 — Build records, release notes & install guide — Gemini
- Phase 6.4 — Rerun regression matrix via Tailscale ADB — Claude
- Phase 6.5 — Triage reports & Mesa updates — BERSAMA
EOF
fi

if [[ ! -f docs/TEST_READINESS_REPORT.md ]]; then
cat > docs/TEST_READINESS_REPORT.md <<'EOF'
# Peanuts Native Test Readiness Report

## Butiran Laporan
- Tarikh:
- Peranti/SoC:
- Android API:
- Mesa revision:
- Profil `.zip`:

## Peanuts Native
- Status:
- Bukti log:
- Tangkapan skrin:
- Kegagalan diketahui:

## Peanuts Native Mali
- Status:
- Bukti log:
- Laluan ADB sumber:
- Kegagalan diketahui:

## Nintendo Switch Emulator
- Status keserasian:
- Emulator/versi:
- Driver `.zip` diuji:
- Keputusan startup/workload/stability:

## Emulator Sekunder
### Winlator / WinlatorMali
- Status:

### Vita3K / Vita3K-Plus
- Status:

### MaliSX2 / PCSX2 Android
- Status:

## Sijil Kesiapan
- [ ] Discovery
- [ ] Initialization
- [ ] Functional test
- [ ] Stability test
- [ ] Performance data
- [ ] Rollback tested
EOF
fi

if [[ ! -f scripts/package_drivers.sh ]]; then
cat > scripts/package_drivers.sh <<'EOF'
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
    (cd "$staging" && zip -q -r "$releases_dir/$output" meta.json libvulkan_panfrost.so)
    printf 'Created %s\n' "$releases_dir/$output"
}

package_profile "$repo_root/scripts/meta/switch-peanuts/meta.json" "ValkyrieVK-MaliG57-Switch-Peanuts.zip"
package_profile "$repo_root/scripts/meta/winlator/meta.json" "ValkyrieVK-MaliG57-Winlator.zip"
package_profile "$repo_root/scripts/meta/vita3k/meta.json" "ValkyrieVK-MaliG57-Vita3K.zip"
package_profile "$repo_root/scripts/meta/malisx2/meta.json" "ValkyrieVK-MaliG57-MaliSX2.zip"
EOF
chmod +x scripts/package_drivers.sh
fi

gemini_prompt="Baca GEMINI.md dan HANDOFF.md. Mulakan hanya tugasan ## FASA AKTIF HARI INI: Phase 3.1 dan 3.2, kemudian sediakan/semak scripts/package_drivers.sh dan templat meta.json untuk Phase 3.5. Jangan mulakan Phase 4 hingga 6 atau lompat fasa tanpa arahan pengguna."
claude_prompt="Baca CLAUDE.md dahulu, kemudian baca HANDOFF.md. Bersedia melaksanakan hanya tugasan fasa aktif: Phase 3.3, 3.4, dan kompilasi/baiki ralat untuk Phase 3.5. Jangan mulakan fasa lain tanpa arahan pengguna."

if tmux has-session -t ValkyrieVK 2>/dev/null; then
    tmux attach-session -t ValkyrieVK
    exit 0
fi

tmux new-session -d -s ValkyrieVK -n work -c "$repo_root"
tmux split-window -h -t ValkyrieVK:work -c "$repo_root"
tmux select-pane -t ValkyrieVK:work.0
tmux send-keys -t ValkyrieVK:work.0 "gemini" C-m
tmux send-keys -t ValkyrieVK:work.0 "$gemini_prompt" C-m
tmux select-pane -t ValkyrieVK:work.1
tmux send-keys -t ValkyrieVK:work.1 "claude" C-m
tmux send-keys -t ValkyrieVK:work.1 "$claude_prompt" C-m

tmux select-layout -t ValkyrieVK:work even-horizontal
tmux select-pane -t ValkyrieVK:work.0

if [[ -n "${TMUX:-}" ]]; then
    tmux switch-client -t ValkyrieVK
else
    tmux attach-session -t ValkyrieVK
fi

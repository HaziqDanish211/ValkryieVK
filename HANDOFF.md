# HANDOFF.md

## FASA AKTIF HARI INI: PHASE 3 (Fokus 100% pada Phase 3.1 – 3.6 sahaja; berhenti selepas Phase 3 siap)

## KEPUTUSAN HALA TUJU (2026-12-15, dipersetujui pengguna)
ValkyrieVK = projek UJI & PAKEJ. Pakej membawa driver G57 pihak ketiga yang TIDAK diubah:
- Lalai: Zenithblue Mesa PanVK-kbase 26.3.1 build 122i (`profiles/drivers/zenithblue-v26.3.1.json`), minApi 29.
- Alternatif: Noysz FourFectVK test9 (`profiles/drivers/noysz-fourfectvk-test9.json`), nama zip `*-ALT-noysz-fourfectvk-test9.zip`.
- Ditolak: FristOneRR v1.2.0-beta (minApi 36, libdrm/libzstd/libc++ tidak dibundel), JimVulkan v1.3.0 (tiada v9).
- Pakej: `scripts/package_drivers.sh` (→ `package_drivers.py`) semak SHA-256 arkib & fail, eksport HMI, NEEDED (sistem atau dibundel), backend kbase; sertakan lesen + NOTICE + PROVENANCE.json. Hash zip: `logs/release-sha256-phase3.txt`.
- Zip lama yang membawa ICD baseline sudah DITIMPA. Pakej `*-LOCAL-*` (binaan sendiri) hanya untuk ujian loader.
- Kerja tulis G1–G3 sendiri DIBATALKAN (polisi Panfrost + pilihan pengguna). Spesifikasi M1 kekal dalam docs sebagai rujukan.
- Phase 3 SIAP (skop baharu). Seterusnya Phase 4 — TUNGGU arahan pengguna.

## Status Fasa Semasa
- Fasa aktif: Phase 3.1–3.6
- Subphase semasa: Claude mengendalikan Phase 3.1–3.6
- Larangan: jangan mula Phase 4–6 tanpa arahan jelas pengguna.
- Status build/ujian: Phase 3 siap 2026-12-15. Pakej sedia; TIADA ujian peranti lagi (Phase 4 belum dibuka).

## Tugasan Claude
- [x] 3.1 — Trace baseline & compare references
- [x] 3.2 — Create gap list for Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator
- [x] 3.3 — Separate common code from device & emulator profiles
- [-] 3.4 — Implement changes allowed by Mesa policy; G1–G3 patches are human-authored
- [x] 3.5 — Compile Mesa and fix build errors / wrap .zip
- [x] 3.6 — Document gaps and workarounds

## Keputusan Build/Ujian Terkini (2026-12-15)
Rekod penuh: `docs/phase-3-integration.md`. Log: `logs/build-valkyrie-android-api35.txt`.
- Pokok: `.work/mesa-valkyrie` = mesa-26.3.1 + `patches/valkyrie/series` (0001 eksport ICD), HEAD `2a437947`.
- Build: `scripts/prepare-valkyrie-tree.sh && scripts/build-mesa-android-api35.sh --tree valkyrie` → 1182/1182, exit 0.
- `.so` SHA-256 `1ea6a4254e20ee1e0c712437b29f3b4ad582d6c8893304249a565ab1227a5c8a`; eksport HMI + 3 `vk_icd*`; tiada NEEDED `libdrm.so` (libdrm statik).
- `scripts/package_drivers.sh` (baca `profiles/emulators/*.json`, meta Adrenotools schemaVersion 1) MENOLAK `.so` ini kerana tiada backend kbase. `--allow-no-kbase` hasilkan `releases/*-NO-KBASE-TEST.zip` (ujian loader sahaja).
- AMARAN: 4 zip lama `releases/ValkyrieVK-MaliG57-*.zip` (tanpa -NO-KBASE-TEST) mengandungi ICD baseline yang tidak diubah suai (SHA `42a39658…`). Ia TIDAK boleh guna G57. Jangan uji atau edar.

## Status Jurang Kritikal (exit gate Phase 3 BELUM lulus)
- G1: tiada backend kmod `mali_kbase` → G57 Android tidak dijumpai.
- G2: PanVK 26.3.1 tidak bina v9 (JM); v9 ditolak di gate arch.
- G3: API 26.3.1 wajibkan `util_sync_provider`; backend kbase rujukan tiada → perlu reka penyedia sync kbase.
- Siri Zenithblue tidak boleh dihasilkan semula pada base sendiri; base FristOneRR tidak direkod. Port mesti dibuat sebagai patch terfokus (M1 discovery → M2 sync → M3 v9 JM → M4+ ciri).

## Kekangan Dasar (2026-12-15) — PENTING
- `AGENTS.md`/`CLAUDE.md` dalam pokok Mesa melarang ejen AI mengubah `src/panfrost` dan `src/gallium/drivers/panfrost`. Dasar AI Panfrost (`docs/drivers/panfrost.rst`) meminta patch tidak dijana AI.
- Maka G1/G2/G3 (kbase, v9 JM, sync) MESTI ditulis oleh manusia. Claude boleh analisis, spesifikasi, build, semak dan uji.
- Percubaan M1 oleh Claude dalam `src/panfrost/lib/kmod` dihentikan dan dibuang (tiada build/commit).
- Patch 0001 (`src/vulkan`): komen kod jana-AI dibuang; header ada `Generated-by: LLM`.
- Spesifikasi M1 untuk patch 0002 tulisan manusia: `docs/phase-3-integration.md` § "M1 specification".

## Langkah Seterusnya (masih Phase 3.4/3.5)
1. M1 (DITULIS MANUSIA, ikut spesifikasi): patch `0002` kbase discovery (pilihan `panfrost-kmds`, `dev_create` kbase kenal diri melalui VERSION_CHECK, enumerasi `/dev/mali*`, stub sync provider). Semak lesen header UAPI (GPL-2.0 WITH Linux-syscall-note).
2. M2: penyedia sync kbase. 3. M3: backend PanVK v9 JM. Build selepas setiap patch.

## Pembahagian Tugasan Phase 3–6
- Phase 3.1 — Trace baseline & compare references — Claude
- Phase 3.2 — Create gap list — Claude
- Phase 3.3 — Separate common code from device & emulator profiles — Claude
- Phase 3.4 — Implement changes allowed by Mesa policy; G1–G3 patches are human-authored — Claude
- Phase 3.5 — Build & wrap Adrenotools `.zip`; Claude handles builds/packaging, not restricted Panfrost code
- Phase 3.6 — Document gaps and workarounds — Claude
- Phase 4.1 — Prepare safe testing & per-app injection rollback — Claude
- Phase 4.2 — Verify discovery & initialization via Tailscale ADB — Claude
- Phase 4.3 — Run functional tests; pull `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/` — Claude
- Phase 4.4 — Repeat stability tests via Tailscale ADB — Claude
- Phase 4.5 — Compare distinct devices — Claude
- Phase 4.6 — Triage regressions — Claude
- Phase 4.7 — Measure performance and analyze data — Claude
- Phase 5.1 — Select feasible emulator — Claude
- Phase 5.2 — Test with `ValkyrieVK-MaliG57-Switch-Peanuts.zip` via Tailscale ADB — Claude; user imports if physical action is required
- Phase 5.3 — Isolate emulator integration — Claude
- Phase 5.4 — Record repeatable results — Claude
- Phase 5.5 — Expand with Winlator, Vita3K, MaliSX2 `.zip` profiles — Claude
- Phase 6.1–6.3 — Build records, release notes & install guide — Claude
- Phase 6.4 — Rerun regression matrix via Tailscale ADB — Claude
- Phase 6.5 — Triage reports & Mesa updates — Claude

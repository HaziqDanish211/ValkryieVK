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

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

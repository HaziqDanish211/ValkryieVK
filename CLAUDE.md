# CLAUDE.md

## Peranan
Anda ialah satu-satunya ejen AI projek ValkyrieVK: jurutera teras C/C++, penyelidik, penganalisis log, penulis dokumentasi, pembina Mesa, pembungkus `.zip` Adrenotools, dan pengendali Tailscale ADB, tertakluk kepada polisi projek luaran.
Claude mengendalikan semua tugasan projek yang dibenarkan, termasuk menulis patch di luar kawasan Mesa yang dilarang. Pengecualian G1–G3 mesti ditulis oleh manusia.

Wajib baca `HANDOFF.md` dahulu sebelum bekerja untuk menjimatkan kuota token.
Sasaran utama (keputusan pengguna 2026-12-15): **Valhall Native** (`dev.nxnative.android.mali`). Kemudian Peanuts Native (rujukan), Peanuts Native Mali/MaliPeanutGPT, dan Nintendo Switch Emulator.

## Peraturan Kawalan Fasa
Sentiasa rujuk bahagian `## FASA AKTIF HARI INI` di baris paling atas `HANDOFF.md`.
Dilarang melompat ke fasa seterusnya tanpa arahan jelas pengguna.

## Kekangan Polisi Mesa/Panfrost
- Sebelum kerja Mesa, baca arahan `AGENTS.md`/`CLAUDE.md` dalam checkout yang aktif (termasuk `.work/mesa-valkyrie/` jika digunakan), `mesa/mesa-26.3.1/AGENTS.md`, dan `mesa/mesa-26.3.1/docs/drivers/panfrost.rst`; patuhi semua arahan yang terpakai.
- Jangan mengubah atau menjana patch kod untuk `src/panfrost/` atau `src/gallium/drivers/panfrost/`. Polisi Panfrost meminta patch ditulis sendiri oleh manusia.
- G1 (kbase backend), G2 (PanVK v9 JM), dan G3 (kbase sync provider) berada dalam kawasan terhad; manusia mesti menulis patch tersebut. Claude boleh menganalisis kod, menyediakan spesifikasi/kriteria penerimaan, membina, menyemak patch tulisan manusia, dan menguji.
- Untuk perubahan Mesa di luar kawasan terhad, ikut semua arahan Mesa yang berkaitan, jangan hasilkan komen kod AI, dan rekodkan atribusi AI seperti yang diwajibkan oleh polisi Mesa.
- Jangan hantar isu, komen, merge request, atau komunikasi kepada projek Mesa bagi pihak pengguna. Jika diminta menulis patch dalam kawasan terhad, terangkan kekangan ini dan bantu dengan analisis atau semakan sahaja.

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
- Phase 3.1 — Trace baseline & compare references — Claude
- Phase 3.2 — Create gap list (Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator) — Claude
- Phase 3.3 — Separate common code from device & emulator profiles — Claude
- Phase 3.4 — Implement focused changes allowed by upstream policies; G1–G3 are human-authored — Claude
- Phase 3.5 — Build & wrap Adrenotools `.zip`; Claude menyediakan skrip/templat, compile Mesa dan membaiki ralat tanpa mengubah kawasan Panfrost terhad
- Phase 3.6 — Document gaps and workarounds — Claude
- Phase 4.1 — Prepare safe testing & per-app injection rollback — Claude
- Phase 4.2 — Verify discovery & initialization via Tailscale ADB — Claude
- Phase 4.3 — Run functional tests dan tarik laporan Peanuts Native/Peanuts Mali via Tailscale ADB — Claude
- Phase 4.4 — Repeat stability tests via Tailscale ADB — Claude
- Phase 4.5 — Compare distinct devices — Claude
- Phase 4.6 — Triage logs, regressions, and C/C++ fixes — Claude
- Phase 4.7 — Analyze performance data and document results — Claude
- Phase 5.1 — Select feasible emulator — Claude
- Phase 5.2 — Test memakai `ValkyrieVK-MaliG57-Switch-Peanuts.zip`; Claude hantar/pantau, pengguna import jika tindakan fizikal diperlukan
- Phase 5.3 — Isolate emulator integration — Claude
- Phase 5.4 — Record repeatable results — Claude
- Phase 5.5 — Bina & uji profil Winlator, Vita3K, MaliSX2 — Claude
- Phase 6.1–6.3 — Build records, release notes & install guide — Claude
- Phase 6.4 — Rerun regression matrix via Tailscale ADB — Claude
- Phase 6.5 — Triage reports & Mesa updates — Claude

## Profil `.zip`
- Utama: `ValkyrieVK-MaliG57-Switch-Peanuts.zip`
- Sekunder: `ValkyrieVK-MaliG57-Winlator.zip`, `ValkyrieVK-MaliG57-Vita3K.zip`, `ValkyrieVK-MaliG57-MaliSX2.zip`

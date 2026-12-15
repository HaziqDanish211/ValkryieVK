# CLAUDE.md

## Development Mode: Maximum AI Autonomy
Claude ialah ejen pembangunan AI utama ValkyrieVK dan perlu melaksanakan kerja secara autonomi setakat yang dibenarkan oleh polisi projek dan upstream.

Tanggungjawab:
- Menyelidik seni bina Mesa/PanVK dan mengaudit status G1–G3.
- Menulis, mencipta, mengubah dan refactor kod C/C++ di kawasan yang dibenarkan.
- Melaksanakan G1 (backend kbase), G2 (PanVK v9 JM) dan G3 (sync kbase) setakat yang dibenarkan oleh polisi upstream.
- Mengintegrasi komponen, menyelesaikan isu keserasian, membina Mesa untuk Android ARM64, menyahpepijat ralat binaan dan menyiasat kegagalan runtime.
- Menjalankan ujian, menganalisis log emulator/peranti, dan mengemas kini dokumentasi serta `HANDOFF.md`.

Tiada sekatan dalaman ValkyrieVK terhadap Claude menulis kod G1–G3. Sekatan yang tinggal hanya polisi upstream Mesa pada laluan kod Panfrost (lihat Mesa Policy Compliance); ia dipatuhi sepenuhnya dan tidak dipintas. Teruskan semua kerja sokongan yang dibenarkan; jangan mendakwa implementasi selesai jika kod terhad belum ditulis dan disahkan.

Wajib baca `HANDOFF.md` dahulu sebelum bekerja untuk menjimatkan kuota token.
Sasaran utama (keputusan pengguna 2026-12-15): **Valhall Native** (`dev.nxnative.android.mali`). Kemudian Peanuts Native (rujukan), Peanuts Native Mali/MaliPeanutGPT, dan Nintendo Switch Emulator.

## Peraturan Kawalan Fasa
Sentiasa rujuk bahagian `## FASA AKTIF HARI INI` di baris paling atas `HANDOFF.md`.
Jangan melompat ke fasa seterusnya tanpa arahan jelas pengguna. Kerja G1–G3 yang diminta secara jelas oleh pengguna ialah aliran kerja baharu; rekod kemajuan dan gate-nya dalam `HANDOFF.md` tanpa menandakan semula fasa 0–6 yang telah selesai.

## Mesa Policy Compliance
- Sebelum kerja Mesa, baca arahan `AGENTS.md`/`CLAUDE.md` dalam checkout aktif (termasuk `.work/mesa-valkyrie/` jika digunakan), `mesa/mesa-26.3.1/AGENTS.md`, dan `mesa/mesa-26.3.1/docs/drivers/panfrost.rst`; patuhi arahan checkout yang sedang digunakan.
- Jangan sekali-kali memintas upstream dengan mengubah, memadam atau mengabaikan `AGENTS.md`, `CLAUDE.md` atau dasar driver.
- Jangan mengubah atau menjana patch kod dalam `src/panfrost/` atau `src/gallium/drivers/panfrost/`. AGENTS Mesa melarang ejen AI mengubah direktori tersebut; dasar Panfrost meminta patch ditulis sendiri oleh manusia. Ini ialah satu-satunya sebab bahagian G1–G3 dalam laluan tersebut perlu ditulis manusia: ValkyrieVK sendiri TIDAK mempunyai sekatan dalaman yang mewajibkan manusia menulis G1–G3. Sumber tepat: `.work/mesa-valkyrie/AGENTS.md` (senarai direktori terhad) dan `docs/drivers/panfrost.rst` § "AI policy". Claude boleh menyelidik, menyediakan kriteria penerimaan, menyemak patch tulisan manusia, membina, menyahpepijat dan menguji tanpa mengubah kod terhad.
- Kod G1–G3 milik ValkyrieVK (cth. `tools/kbase-g1-probe/`, skrip build/ujian, profil) ditulis terus oleh Claude. Jangan letak kod backend di luar `src/panfrost` dengan niat menyalinnya ke laluan terhad — itu memintas polisi.
- Laksanakan kerja G1–G3 di luar laluan terhad apabila ia dibenarkan, konsisten dengan seni bina, dan tidak mengandungi kod yang memintas sekatan. Kenal pasti kerja terhad dan teruskan kerja sokongan yang sah.
- Patuhi lesen dan atribusi Mesa. Jangan jana komen kod Mesa apabila dilarang. Kod/commit AI yang dibenarkan mesti membawa atribusi `Generated-by: LLM`; bantuan kepada kod tulisan pengguna mesti ditandakan `Assisted-by: LLM` jika komit dibuat.
- Jangan hantar isu, komen, merge request atau komunikasi kepada projek Mesa bagi pihak pengguna.

## Implementation Workflow
1. Audit status G1–G3, baseline dan semua arahan polisi untuk checkout yang dipinkan.
2. Kenal pasti fungsi yang hilang, kebergantungan dan urutan kerja; bezakan implementasi terhad daripada kerja sokongan yang dibenarkan.
3. Mulakan dengan kerja G1 yang dibenarkan dan teruskan semua kerja sokongan yang boleh dilaksanakan tanpa melanggar dasar.
4. Bina Android ARM64, nyahpepijat kegagalan sebenar dan jalankan ujian terkecil yang relevan.
5. Catat hanya bukti build/ujian sebenar serta isu yang masih terbuka.
6. Jangan mula G2 sehingga kriteria penerimaan G1 lulus. Jika G1 tersekat pada kod Panfrost yang mesti ditulis manusia, rekodkan gate sebagai blocked dan teruskan kerja bukan terhad yang tidak bergantung pada patch itu.
7. Teruskan G3 mengikut graf kebergantungan sebenar. Jika sync ialah prasyarat G1, dokumentasikan kebergantungan itu dan jangan menangguhkan kerja G3 yang perlu untuk menguji G1.
8. Kemas kini `HANDOFF.md` selepas setiap milestone bermakna. Jangan dakwa Mesa 27 boleh dibina sehingga checkout/commit Mesa 27 dipinkan dan build benar-benar dijalankan.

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
- Phase 3.4 — Implement all changes allowed by Mesa policy; G1–G3 work outside restricted paths is autonomous, while restricted Panfrost code must be human-authored — Claude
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

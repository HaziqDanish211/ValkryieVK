# HANDOFF.md

## FASA AKTIF HARI INI: TIADA — Phase 6 SIAP 2026-12-15 (pelan hala tuju 0–6 selesai; kerja baru hanya atas arahan pengguna)

## KEPUTUSAN HALA TUJU (2026-12-15, dipersetujui pengguna)
ValkyrieVK = projek UJI & PAKEJ. Pakej membawa driver G57 pihak ketiga yang TIDAK diubah:
- **Sasaran utama: Valhall Native** (keputusan pengguna 2026-12-15). Peanuts Native = rujukan kedua.
- Lalai (sejak 2026-12-15, kedua): MaliSX2 0.7.0 Valhall Fix v4 (`profiles/drivers/malisx2-0.7.0-valhall-fix-v4.json`). Sebab: satu-satunya pakej ValkyrieVK yang lancar & main FC 27 di Valhall Native (4.3-V2). Tiada imej di Peanuts Native upstream. Hash: `logs/release-sha256-default-valhallfix.txt`.
- faux123 universal v2.0.0: **DIABAIKAN** (keputusan pengguna) — glitch grafik warna kelabu di 3 host; kekal sebagai `*-ALT-faux123-universal-v2.0.0.zip` untuk rujukan sahaja.
- Alternatif: Zenithblue 26.3.1 build 122i (`*-ALT-zenithblue-v26.3.1.zip`, bekas lalai), malisx2 0.7.1, malisx2 0.7.0 valhall-fix-v4.
- Alternatif: Noysz FourFectVK test9 (`profiles/drivers/noysz-fourfectvk-test9.json`), nama zip `*-ALT-noysz-fourfectvk-test9.zip`.
- Ditolak: FristOneRR v1.2.0-beta (minApi 36, libdrm/libzstd/libc++ tidak dibundel), JimVulkan v1.3.0 (tiada v9).
- Pakej: `scripts/package_drivers.sh` (→ `package_drivers.py`) semak SHA-256 arkib & fail, eksport HMI, NEEDED (sistem atau dibundel), backend kbase; sertakan lesen + NOTICE + PROVENANCE.json. Hash zip: `logs/release-sha256-phase3.txt`.
- Zip lama yang membawa ICD baseline sudah DITIMPA. Pakej `*-LOCAL-*` (binaan sendiri) hanya untuk ujian loader.
- Kerja tulis G1–G3 sendiri DIBATALKAN (polisi Panfrost + pilihan pengguna). Spesifikasi M1 kekal dalam docs sebagai rujukan.
- Phase 3 SIAP (skop pakej pihak ketiga). Pengguna telah mengarahkan Phase 4 bermula; jangan lompat ke Phase 5.

## Status Fasa Semasa
- Fasa aktif: Phase 4.1–4.7
- Subphase semasa: TIADA. Phase 6 siap (keluaran 0.1.0 eksperimen; rekod `docs/phase-6-release.md`). Phase 5 siap (5.1–5.4 untuk Valhall Native pada satu telefon; 5.5 tiada sasaran baru ditambah). Matlamat 35–55 fps FC 27 TIDAK tercapai (had GPU); penonton tidak boleh dikurangkan dari emulator.
- Larangan: tiada fasa lagi; jangan hantar apa-apa ke projek Mesa.
- Status build/ujian: Phase 3 siap. Phase 4 siap (had: satu peranti, satu game; MaliPeanutGPT, cache shader, sesi >15 min belum diuji).

## Tugasan Phase 4 (Claude)
- [x] 4.1 — Sediakan prosedur ujian selamat dan rollback per-app; jangan gantikan system driver. Rekod: `docs/phase-4-testing.md`.
- [x] 4.2 — Semak Tailscale ADB/discovery dan initialization dengan driver/profile yang dipilih; rekod bukti. Sistem, Zenithblue, malisx2 lulus init di bawah prosedur; Noysz hanya log pra-4.1.
- [x] 4.3 — Jalankan ujian fungsi Peanuts Native, Peanuts Native Mali dan sasaran Switch yang disokong; simpan log. SIAP 2026-12-15: lalai lulus di Valhall Native (D1, V2); Peanuts Native tiada draw dengan lalai (faux123 ALT lulus, diabaikan); jurang: MaliPeanutGPT tiada log dengan pakej ValkyrieVK (ditutup atas arahan pengguna).
- [x] 4.4 — Ulang ujian kestabilan/lifecycle selepas persediaan dan rollback disahkan. Ditutup daripada larian sedia ada (pengguna tidak mahu larian baru): lalai 2/2 tiada crash, sistem 5/5, rollback lulus (4.2). Belum diuji: guna semula cache shader, sesi >15 min.
- [x] 4.5 — Bandingkan peranti berbeza hanya apabila bukti/peranti tersedia. TIDAK TERPAKAI: satu peranti sahaja; tiada perbandingan dibuat (bukan lulus).
- [x] 4.6 — Triage log/regression dan bezakan isu driver, peranti, kernel, firmware, userspace atau aplikasi. Jadual T1–T8 dalam `docs/phase-4-testing.md`.
- [x] 4.7 — Analisis prestasi hanya selepas ujian fungsi/kestabilan; rekod kaedah dan keputusan. fps 12–18 kedua-dua driver; malisx2 ~20–30 % lebih masa GPU; terhad thermal.

Jangan tandakan subphase lulus atau ubah status pakej kepada validated tanpa bukti yang boleh diperiksa. Pakej pihak ketiga dalam `releases/` belum disahkan melalui ujian peranti ValkyrieVK.

## Tugasan Claude
- [x] 3.1 — Trace baseline & compare references
- [x] 3.2 — Create gap list for Peanuts Native, Peanuts Native Mali, Valhall Native & Nintendo Switch Emulator
- [x] 3.3 — Separate common code from device & emulator profiles
- [x] 3.4 — Apply allowed changes (0001); package unmodified third-party drivers instead of implementing G1–G3
- [x] 3.5 — Compile Mesa and fix build errors / wrap .zip
- [x] 3.6 — Document gaps and workarounds

## Keputusan Build/Ujian Terkini (2026-12-15)
Rekod penuh: `docs/phase-3-integration.md`. Log: `logs/build-valkyrie-android-api35.txt`.
- Pokok: `.work/mesa-valkyrie` = mesa-26.3.1 + `patches/valkyrie/series` (0001 eksport ICD), HEAD `2a437947`.
- Build: `scripts/prepare-valkyrie-tree.sh && scripts/build-mesa-android-api35.sh --tree valkyrie` → 1182/1182, exit 0.
- `.so` SHA-256 `1ea6a4254e20ee1e0c712437b29f3b4ad582d6c8893304249a565ab1227a5c8a`; eksport HMI + 3 `vk_icd*`; tiada NEEDED `libdrm.so` (libdrm statik).
- `scripts/package_drivers.sh` (baca `profiles/emulators/*.json`, meta Adrenotools schemaVersion 1) MENOLAK `.so` ini kerana tiada backend kbase. `--allow-no-kbase` hasilkan `releases/*-NO-KBASE-TEST.zip` (ujian loader sahaja).
- `releases/*.zip`: lapan pakej rujukan daripada binaan pihak ketiga tanpa perubahan (empat Zenithblue, empat Noysz). SHA-256 direkodkan dalam `logs/release-sha256-phase3.txt`; setiap pakej mengandungi provenance dan notis lesen. `validatedByValkyrieVK` ialah `false`: ini bukan bukti ujian peranti atau jaminan keserasian.

## Jurang dalam baseline upstream Mesa 26.3.1
- G1: upstream tiada backend kmod `mali_kbase`; pakej rujukan Zenithblue/Noysz menyertakan backend kbase pihak ketiga.
- G2: upstream PanVK 26.3.1 tidak membina backend v9 (JM); pakej pihak ketiga membawa sokongan tersebut.
- G3: upstream memerlukan `util_sync_provider`; penyelesaian sync kbase dalam pakej pihak ketiga bukan kod ValkyrieVK.
- ValkyrieVK tidak mem-port G1–G3. Lapan ZIP dalam `releases/` ialah artifak pihak ketiga yang tidak diubah; checksum, provenance dan lesen direkodkan. Ia belum diuji pada peranti.

## Kekangan Dasar (2026-12-15) — PENTING
- `AGENTS.md`/`CLAUDE.md` dalam pokok Mesa melarang ejen AI mengubah `src/panfrost` dan `src/gallium/drivers/panfrost`. Dasar AI Panfrost (`docs/drivers/panfrost.rst`) meminta patch tidak dijana AI.
- Maka G1/G2/G3 (kbase, v9 JM, sync) tidak boleh dijana oleh AI. Skop semasa ValkyrieVK tidak melaksanakannya; Claude menggunakan dan membungkus binari pihak ketiga yang tidak diubah serta boleh menganalisis, membina, menyemak dan menguji.
- Percubaan M1 oleh Claude dalam `src/panfrost/lib/kmod` dihentikan dan dibuang (tiada build/commit).
- Patch 0001 (`src/vulkan`): komen kod jana-AI dibuang; header ada `Generated-by: LLM`.
- Spesifikasi M1 untuk patch 0002 tulisan manusia: `docs/phase-3-integration.md` § "M1 specification".

## Bukti Phase 4.1 (2026-12-15)
- Peranti: Samsung A07 5G `SM-A076B`, MT6835 / Mali-G57 MC2 (`0x90930010`), Android 17 API 37, kernel `6.18.21-android17-5-…`, tidak root (`ro.debuggable=0`). Profil: `profiles/devices/samsung-sm-a076b-mt6835.json`.
- Tailscale: `100.104.68.4` (samsung-galaxy-a07-5g) aktif, direct; ADB `100.104.68.4:34903` = `device`.
- Driver sistem: `/vendor/lib64/hw/mt6835/vulkan.mali.so` SHA-256 `c9e12d1a…f1ad` (ARM r56p0). Mesti sama selepas setiap sesi.
- Skrip bukti baca-sahaja: `scripts/phase4_collect.sh <label> [serial]` → `logs/phase4/<label>-<UTC>/` + `SHA256SUMS`. `*.log`/`logcat*.txt`/`*.png` git-ignored (simpan setempat).
- Snapshot asas: `logs/phase4/4.1-baseline-20261215T070428Z/` (44 fail). Laluan `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/` wujud tetapi kosong; laluan sandaran tiada.
- Rollback R1–R6 didokumenkan; R1–R3 perlukan sentuhan pengguna dan BELUM dilatih.
- Larian sebelum 4.1 (BUKAN keputusan Phase 4): Peanuts Native sudah import Zenithblue (readiness PASS, `795ca7ff3e`) dan Noysz ALT (readiness PASS, kemudian SIGSEGV `lr` dalam `libvulkan_panfrost.so+0xb41700`, log `…20261215-141829.log`). Peanuts Native Mali masih driver sistem (readiness FAIL: tiada `VK_EXT_map_memory_placed`).

## Bukti Phase 4.2 (2026-12-15)
- 4.2-R1-a (latihan rollback Peanuts Native): BELUM DISAHKAN. Pengguna kata R1 sudah dibuat, tetapi `readiness-0100C49025D3E000.txt` masih 14:19 dengan `driver.custom=ValkyrieVK-MaliG57-Switch-Peanuts`; tiada fail baru selepas 14:25; tiada baris `nxnative` dalam logcat. Driver sistem SHA tidak berubah. Bukti: `logs/phase4/4.2-rollback-drill-20261215T070841Z/`.
- 4.2-R1-b: **R1 rollback LULUS.** Laporan readiness dalam-app (ditampal pengguna, disimpan verbatim `logs/phase4/4.2-rollback-drill-b-20261215T070948Z/user-pasted-readiness-excerpt.txt`): `GPU driver picked: System`, driver `v1.r56p0`, ID 9; setiap game FAIL hanya *Placed memory maps*. ADB: SHA driver sistem tidak berubah. Fail per-game `readiness-0100C49025D3E000.txt` tidak dikemas kini (masih sebut driver tersuai) — laporan global tidak ditulis ke storan kongsi.
- 4.2-Z1 (Peanuts Native, FC 27, Zenithblue `795ca7ff3e`): **GAGAL — tersangkut loading.** Log `…20261215-151123.log` berhenti selepas `guest placed memory: passed`; pipeline cache/prewarm tidak bermula; tiada crash; proses masih hidup. Sama seperti larian `141932` (2/2). Noysz ALT pergi lebih jauh (placed memory GAGAL, ada frame, kemudian SIGSEGV). Bukti: `logs/phase4/4.2-zenithblue-fc27-20261215T071354Z/`.
- Pembetulan: larian `122310` ialah Noysz, bukan Zenithblue.
- 4.2-M1 (FC 27, malisx2 0.7.1): discovery/init LULUS (driver `v1.r44p1-malisx2.0.7.1`, Vulkan 1.3.368); fungsi GAGAL — tiada `VK_KHR_map_memory2`/`VK_EXT_map_memory_placed`, Peanuts matikan draw; jalan 66.8 s, 665 frame, tiada crash. Bukti: `logs/phase4/4.2-malisx2-fc27-20261215T072049Z/`. Kesimpulan: tiada driver beri FC 27 berfungsi di Peanuts Native pada SM-A076B; Zenithblue sahaja lulus readiness → hang-nya penyekat utama.
- Rujukan pembaikan sisi-emulator (permintaan pengguna): Valhall Native v2.1.0 (`dev.nxnative.android.mali`, fallback AHB dmabuf untuk placed memory) dan MaliPeanutGPT community-preview-2 (`dev.nxnative.peanutmali.m9b4.test`, laluan staging driver stok). APK disahkan SHA dan disimpan dalam `.work/apks/`; pin & hash dalam `docs/phase-4-testing.md`. Zip asal malisx2 0.7.1 di-push ke `/sdcard/Download/` (SHA disahkan). Dipasang 2026-12-15 dengan kebenaran pengguna (sandaran saves dahulu). Valhall Native sebenarnya sudah ada sejak 12-11 (`dev.nxnative.android.mali`); log lama: driver sistem + AHB alias ON, tiada crash, sehingga frame 366; Zenithblue berhenti di titik sama seperti Peanuts Native; Noysz crash di alamat sama (`+0xb41700`) → punca berkemungkinan driver.
- Laporan pengguna: FC 27 di Valhall Native + driver sistem pernah dimain, lancar, hanya glitch visual pada model pemain. Log menyokong: 6 sesi 8–22 minit, tiada crash. Petunjuk 4.6: 2 shader fragmen guna SRC1 blend tanpa modul dual-source (`dual_want.tsv` profil host) → "second source reads as zero"; belum disahkan ia shader model pemain.
- Driver baharu (permintaan pengguna): `profiles/drivers/malisx2-v0.7.1.json` (bmdhacks/malisx2 v0.7.1, `libvulkan_malisx2.so`, kbase bersih, bukan PanVK). `package_drivers.py` kini sokong medan `library`/`vendor`. Zip `releases/*-ALT-malisx2-v0.7.1.zip`, hash `logs/release-sha256-phase4.txt`. Zip Peanuts sudah di-push ke `/sdcard/Download/` (SHA disahkan di peranti). Pembetulan malisx2 TIDAK di-port ke Zenithblue/Noysz (binari pihak ketiga + polisi Panfrost).

## Bukti Phase 4.3 (2026-12-15)
- 4.3-V1 Valhall Native 2.1.0 + driver sistem, FC 27: **LULUS fungsi dengan kecacatan visual diketahui.** 9 min (564 s), frame 9414, tiada crash, AHB alias ON, imej dilukis. Laporan app: 17.3 fps purata, 1% low 10.0, 519 stutter, 3.5 W. GPU-bound + thermal status 2; rakaman skrin menambah beban → bukan data 4.7. Glitch model pemain (pengguna, ada video `video/4.3-V1-20261215-153348.mp4`, 644 MB, tidak di-commit). 16 `[RED]` dual-source (2 shader) pada ~131 s sesi (~0:36 video). Bukti: `logs/phase4/4.3-V1-valhall-system-20261215T074227Z/`.

## Keutamaan pengguna (2026-12-15)
Driver dahulu: pakej driver ValkyrieVK mesti boleh lancar & main; glitch visual kemudian.
- Zenithblue: hang pada semakan timeline/fence pertama (selepas `guest placed memory: passed`), dua host → laluan sync kbase (G3) driver.
- Noysz: crash dalam `panvk_v9_CmdClearDepthStencilImage` (memcpy baca melepasi stack), dua host → pepijat driver.
- Driver baharu: `profiles/drivers/faux123-universal-v2.0.0.json` (MIT). Log Valhall pra-4.1: placed + timeline lulus, frame 386, tiada crash. Zip `releases/*-ALT-faux123-universal-v2.0.0.zip`; zip Peanuts sudah di `/sdcard/Download/` (SHA sepadan).
- Laporan pengguna: malisx2 asal & valhall-fix boleh lancar (Peanuts/Valhall). Log: Valhall + malisx2 0.7.0 valhall → init + AHB alias ON, tamat semasa prewarm; Peanuts + 0.7.1 → init, draw dimatikan. "Missing" = baris readiness `VK_KHR_map_memory2`/`VK_EXT_map_memory_placed`, bukan driver hilang. Fork NeeKinG-bot/malisx2 `main` sudah termasuk dalam v0.7.1.

- 4.3-F1 **LULUS**: Peanuts Native + `…-ALT-faux123-universal-v2.0.0` → placed + timeline lulus, prewarm 556/556, frame 518 (80 s), ~32–34 fps, tiada crash. Glitch grafik (pengguna; tidak kelihatan dalam screenshot, tiada telefon kedua untuk rakam). Bukti `logs/phase4/4.3-V2-F1-20261215T080453Z/`.
- 4.3-V2: zip malisx2 ValkyrieVK tidak bermula dalam Valhall Native (tiada log selepas 15:41); zip asal boleh. Zip kita lulus semakan `DriverZip`; .so sama. Punca belum diketahui — perlu mesej pada skrin.

- Driver baharu (permintaan pengguna): `profiles/drivers/malisx2-0.7.0-valhall-fix-v4.json` (zip dari keluaran Valhall Native v2.1.0, MIT). Zip asal + zip ValkyrieVK untuk valhall-fix-v4 dan malisx2 0.7.1 semua di `/sdcard/Download/` (SHA disahkan) untuk ujian sebelah-menyebelah.

- 4.3-V2a: Valhall Native + malisx2 0.7.0 ASAL → readiness LULUS semua (Memory map 2 & Placed melalui AHB dmabuf alias GPU-coherent). Bukti `logs/phase4/4.3-V2-readiness-malisx2-070-20261215T081230Z/`. Perbandingan "asal boleh, kita tak boleh" tadi ialah 0.7.0 vs 0.7.1 (versi berbeza). Ditambah `profiles/drivers/malisx2-v0.7.0.json` + `releases/*-ALT-malisx2-v0.7.0.zip` (di telefon). Pembetulan: log Valhall 14 Dis `s564adafc16b0` = 0.7.0 asal, bukan build Valhall.

- 4.3-V2d: Valhall Native + pakej ValkyrieVK `…-ALT-malisx2-0.7.0-valhall-fix-v4` → readiness LULUS semua (AHB alias). Pembungkusan kita diterima Valhall. Kesimpulan skop: pakej malisx2 hanya sesuai untuk Valhall Native di antara host berasaskan Peanuts; Peanuts Native tiada draw. Bukti `/workspaces/ValkryieVK/logs/phase4/4.3-V2d-readiness-valhallfix-valkyrie-20261215T081418Z/`.

- 4.3-V2 **LULUS**: Valhall Native + `…-ALT-malisx2-0.7.0-valhall-fix-v4` → lancar & main FC 27, 15 min, frame 4693, tiada crash, 20.9 fps purata. Prewarm pertama 676 s (~11 min). Bukti `logs/phase4/4.3-V2-valhall-valhallfix-20261215T083052Z/`.
- README.md: amaran keserasian per-app ditambah (permintaan pengguna) + status projek dikemas kini (lalai faux123, ujian satu telefon).

- Laporan pengguna: glitch faux123 dalam Peanuts Native, MaliPeanutGPT, Valhall Native. Log: Peanuts (F1) & Valhall (12 Dis) ada; MaliPeanutGPT tiada log sejak 11 Dis. Petunjuk 4.6: glitch juga dengan driver sistem ARM (V1) → kemungkinan host/profil game, bukan faux123. Perlu tahu: ada glitch sama dengan malisx2 di Valhall?
- Keputusan pengguna 2026-12-15: sasaran utama Valhall Native; faux123 diabaikan (glitch = warna kelabu pada grafik, bukan model pemain); padam fail tidak penting (disk 98%). Dipadam: zip NDK (705 MB, sudah diekstrak), salinan video V1 (644 MB, asal masih di telefon), APK `.work/apks` (261 MB). Senarai: `logs/phase4/deleted-local-copies.txt`.

- 4.3-D1 **LULUS**: Valhall Native + pakej LALAI `ValkyrieVK-MaliG57-Switch-Peanuts` (Valhall Fix v4) → lancar & main FC 27, 13 min, frame 4659, tiada crash, 18.1 fps purata. Prewarm 559.6 s (cache baharu kerana nama driver baharu; cache 11.6 MB ditulis). Bukti `logs/phase4/4.3-D1-valhall-default-20261215T085507Z/`.

- 2026-12-15: GitHub **v0.1.0** diterbitkan sebagai pre-release, kemudian ditukar ke keluaran penuh "latest" (arahan pengguna); tajuk "ValkyrieVK 0.1.0 (experimental)": https://github.com/HaziqDanish211/ValkryieVK/releases/tag/v0.1.0 — 28 pakej teruji/ALT + 4 `*-LOCAL-NO-KBASE-TEST.zip` (binaan Mesa 26.3.1 kita, ujian loader sahaja, tiada kbase) + `release-sha256.txt`. Tag `v0.1.0`. Dua aset dimuat turun semula & checksum OK.

## Langkah Seterusnya
1. Semua fasa 0–6 siap. Keluaran 0.1.0 = eksperimen, satu telefon.
2. Pilihan terbuka: `DM_FPS_TARGET=30` (belum diuji); uji Vita3K/Eden/Winlator; MaliPeanutGPT; peranti kedua; sesi >15 min; ujian semula selepas binaan deterministik.
3. Pantau upstream (malisx2, valhall-native, Mesa 26.3.x) — lihat `docs/phase-6-release.md`.

## Audit Permintaan G1–G3 (2026-12-15)
- Audit dan pelan implementasi: [`docs/g1-g3-implementation-plan.md`](docs/g1-g3-implementation-plan.md). Status: penyelidikan/pelan sahaja; tiada kod G1–G3 dijana atau disepadukan.
- Arahan Mesa dalam checkout aktif dan `docs/drivers/panfrost.rst` melarang ejen AI mengubah `src/panfrost`; permintaan untuk membuang sekatan dalaman tidak mengatasi polisi upstream. Patch G1–G3 perlu ditulis manusia; AI boleh membantu analisis, semakan, build dan ujian.
- Checkout aktif `.work/mesa-valkyrie` kini pada `50922cf618e2747a4de0b0e40e9a7c03327a49fd` (26.3.1 + 0001), berbeza daripada hash lama yang dicatat di atas. Mesa 27 tiada dalam checkout atau build tempatan; target versi/commit perlu dipinkan sebelum build baharu.
- G3 merangkumi dua API berbeza: `util_sync_provider` wajib untuk `pan_kmod_dev_init()`, dan `vk_sync_type` untuk semantik Vulkan. Rujukan CPU sync kbase sahaja tidak menyelesaikan keperluan provider kmod.
- `CLAUDE.md` dikemas kini kepada mod autonomi maksimum untuk kerja yang dibenarkan, dengan larangan upstream Panfrost dikekalkan. Tiada kod G1–G3 atau build baharu dibuat dalam kemas kini arahan ini.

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

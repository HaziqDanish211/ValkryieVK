# Release records (Phase 6.1)

What every ValkyrieVK package contains, where its driver comes from, how to
rebuild it, and how far it was tested. Generated 2026-12-15 from
`profiles/drivers/*.json`, the `PROVENANCE.json` inside each zip, and
`logs/release-sha256.txt`.

## Build

ValkyrieVK compiles nothing for these packages. It verifies and repackages
unmodified third-party drivers.

| Item | Value |
|---|---|
| Command | `scripts/package_drivers.sh` (default) and `scripts/package_drivers.sh --driver-source <id>` |
| Inputs | archives under `mesa/releases/…` (in git), each checked against `archiveSha256` and per-file hashes before use |
| Checks | NDK r30 `llvm-nm` / `llvm-objdump` (in `.tools/android-ndk-r30`): Vulkan HAL `HMI` and `vk_icd*` exports, `NEEDED` libraries, `/dev/mali` (kbase) present |
| Toolchain | Python 3.14, Info-ZIP-compatible `zipfile`; no compiler |
| Determinism | entries sorted, timestamps fixed at 1980-01-01, mode 0644, deflate level 9. Two full rebuilds on 2026-12-15 gave identical SHA-256 for all 28 zips |
| Hashes | `logs/release-sha256.txt` |

## Evidence levels

| Level | Meaning |
|---|---|
| plays | launched a game and played it, logged session, no crash |
| readiness | the emulator's readiness check passed; no game session |
| init | Vulkan initialized in the emulator; the game did not work |
| fails | hangs or crashes |
| untested | built only |

## Test device

Only one: Samsung Galaxy A07 5G **SM-A076B**, MediaTek MT6835, Mali-G57 MC2
(`0x90930010`), Android 17 (API 37), kernel `6.18.21-android17-5-pe204580-abogkiA076BXXU5CZJ5-4k`,
not rooted, system Vulkan `vulkan.mali.so` r56p0 (SHA-256 `c9e12d1a…f1ad`).
Record: `profiles/devices/samsung-sm-a076b-mt6835.json`.

Emulators used: Valhall Native 2.1.0 (`dev.nxnative.android.mali`), Peanuts
Native 0.1.11 (`dev.nxnative.android.peanuts`). Game: EA SPORTS FC 27,
update 1.8d.f570. Not tested: MaliPeanutGPT CP2, Eden, Vita3K-Plus, Winlator, ARMSX2.

## Packages

Since 2026-12-15 only the **default** zips are released. The other sections
are kept as records; their zips were removed and can be rebuilt byte-identically
with `scripts/package_drivers.sh --driver-source <id>` (hashes below).

### MaliSX2 0.7.0 (Valhall Fix v4), as shipped with Valhall Native v2.1.0 — **default**

- Source record: `profiles/drivers/malisx2-0.7.0-valhall-fix-v4.json`; upstream https://github.com/NeeKinG-bot/valhall-native/releases/tag/v2.1.0
- Source commit: `65a6e6c6959aa2ad3aa2bbea59c636753eb85f91`; archive `mesa/releases/NeeKinG-bot/valhall-native-v2.1.0/malisx2-0.7.0-valhall-fix-v4.zip` (SHA-256 `a9aeae64e92c940bd7f868f204cd41a79022e603e29748a3f86c037c42438119`)
- Library `libvulkan_malisx2.so` SHA-256 `d54412b13cfa4ed22506eb0db02c4f5cd9b4cac6ee6f6fa6ce436159bce173c0`; NEEDED liblog.so, libm.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: **Plays** FC 27 in Valhall Native 2.1.0 (4.3-V2, 4.3-D1, 5.2-P1; 3 sessions, no crash). Draws nothing in Peanuts Native.

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-malisx2-0.7.0-valhall-fix-v4.zip` | `3727182324d00b801f390e9ec65991b922bc3609ea8bcab4d4e4e3c1c67c86ed` |
| `ValkyrieVK-MaliG57-MaliSX2.zip` | `d139eb12d7c523c7071da7962c9f79a0cfbd20c3547d3c51baf576fd2aa43f8d` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4.zip` | `3766565f69f64003893d1c81c753fe7e42ec9a5fda54c64894aba2cc2544384b` |
| `ValkyrieVK-MaliG57-Switch-Peanuts.zip` | `3f651ffc4cd0d1c11612416a394ba63de2de5ed4962fd0458029f4e547bd7890` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-malisx2-0.7.0-valhall-fix-v4.zip` | `e035a24ed08db9e70ee3b90544db5224d518fc3f120f539bcf3d8b5365c8afb9` |
| `ValkyrieVK-MaliG57-Vita3K.zip` | `fcd2d9ac88b899cca8a9e6cc21f07ad20c347f0f11c81183127686bd054b422d` |
| `ValkyrieVK-MaliG57-Winlator-ALT-malisx2-0.7.0-valhall-fix-v4.zip` | `0ec9ac3a5d91866f0b34b7d114f6c10d584626c8fd46a0f313952c270ad604f8` |
| `ValkyrieVK-MaliG57-Winlator.zip` | `942f365099bd89ce9de4ace04cf069e323ab1520ca2670a01d6e58c5fb75a506` |

### PanVK faux123 universal v2.0.0 (faux123)

- Source record: `profiles/drivers/faux123-universal-v2.0.0.json`; upstream https://github.com/faux123/panvk-faux123-driver-rg556/releases/tag/v2.0.0
- Source commit: `59ba7584074e0917cfeed9b35e7bfbab7bffb7e0`; archive `mesa/releases/faux123/v2.0.0/panvk_faux123_universal_v2.0.0.adpkg.zip` (SHA-256 `8f22191c20683d75e83bcd975a9263e1d24467a8ae8cc29df7d6b946ef425f1b`)
- Library `libvulkan_panfrost.so` SHA-256 `31fdc15e5a8becd21e813bcd363eec4fcb50efc7f9df957149b696e72a6b15ba`; NEEDED liblog.so, libnativewindow.so, libsync.so, libm.so, libz.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: Plays FC 27 in Peanuts Native (4.3-F1) with a grey-colour graphics glitch; not pursued.

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-faux123-universal-v2.0.0.zip` | `a8050a5cabd6b199e27404988f2565c1edcadc3f21f9b019669bb8d9ee41f95b` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-faux123-universal-v2.0.0.zip` | `02378f81450fdb477879476c08e98161940b44ee82fb5071d2dc6b02bf2da525` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-faux123-universal-v2.0.0.zip` | `791a49db9f83d4443f7e73369d1e0fa7ff5f2fa704145237cdcb428964b9d263` |
| `ValkyrieVK-MaliG57-Winlator-ALT-faux123-universal-v2.0.0.zip` | `94a3c84905c811de17d81d74c60ded2216979ac2a0f493ebc074cbd892dfe2df` |

### malisx2 0.7.0 (bmdhacks/malisx2, clean-room kbase Vulkan driver)

- Source record: `profiles/drivers/malisx2-v0.7.0.json`; upstream https://github.com/bmdhacks/malisx2/releases/tag/v0.7.0
- Source commit: `7ff78affed53397fa66ff4599735129cad2083b7`; archive `mesa/releases/bmdhacks/malisx2/v0.7.0/malisx2-0.7.0-7ff78affed.zip` (SHA-256 `34d98310f1ab69f9f858ed77fe2e716c843065e01259e39b9e297def258cf031`)
- Library `libvulkan_malisx2.so` SHA-256 `891d84bd02383857c7e78e7ee8c9b1a762b5ea93794aea2363d9a45ff8608346`; NEEDED liblog.so, libm.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: Readiness passes in Valhall Native (original zip, 4.3-V2a); ValkyrieVK package not run.

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-malisx2-v0.7.0.zip` | `9360dacf0254ebee524117fa7adb0412be5a5feafa5b06c01732190eb506d962` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-v0.7.0.zip` | `bedd7e8b08dc02c4ed0aa85ca1a23131b1a5e29f42726cc12b1671695764b26f` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-malisx2-v0.7.0.zip` | `df1dcc4fdd30189db08f4f4a4b3453b9c1916c44cd11fa95974f4fa979683c46` |
| `ValkyrieVK-MaliG57-Winlator-ALT-malisx2-v0.7.0.zip` | `91ab6e0ef4153294c3994eae7154ffa7187817cd4fb31060fb20c7232f25f397` |

### malisx2 0.7.1 (bmdhacks/malisx2, clean-room kbase Vulkan driver)

- Source record: `profiles/drivers/malisx2-v0.7.1.json`; upstream https://github.com/bmdhacks/malisx2/releases/tag/v0.7.1
- Source commit: `11f03ca291aa19fe2c26e88abe80a50e3ba20859`; archive `mesa/releases/bmdhacks/malisx2/v0.7.1/malisx2-0.7.1-11f03ca291.zip` (SHA-256 `0bbaebb4cad149abd194b0d285d9f9c5f938294a08121544124bda1ef172162f`)
- Library `libvulkan_malisx2.so` SHA-256 `005dc1ea09c1699afcf742049bfcb394f7b1973b08015d190fb33ed6fe377e99`; NEEDED liblog.so, libm.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: Initializes in Peanuts Native, draws nothing (4.2-M1). Not run in Valhall Native.

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-malisx2-v0.7.1.zip` | `0c6a1f2d19e02a700045aea5fd7d55c7929a53c97d2fd82ac0023d8608f5b022` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-v0.7.1.zip` | `2bad8568984149d949c2c60f3a240ee546468965bf80fdd483072a1be6da8aa5` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-malisx2-v0.7.1.zip` | `faf2649b28be4060e02a7b9a726daf1329723f69b3e4be1267ea7128ed6baedd` |
| `ValkyrieVK-MaliG57-Winlator-ALT-malisx2-v0.7.1.zip` | `26fb7a661a65c56f2c865524c5d4f597271bec6132d765a11fd7e5d001092cab` |

### Mesa PanVK-kbase 26.3.1 build 122i (zenithblue-oss)

- Source record: `profiles/drivers/zenithblue-v26.3.1.json`; upstream https://github.com/zenithblue-oss/panvk-kbase-android/releases/tag/panvk-kbase-v26.3.1
- Source commit: `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc`; archive `mesa/releases/zenithblue-oss/panvk-kbase-v26.3.1/Mesa-PanVK-Android-v26.3.1-795ca7ff-adrenotools.zip` (SHA-256 `7e2e9987bbebefb06f52b2570e61e6208503d4d3a10a395b97aea9b6e1fad9e4`)
- Library `libvulkan_panfrost.so` SHA-256 `62c2b3f98ca987d5ab50b6f01e2d2c1c5b3ee995fe93666aa5da9415f65c3348`; NEEDED liblog.so, libnativewindow.so, libsync.so, libm.so, libz.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: **Fails**: hangs at loading in Peanuts Native and Valhall Native (4.2-Z1).

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-zenithblue-v26.3.1.zip` | `784b8541c1b4dab0b21ea62e8fb42cda72424a76d47cfd47c501fd2f68f87d0a` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-zenithblue-v26.3.1.zip` | `85099b5d218e08a805cb0fd53a03cccdb617d3fc2f446e27c02e2dda3888b03f` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-zenithblue-v26.3.1.zip` | `9c73134cd9b77b845a5ab0e5fe304d2ea33524ccde457ac1518ff146c1d62385` |
| `ValkyrieVK-MaliG57-Winlator-ALT-zenithblue-v26.3.1.zip` | `4eff8f56348fbeae33259e6fb43b2f8a828c3a9549900bf85a5b9c9174480801` |

### FourFectVK G57 v0.1.0-test9 (Noysz/panvk-g99-jm)

- Source record: `profiles/drivers/noysz-fourfectvk-test9.json`; upstream https://github.com/Noysz/panvk-g99-jm
- Source commit: `7f28e47db6e50215fbe2935cecaf048f23d6dbfb`; archive `mesa/releases/Noysz/fourfectvk-g57-v0.1.0-test9/FourFectVK-G57-v0.1.0-test9.zip` (SHA-256 `492816fb6872c1ce6916017d9c2793c8bfcc67d71cb23926b2813ad40dd81755`)
- Library `libvulkan_panfrost.so` SHA-256 `595981cc9ec21f0b667a4127e6b31bb9a03c8d2aa4278b04a7daefff4f3dcf4e`; NEEDED libhardware.so, libnativewindow.so, libdrm.so, libm.so, libz.so.1, libc++_shared.so, libdl.so, libc.so
- Modified by ValkyrieVK: no. Evidence on SM-A076B: **Fails**: crashes in the driver (`panvk_v9_CmdClearDepthStencilImage`) in both hosts.

| Zip | SHA-256 |
|---|---|
| `ValkyrieVK-MaliG57-MaliSX2-ALT-noysz-fourfectvk-test9.zip` | `492ec82df1566e9334c8795f59016d7b3a98ada56f5319b501dafda1c15a3686` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-noysz-fourfectvk-test9.zip` | `cabd2a80bf6ebd91154e9ab7a84c4ac0c7e305c2e3c1ff798f715f01c67ff70b` |
| `ValkyrieVK-MaliG57-Vita3K-ALT-noysz-fourfectvk-test9.zip` | `0a052c6581c2f07a85491c500cce07c6047884d15dbdecca3bc1fdedaa8a0f16` |
| `ValkyrieVK-MaliG57-Winlator-ALT-noysz-fourfectvk-test9.zip` | `a189eb11337788a0223ecc1cabb94261e1aa79ff9d3d9cb17a8ba3fd79e266ea` |

## Not released

- FristOneRR v1.2.0-beta: `minApi` 36; needs `libdrm.so`, `libzstd.so.1`, `libc++_shared.so`, none bundled.
- JimVulkan v1.3.0: no Mali v9 support in its Mesa 26 line.
- Local Mesa 26.3.1 builds (`*-LOCAL-*`): loader tests only; upstream Mesa 26.3.1 has no Mali v9 kbase backend.

## ValkyrieVK's own Mesa 26.3.1 build (loader test only; removed from the release 2026-12-15)

- Source: Mesa tag `mesa-26.3.1` (`fec8830e9c94b1d67f3d8469467d5529fb2978cd`) plus
  `patches/valkyrie/series` (0001: export the Android ICD entry points; outside
  `src/panfrost`). Tree: `.work/mesa-valkyrie`, from `scripts/prepare-valkyrie-tree.sh`.
- Build: `scripts/build-mesa-android-api35.sh --tree valkyrie` (NDK r30, API 35),
  rebuilt 2026-12-15, exit 0, no compile errors.
- Library: `libvulkan_panfrost.so` SHA-256 `938710c1da8af536d658e52b4922426368843410dcd15a5b91c796755b219603`;
  exports `HMI` and three `vk_icd*`; **no `/dev/mali` kbase backend**. The library
  hash differs from the Phase 3 build (`1ea6a425…`); the compiler output is not
  byte-reproducible across rebuilds, the zips around a given library are.
- Packages: `*-LOCAL-NO-KBASE-TEST.zip` (`scripts/package_drivers.sh --local-build
  --allow-no-kbase --out-dir …`), hashes in `logs/release-sha256-local.txt`. Not kept
  in `releases/`; attached to the GitHub pre-release only.
- Evidence level: **untested on device; cannot find a Mali-G57** (Mesa 26.3.1 has
  no kbase, no PanVK v9 JM and no kbase sync provider; these G1–G3 pieces must be
  written by a human under Mesa's Panfrost policy).

## Release 0.2.0 (2026-12-15)

- Default driver: malisx2 0.7.1 + Valhall fix, built by ValkyrieVK.
  - Source: bmdhacks/malisx2 `v0.7.1` (`11f03ca291aa19fe2c26e88abe80a50e3ba20859`)
    + cherry-pick of NeeKinG-bot `65a6e6c6959aa2ad3aa2bbea59c636753eb85f91`
    (branch `valhall-afbc-astc-gpl`), applied without conflicts; Mesa sources from
    bmdhacks/armsx2-turnip `2b7d7b56958ec5d5eecf30ca49df443085645fd1`, unmodified.
  - Build: `scripts/build-malisx2-valhall.sh` (NDK r30, API 29, rustc 1.100.1,
    bindgen 0.71.1, meson 1.12.1); 840/840, exit 0; repeated from a fresh clone.
  - Library: `libvulkan_malisx2.so` (stripped) SHA-256
    `728f8b43f8f4ae532f0259b44a093cef4fcbccc3ecaabb345adddedb99c27bd8`; exports `HMI` and
    three `vk_icd*`; NEEDED liblog, libm, libdl, libc.
  - Profile: `profiles/drivers/malisx2-0.7.1-valhall-valkyrievk.json`.
- Fallback: MaliSX2 0.7.0 Valhall Fix v4 (the 0.1.0 default), unmodified.
- Packaging: `scripts/package_drivers.sh` (default) and `--driver-source
  malisx2-0.7.0-valhall-fix-v4`; `meta.json` packageVersion `0.2.0`; two runs give
  identical bytes. Release hashes: `logs/release-sha256-v0.2.0.txt`.
- Evidence level: **one session on one device** (MV1, Valhall Native 2.1.0, FC 27,
  815 s, no crash, prewarm 213.3 s vs 559.6 s for the fallback, same frame rate).
  Winlator, Vita3K and ARMSX2 profiles are untested.

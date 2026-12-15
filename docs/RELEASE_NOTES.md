# ValkyrieVK release notes

## 0.2.0 — 2026-12-15 (experimental)

**Maturity: experimental.** Same scope as 0.1.0: one phone (Samsung
SM-A076B, Mali-G57 MC2, Android 17), one game (EA SPORTS FC 27), one
session with the new default driver.

### Changes in this release
- New default driver: **malisx2 0.7.1 + Valhall fix**, built by ValkyrieVK.
  It is bmdhacks/malisx2 v0.7.1 with NeeKinG-bot's commit `65a6e6c`
  (`VK_EXT_graphics_pipeline_library`, `VK_EXT_astc_decode_mode`, AFBC for
  v10+) cherry-picked on top. The cherry-pick applies cleanly; ValkyrieVK
  wrote no driver code. Build script: `scripts/build-malisx2-valhall.sh`
  (NDK r30). Library SHA-256 `728f8b43f8f4ae532f0259b44a093cef4fcbccc3ecaabb345adddedb99c27bd8`.
- The 0.1.0 default, **MaliSX2 0.7.0 Valhall Fix v4**, is kept as an
  alternative: `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4.zip`.
- Package version in `meta.json` is now `0.2.0`.

### Result on the test phone (Valhall Native 2.1.0, FC 27)
| | 0.1.0 default (Valhall Fix v4) | 0.2.0 default (0.7.1 + Valhall fix) |
|---|---|---|
| Crash | none | none (815 s, frame 10509) |
| First-start shader build (731 pipelines) | 559.6 s | **213.3 s** |
| fps median / app average | 12.9 / 18.1 | 13.4 / 18.0 |
| GPU busy p50 | 44.7 ms | 44.4 ms |

The frame rate is unchanged (the GPU is the limit); the first start is
about 62 % shorter. Evidence: `logs/phase4/5.x-MV1-malisx2-071-valhall-20261215T121351Z/`.

### Known limitations
Those of 0.1.0 apply, except the first shader build now takes about
3–4 minutes. Upstream Peanuts Native still draws nothing with malisx2.
A new driver name starts a new shader cache.

## 0.1.0 — 2026-12-15 (experimental)

**Maturity: experimental.** Tested on one phone (Samsung SM-A076B,
Mali-G57 MC2, Android 17) with one game (EA SPORTS FC 27). Not stable, and
not validated for any other device. See [release records](release-records.md)
for exactly what was tested and [installation](INSTALL.md) before use.

### What ValkyrieVK is
A testing and packaging project. Each package is an Adrenotools-style zip
(`meta.json` + Vulkan driver library) carrying an **unmodified third-party**
Mali-G57 Vulkan driver, with its licenses and a `PROVENANCE.json`.
ValkyrieVK writes no driver code: Mesa's Panfrost policy reserves that code
for human authors.

### Changes in this release
- Default driver: **MaliSX2 0.7.0 Valhall Fix v4** (as shipped with Valhall
  Native v2.1.0). It plays FC 27 in **Valhall Native 2.1.0**, the primary
  target app.
- Only the default driver is released. The alternative packages (malisx2
  0.7.0 and 0.7.1, PanVK faux123, Zenithblue, Noysz) and the loader-test
  builds of ValkyrieVK's own Mesa were removed on 2026-12-15: none of them
  plays without a problem on the test phone. The table below keeps their
  results.
- Four profiles per driver: `Switch-Peanuts`, `Winlator`, `Vita3K`,
  `MaliSX2`. They hold the same driver and differ only in name and
  metadata.
- Packages are now built deterministically: a rebuild gives byte-identical
  zips (`logs/release-sha256.txt`).

### Results on the test phone
| Package | Valhall Native 2.1.0 | Peanuts Native 0.1.11 |
|---|---|---|
| Default (MaliSX2 Valhall Fix v4) | plays, 12–18 fps, 3 sessions without a crash | starts, draws nothing |
| faux123 | not run as a ValkyrieVK package | plays, grey-colour glitch |
| malisx2 0.7.0 / 0.7.1 | readiness passes (0.7.0) | starts, draws nothing |
| Zenithblue | hangs at loading | hangs at loading |
| Noysz | crashes | crashes |

### Known limitations
- One device, one game. Other Mali-G57 phones, kernels and firmware are
  untested.
- MaliSX2 needs an app that supplies guest-address memory itself (Valhall
  Native does; upstream Peanuts Native does not).
- FC 27 is GPU-limited at 12–18 fps; 60 fps is already unlocked by the app
  but not reached; below 60 fps the game may run in slow motion. Crowd and
  texture detail cannot be lowered from the emulator.
- The first start with a driver takes 9–11 minutes to build shaders.
- Winlator, Vita3K, ARMSX2, Eden and MaliPeanutGPT are untested.

### Third-party attribution
| Driver | Authors | License |
|---|---|---|
| MaliSX2 0.7.0 Valhall Fix v4 | bmdhacks / ARMSX2 (malisx2); Valhall Fix v4 by NeeKinG-bot (branch `valhall-afbc-astc-gpl`, "GPL" = graphics pipeline library) | MIT |
| malisx2 0.7.0, 0.7.1 | bmdhacks / ARMSX2 | MIT |
| PanVK faux123 universal v2.0.0 | faux123, based on Mesa | MIT, Mesa licenses |
| PanVK-kbase 26.3.1 build 122i | zenithblue-oss, based on Mesa | MIT, GPL-2.0 with Linux-syscall-note (headers), Mesa licenses |
| FourFectVK test9 | Noysz, based on Mesa; bundles libdrm, libc++, zlib | Mesa (MIT), libdrm, libc++ (NCSA, as bundled), zlib — license files included |

Each zip includes the license files listed in its `profiles/drivers/*.json`
record. Mesa is © its contributors; see `LICENSE-Mesa.rst` in each zip.

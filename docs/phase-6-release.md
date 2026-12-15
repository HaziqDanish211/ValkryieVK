# Phase 6 — Releases and compatibility (opened 2026-12-15 by the user)

## 6.1 Build and device records
[release-records.md](release-records.md). Packaging made deterministic
(`scripts/package_drivers.py`: sorted entries, fixed 1980-01-01 timestamps,
mode 0644, deflate 9). Two full rebuilds on 2026-12-15 gave identical
SHA-256 for all 28 zips; every library hash equals its driver record. The
default zip's file list and `meta.json` are unchanged from the tested build.
Canonical hashes: `logs/release-sha256.txt` (older hash files marked
superseded). The rebuilt default zip was pushed to the phone's `Download/`
(SHA `3f651ffc…7890`, matches).

## 6.2 Release notes and notices
[RELEASE_NOTES.md](RELEASE_NOTES.md), version 0.1.0, experimental. License
check: the Valhall Fix v4 source branch `valhall-afbc-astc-gpl`
(NeeKinG-bot/malisx2, commit `65a6e6c6`) is MIT; "GPL" there names
`VK_EXT_graphics_pipeline_library`. Packages carry no separate NOTICE file;
attribution is in `meta.json`, `PROVENANCE.json`, the license files and the
release notes.

## 6.3 Installation and rollback
[INSTALL.md](INSTALL.md).

## 6.4 Regression matrix
The user did not run new game sessions in Phase 6. The matrix below is the
latest recorded result per package; the rebuilt packages hold the same
library bytes (checked), so these results apply to them. A device check was
run on 2026-12-15 by ADB without playing: Valhall Native's latest readiness
file (17:14) shows `driver.custom=ValkyrieVK-MaliG57-Switch-Peanuts`,
`driver.info=v1.r44p1-malisx2.0.7.0.s29156aed4552`, `memory.ahbAlias=1`.

| Package (library SHA-256) | Valhall Native 2.1.0 | Peanuts Native 0.1.11 | Last run |
|---|---|---|---|
| Default, MaliSX2 Valhall Fix v4 (`d54412b1…`) | plays (3/3) | init, no draws (same driver family, 4.2-M1) | 5.2-P1, 2026-12-15 17:14 |
| faux123 (`31fdc15e…`) | pre-Phase-4 log only | plays, glitch | 4.3-F1 |
| malisx2 0.7.0 (`891d84bd…`) | readiness (original zip) | — | 4.3-V2a |
| malisx2 0.7.1 (`005dc1ea…`) | — | init, no draws | 4.2-M1 |
| Zenithblue (`62c2b3f9…`) | hangs | hangs | 4.2-Z1 |
| Noysz (`595981cc…`) | crashes | crashes | pre-4.1 |

Not described as stable: one device, few sessions, no run after the
rebuild.

## 6.5 Reports and upstream updates (checked 2026-12-15)
Report guide: [REPORTING.md](REPORTING.md).

| Upstream | Pinned | Latest | Action |
|---|---|---|---|
| bmdhacks/malisx2 | v0.7.1 | v0.7.1 | none |
| NeeKinG-bot/valhall-native (Valhall Fix v4) | v2.1.0 | v2.1.0 | none |
| faux123/panvk-faux123-driver-rg556 | v2.0.0 | v2.0.0 | none |
| zenithblue-oss/panvk-kbase-android | v26.3.1 | v26.3.1 | none |
| Noysz/panvk-g99-jm | test9 | test9 | none |
| Mesa (baseline) | 26.3.1 | **26.3.2** (`959338a3`, 2026-12-09) | recorded below |

Mesa 26.3.1 → 26.3.2: 210 commits, 239 files; 10 files under
`src/panfrost/`. PanVK/Panfrost fixes include "panvk: fix consecutive IUB
updates", "panvk: fix copy descriptors for CombinedImageSampler", "panvk:
hash immutable sampler descriptor count in layouts", "pan: avoid 0/0 with
null texel buffer sizes", and two CSF (v10+) fixes. Upstream Mesa still has
no Mali v9 kbase backend, so 26.3.2 cannot be packaged for Mali-G57 on
Android; the fixes matter only if a PanVK-based third-party driver rebases
on it. The pinned baseline stays 26.3.1. The default driver (MaliSX2) is not
Mesa-based. Nothing was sent to the Mesa project.

## Release trimmed (2026-12-15, user request)
Only packages that run are kept. Removed from `releases/` and from the
GitHub release v0.1.0: all `*-ALT-*` zips (faux123: glitch; malisx2 0.7.0 /
0.7.1: draw nothing in Peanuts Native, not played in Valhall Native;
Zenithblue: hangs; Noysz: crashes; Valhall Fix v4 ALT: duplicate of the
default) and the four `*-LOCAL-NO-KBASE-TEST.zip` (cannot find the GPU).
Kept: the four default zips (MaliSX2 0.7.0 Valhall Fix v4). Driver records
in `profiles/drivers/` stay, so every removed zip can be rebuilt
byte-identically with `scripts/package_drivers.sh --driver-source <id>`.

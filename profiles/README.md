# ValkyrieVK profiles

Phase 3.3 boundary between the shared driver path and device or emulator data.

## Rules

1. **One driver per release run.** Every package carries the same
   `libvulkan_panfrost.so`, chosen from [`drivers/`](drivers/README.md)
   (default since 2026-12-15: MaliSX2 0.7.0 Valhall Fix v4 for Valhall Native, unmodified; faux123, Zenithblue, Noysz and malisx2 0.7.0/0.7.1 are alternatives).
   `patches/valkyrie/` remains for ValkyrieVK's own loader-test builds.
2. **Device profiles (`devices/`) are data, not code.** They record the GPU ID,
   kbase UAPI, kernel and evidence level for a candidate device. A device
   quirk may be added to `quirks` only with a named source, a reproducible
   failure on that device, and a runtime gate (GPU ID or kbase version check,
   or driconf). Never key a quirk on the marketing name "G57" alone, and never
   spoof IDs.
3. **Emulator profiles (`emulators/`) are packaging only.** They choose the
   `.zip` name, Adrenotools `meta.json` text and target list. If an emulator
   ever needs a driver behaviour change, use Mesa driconf
   (`driconf`, an `<application>` entry matched by executable/engine name) so
   the shared driver path stays unchanged. Emulator code paths compiled into
   the driver are not allowed.
4. **Evidence levels:** `source-reported` → `build-tested` →
   `initialization-tested` → `workload-tested`. Only ValkyrieVK's own recorded
   results may raise a level.

## Files

| Path | Kind | Used by |
|---|---|---|
| `devices/lenovo-tb336fu-mt6835.json` | Device data | Phase 4 test matrix |
| `devices/infinix-x6853-mt6789.json` | Device data | Phase 4 test matrix |
| `devices/mt6835-generic.json` | SoC-level data | Phase 4 test matrix |
| `devices/samsung-sm-a076b-mt6835.json` | Device data (ADB-observed) | Phase 4 test device |
| `emulators/switch-peanuts.json` | Package (primary) | `scripts/package_drivers.sh` |
| `emulators/winlator.json` | Package (secondary) | `scripts/package_drivers.sh` |
| `emulators/vita3k.json` | Package (secondary) | `scripts/package_drivers.sh` |
| `emulators/malisx2.json` | Package (secondary) | `scripts/package_drivers.sh` |

All profiles are currently `unverified`/`source-reported`.

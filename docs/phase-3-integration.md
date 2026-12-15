# Phase 3 — Mali-G57 integration record

**Record date:** 2026-12-15
**Baseline:** Mesa `mesa-26.3.1` (`fec8830e9c94b1d67f3d8469467d5529fb2978cd`)
**Status:** 3.1, 3.2, 3.3 and 3.6 complete. 3.4 and 3.5 partial: the build
infrastructure and common changes are built, but **G57 support is not yet
integrated** (see G1/G2). The Phase 3 exit gate ("the driver builds with the
G57 changes") is **not met**.

No result in this document is a device runtime result. This workspace has no
Mali device; there is no Phase 4 evidence.

---

## 3.1 — Baseline trace and reference comparison

### Upstream PanVK initialization on Mesa 26.3.1

| Step | Code (26.3.1) | Behaviour on an Android Mali-G57 phone |
|---|---|---|
| 1. Load | Android HAL `HMI` (`vulkan-android.sym` exports HMI only) | Loads through the HAL or Adrenotools. Loaders that `dlopen` the ICD and look up `vk_icdGetInstanceProcAddr` fail: the symbol is hidden. |
| 2. Instance | `panvk_CreateInstance` → `physical_devices.try_create_for_drm` (`vulkan/panvk_instance.c:257`) | Succeeds. |
| 3. Enumerate | `vk_instance.c:417` `drmGetDevices2()` → one call per DRM render node | **Stops here.** Android Mali phones use Arm's `mali_kbase` driver (`/dev/mali0`), which is not a DRM device. No render node, so no physical device. |
| 4. Open kmod | `pan_kmod_dev_create()` tries `panfrost`, `panthor` (and virtio); each backend matches its DRM driver name (`lib/kmod/pan_kmod.c:74`) | Not reached. 26.3.1 has no kbase backend. |
| 5. Model | `pan_get_model()`; G57 rows exist: `PAN_PROD_ID(9,0,1)` and `(9,0,3)` (`model/pan_model.c:89-92`) | The reported G57 ID `0x90930010` maps to `(9,0,3)`, so the model would be found. |
| 6. Arch gate | `panvk_physical_device.c:454` accepts v10/12/13; v6/7/11/14 need `PAN_I_WANT_A_BROKEN_VULKAN_DRIVER`; **v9 → "G57 not supported"** | v9 is rejected outright. |
| 7. Per-arch code | `vulkan/meson.build:145` builds only `[6, 7, 10, 11, 12, 13, 14]`; `jm_archs = [6, 7]`; `panvk_arch_dispatch` has no v9 case | No v9 PanVK code exists in the binary. |

Mesa's shared Panfrost libraries already build v9: `lib/meson.build:25` (genxml)
and `libpan/meson.build:14` include `9`, and the Gallium `panfrost` driver
supports v9 on the DRM `panfrost` kernel driver. Only the **PanVK layer** is
missing v9.

**Conclusion:** the baseline ICD cannot discover a Mali-G57 on Android, for two
independent reasons: (a) no kbase kernel backend, and (b) no PanVK v9 (JM)
backend.

### Baseline binary facts (Phase 1 ICD, SHA-256 `42a39658…a08c`)

- Exports: `HMI` only. No `vk_icd*` entry points.
- `NEEDED`: `libdrm.so libhardware.so liblog.so libnativewindow.so libsync.so
  libm.so libz.so libdl.so libc.so`. **libdrm.so is not bundled** and Android
  does not guarantee to provide it to apps.
- The four `releases/ValkyrieVK-MaliG57-*.zip` files created on 2026-12-15 by
  the previous `package_drivers.sh` contain **this unmodified baseline ICD**
  (same SHA-256). Their `meta.json` lacks the Adrenotools fields
  `schemaVersion` and `libraryName`. They are **not G57-capable** and should
  not be distributed or tested as G57 drivers. (`releases/*.zip` is
  Git-ignored; the files are local only.)

### Reference comparison

| Reference | Base | kbase backend | v9 JM PanVK | Packaging | Reproducibility finding (this phase) |
|---|---|---|---|---|---|
| zenithblue-oss/panvk-kbase-android `3c820086` | Mesa main `5a07217f` (26.3.0-devel) + patch series | `patches/kbase-common` (+ `files/kbase_kmod.c`, kbase UAPI headers) | `patches/jm-v9` 001–031 (002 = backend port, "from FristOneRR") | `meta.json` schemaVersion 1, `libraryName`, `minApi` 35; exports HMI + `vk_icd*` (app-loader/001) | **Not reproducible from the snapshot.** Applying the published families in the order of its own `prepare-rc5-tree.sh` to the downloaded `5a07217f` source: `csf/007` is malformed (line 1114) and 33 patches fail. jm-v9 depends on the csf/csf-v11 families. |
| FristOneRR-Admin/FristOneRR-Panvk-Source `efd07bab` (v1.2.0-beta) | Full Mesa tree, `VERSION` 26.3.0-devel | In tree (`lib/kmod/kbase_kmod.c`, 2,674 lines) | In tree (`jm_archs = [6, 7, 9]`, builds `[6, 7, 9]` only) | Release zip: meta OK, exports HMI + `vk_icd*`, needs system `libdrm.so` | The fork says its work "sits on top of upstream `e24dc5bd1e7`", but that commit is 26.2.0-devel (2026-05-29), and 2,575 files outside panfrost differ from it. The real merge base is **not recorded**, so a clean fork-only diff cannot be extracted. |
| Noysz/panvk-g99-jm `7f28e47d` (test9) | Patch stack on 26.3.0-devel | Yes (patches) | Yes, G57 MC2 / G99 | Zip bundles `libdrm.so`, `libc++_shared.so`, license files; minApi 29 | Prerelease, explicitly not conformant. Not re-applied in this phase. |
| JimVulkan/mali-panvk `fb3b49d0` (v1.3.0) | 26.3.0-devel | Yes | **No** (`jm_archs = [6, 7]`; builds `[6,7,10,12,13,14]`) | — | Mesa-26 line is Bifrost-only; its G57 work is Mesa 27. |
| bmdhacks/malisx2 `11f03ca2` (v0.7.1) | Standalone | Own kbase Vulkan implementation | Not PanVK | — | Different architecture; comparison only. |

### Porting trial: Zenithblue `kbase-common` onto 26.3.1

These are scratch trials; nothing from them is committed.

- With `git apply` (exact): 4/10 patches fail.
- With GNU `patch -F3`: 4 hunks are rejected (`pan_kmod.c` ×3,
  `pan_kmod.h` ×1, `csf/panvk_cmd_buffer.h`, `panvk_vX_physical_device.c`).
  Many others apply only with fuzz 2–3 and need line-by-line review.
- **Blocking API drift:** in 26.3.1, `pan_kmod_ops.dev_create(fd, flags,
  allocator)` must identify its own kernel driver (each backend is tried in
  turn), and `pan_kmod_dev_init()` **requires a `struct util_sync_provider`**.
  All syncobj operations go through `dev->sync_ops`
  (`pan_kmod.h:1113-1184`). The reference kbase backend predates this. It
  uses `dev_create(fd, flags, driver, allocator)`, calls
  `pan_kmod_dev_init()` without a sync provider, and implements no syncobj
  API. kbase has no DRM syncobjs, so a kbase `util_sync_provider` (binary and
  timeline syncs, sync_file import/export) must be designed for 26.3.1.

---

## 3.2 — Gap list

Priority: Peanuts Native, Peanuts Native Mali, Valhall Native, Switch
emulators (all via Adrenotools custom-driver loading), then Winlator, Vita3K
and MaliSX2.

| ID | Gap | Tied to | Affects | Severity | Status |
|---|---|---|---|---|---|
| G1 | No `mali_kbase` kmod backend; Android G57 is never enumerated | Trace step 3–4; all Android G57 device profiles use `mali_kbase` | All targets | Blocker | Open. Port plan below. |
| G2 | No PanVK v9 (Valhall JM) backend: v9 not built, not dispatched, rejected at arch gate | Trace steps 6–7; `vulkan/meson.build:145`, `panvk_physical_device.c:454` | All targets | Blocker | Open. Depends on G1 for testing. |
| G3 | kbase sync provider for the 26.3.1 `util_sync_provider` API | 3.1 porting trial | All targets (queue submit, fences, WSI) | Blocker for G1 | Open. New design needed. |
| G4 | ICD entry points hidden on Android (HMI only) | Baseline exports; app-loaded ICD use | Winlator-style loaders; harmless for Adrenotools | Medium | **Fixed in tree:** patch 0001 (build-tested). |
| G5 | Runtime dependency on `libdrm.so`, not bundled | Baseline `NEEDED` | All packages | High | **Fixed in tree:** static libdrm (`--tree valkyrie`, build-tested). |
| G6 | Adrenotools `meta.json` missing `schemaVersion`/`libraryName`; packages contained a non-G57-capable driver | Old `package_drivers.sh`; reference meta formats | All packages | High | **Fixed in scripts:** new packager with checks (see 3.3/3.5). |
| G7 | Android WSI / AHardwareBuffer swapchain behaviour on kbase (gralloc mapper, dma-buf import) | Zenithblue `android/`, `wsi/` families | Emulators presenting to a SurfaceView | High | Open; untested on 26.3.1. |
| G8 | `minApi`: only API 35 is built; many Peanuts/Switch-emulator users are on API 29–34 | Phase 1 build target | All targets | Medium | Open; needs API 29/30 build and test. |
| G9 | Vulkan 1.3 features and extensions that Switch emulators expect on v9 (e.g. transform feedback, geometry/tessellation emulation, robustness2) | Zenithblue jm-v9 003/009–019 | Switch emulators, Winlator (DXVK) | High after G2 | Open; post-G2 increments. |
| G10 | Device evidence is source-reported only | Phase 2 model | All | — | Phase 4 work; not started (phase rule). |

### Port plan for G1–G3 (incremental, on 26.3.1)

1. **M1 — kbase discovery:** `panfrost-kmds` option, kbase `dev_create` that
   self-identifies via `KBASE_IOCTL_VERSION_CHECK` (JM nr 0), a non-DRM
   enumeration path in `panvk_instance.c` for `/dev/mali*`, and a kbase
   `util_sync_provider` stub that reports unsupported operations. Goal: log
   the G57 GPU ID and UAPI, then reject v9 cleanly. This is a Phase 4.2
   test artifact.
2. **M2 — sync:** a real kbase `util_sync_provider` (userspace timeline +
   sync_file).
3. **M3 — v9 JM backend:** add v9 to `jm_archs`, the per-arch loop and
   `panvk_arch_dispatch`. Port the JM queue and atom submission, taking each
   piece from a pinned, provenance-checked file.
4. **M4+:** feature increments for G9, one patch each.

Each step is one patch in `patches/valkyrie/`, with a header naming its source,
scope and license. kbase UAPI headers are `GPL-2.0 WITH Linux-syscall-note`;
record that before committing them.

---

## 3.3 — Common code vs. device and emulator profiles

Implemented in [`profiles/`](../profiles/README.md):

- **Common:** one driver binary for every package, built from
  `mesa-26.3.1` + `patches/valkyrie/series`. Each patch header states its scope.
- **Device profiles** (`profiles/devices/*.json`): GPU ID, PAN product ID,
  frontend, kbase UAPI, kernel, evidence level and source. No code. Quirks need
  a source, a reproducible failure and a runtime gate.
- **Emulator profiles** (`profiles/emulators/*.json`): package name, Adrenotools
  metadata and targets. Behaviour overrides, if ever needed, go through Mesa
  driconf `<application>` entries, never compiled-in emulator paths.
- `scripts/package_drivers.sh` now reads these profiles instead of generating
  inline `meta.json`; `scripts/meta/` was removed.

---

## 3.4 — Focused changes (this phase)

| Patch / change | Scope | Purpose | Source |
|---|---|---|---|
| `patches/valkyrie/0001-vulkan-android-export-icd-entrypoints.patch` | Common | Export `vk_icdGetInstanceProcAddr`, `vk_icdGetPhysicalDeviceProcAddr`, `vk_icdNegotiateLoaderICDInterfaceVersion` next to `HMI` (G4) | ValkyrieVK-authored; behaviour compared with Zenithblue app-loader/001, not copied |
| `scripts/build-mesa-android-api35.sh --tree valkyrie` | Build | Build the patched tree with `-Dlibdrm:default_library=static` (G5); baseline build unchanged | ValkyrieVK |
| `scripts/prepare-valkyrie-tree.sh` | Build | Copy clean 26.3.1 to `.work/mesa-valkyrie` and apply the series strictly (no offset/fuzz) | ValkyrieVK |
| `scripts/package_drivers.sh` | Packaging | Adrenotools meta, provenance file, Mesa license; refuses `libdrm.so` deps and drivers without kbase (G6) | ValkyrieVK |

Not yet done: G1–G3 (the G57 enablement itself).

---

## 3.5 — Build and check results

Build log: [`logs/build-valkyrie-android-api35.txt`](../logs/build-valkyrie-android-api35.txt).

| Item | Result |
|---|---|
| Tree | `.work/mesa-valkyrie`, HEAD `2a4379473d20bfd90d4164423bcdf99e5ec7e7c8` (26.3.1 + 0001, applied with no offset or fuzz) |
| Toolchain | NDK r30, API 35, Meson 1.5.0 / Ninja 1.11.1 (unchanged from Phase 1); host tools reused from `mesa/builds/valkyrie-host` |
| Build | `scripts/build-mesa-android-api35.sh --tree valkyrie`: **1182/1182 steps, exit 0**; rebuilt after the 0001 comment removal (17/17 incremental steps, exit 0) |
| Output | `mesa/builds/valkyrie-android-api35-patched/src/panfrost/vulkan/libvulkan_panfrost.so`, ELF64 AArch64 |
| SHA-256 | `1ea6a4254e20ee1e0c712437b29f3b4ad582d6c8893304249a565ab1227a5c8a` |
| Dynamic exports | `HMI`, `vk_icdGetInstanceProcAddr`, `vk_icdGetPhysicalDeviceProcAddr`, `vk_icdNegotiateLoaderICDInterfaceVersion` (only these) |
| NEEDED | `libhardware.so liblog.so libnativewindow.so libsync.so libm.so libz.so libdl.so libc.so`. **No `libdrm.so`.** |
| Packager check | Without a flag, `package_drivers.sh` **refuses** this binary ("no Mali kbase backend"). That is correct, because G1 is open. With `--allow-no-kbase` it produced four `*-NO-KBASE-TEST.zip` loader-test packages (meta.json, driver, PROVENANCE.json, LICENSE-Mesa.rst). |

Not run: on-device loading, Vulkan CTS, `vkcube`. There is no device in this
workspace, and those tests are Phase 4.

---

## 3.6 — Gaps and workarounds (partial-support statement)

**What ValkyrieVK can do today:** build a reproducible Mesa 26.3.1 PanVK ICD
for Android arm64/API 35 that loads as an Adrenotools HAL module or as an
app-loaded ICD (static check only), with no `libdrm.so` runtime dependency.

**What it cannot do:** use a Mali-G57 on Android. Until G1–G3 and G2 are
closed, **every** ValkyrieVK package reports no Vulkan device on G57 phones.
Peanuts Native, Peanuts Native Mali, Valhall Native, Switch emulators,
Winlator, Vita3K and MaliSX2 are therefore all **unsupported**.

| Gap | Workaround now | Notes |
|---|---|---|
| G1/G2/G3 | None inside ValkyrieVK. Testers who need a G57 driver today must use a third-party build (e.g. Zenithblue, FristOneRR, Noysz) at their own risk. | Those builds are not ValkyrieVK builds and are not validated here. |
| G4 | Fixed by patch 0001. | Static check only. |
| G5 | Fixed by static libdrm. | Static check only. |
| G6 | Use only packages produced by the new `package_drivers.sh`. Delete the four 2026-12-15 baseline zips in `releases/`. | Loader-test packages are named `*-NO-KBASE-TEST`. |
| G7 | None yet. | Re-evaluate after M3. |
| G8 | Devices below API 35 are out of scope for now. | `meta.json` declares `minApi` 35. |
| G9 | None; feature work follows M3. | |
| G10 | — | Phase 4 (not started). |

---

## Contribution policy constraint (recorded 2026-12-15)

The Mesa source tree ships `AGENTS.md`/`CLAUDE.md`. They forbid AI agents from
changing `src/panfrost` and `src/gallium/drivers/panfrost`. The Panfrost AI
policy (`docs/drivers/panfrost.rst`, "AI policy") asks that patches not be
AI-generated. AI use is acceptable for analysis, log review and patch review.
Mesa also requires AI-developed commits to carry `Generated-by: LLM` or
`Assisted-by: LLM`, and asks that code comments not be AI-generated.

Consequences for ValkyrieVK:

- **G1, G2 and G3 (kbase backend, v9 JM backend, kbase sync provider) all live
  in `src/panfrost`.** The AI agent will not write them. A human maintainer
  writes those patches; the agent provides the analysis below, builds, runs
  static checks, reviews, and handles Phase 4 testing once that phase is
  opened.
- Patch 0001 (`src/vulkan`, outside the restricted directories) was
  AI-generated. Its code comments were removed, and its header carries
  `Generated-by: LLM`.
- An M1 attempt by the agent in `src/panfrost/lib/kmod` was stopped and
  removed before any build or commit.

## M1 specification (for a human-written patch 0002)

Goal: log the GPU behind `/dev/mali*` on Android, without exposing a Vulkan
device and without changing behaviour for DRM devices.

Hook point (no runtime changes needed):
`vulkan/runtime/vk_instance.c` `enumerate_physical_devices_locked()` calls
`instance->physical_devices.enumerate` first. If that returns
`VK_ERROR_INCOMPATIBLE_DRIVER`, the normal DRM enumeration
(`try_create_for_drm`) still runs. Set `.enumerate` in `panvk_CreateInstance`
(`src/panfrost/vulkan/panvk_instance.c`), probe `/dev/mali0..N`, log, close
the fd and return `VK_ERROR_INCOMPATIBLE_DRIVER`. With this design M1 has no
effect on DRM devices.

kbase interface facts needed (ioctl type `0x80`):

| Step | ioctl | Notes |
|---|---|---|
| 1 | VERSION_CHECK, `_IOWR(0x80, 52, {u16 major, u16 minor})` (CSF) | Must be the first ioctl. Fails on JM kernels. |
| 1b | VERSION_CHECK, `_IOWR(0x80, 0, …)` (JM) | G57 path. Expect uAPI 11.x (11.0 to 11.46 reported). Reject < 11. |
| 2 | SET_FLAGS, `_IOW(0x80, 1, {u32 create_flags = 0})` | Creates the kernel context. Required before GET_GPUPROPS. |
| 3 | GET_GPUPROPS, `_IOW(0x80, 3, {u64 buffer, u32 size, u32 flags = 0})` | Call with `size = 0` first: the return value is the blob size. Blob = packed `u32 hdr` + value, where key = `hdr >> 2` and the value is `1 << (hdr & 3)` bytes, little endian. |

Keys: `RAW_GPU_ID` 55 (falls back to `PRODUCT_ID` 1, `MAJOR_REVISION` 4,
`MINOR_REVISION` 3, `VERSION_STATUS` 2), `RAW_CORE_FEATURES` 30 (variant is the
low 8 bits), `RAW_SHADER_PRESENT` 25, `RAW_GPU_FEATURES` 85. The 32-bit GPU_ID
uses the layout `pan_arch()` / `pan_prod_id()` already decode:
`0x90930010` → arch 9, `PAN_PROD_ID(9,0,3)` → "G57".

Do not mmap the tracking page, call JIT/EXEC init, or allocate memory in M1.
Each of those is a later milestone.

Acceptance (Phase 4.2, only when the user opens it): on a G57 phone, logcat
shows the probe line with JM uAPI 11.x, `gpu_id 0x9093xxxx`, model G57 and
arch 9. `vulkaninfo` behaviour is unchanged, and the process does not crash.

---

## Direction change and Phase 3 close (2026-12-15)

The project owner decided (2026-12-15) that ValkyrieVK will not write G1–G3.
It is a solo project, and the Panfrost policy reserves that code for human
authors. ValkyrieVK now packages a verified, **unmodified** third-party
Mali-G57 driver, then tests it.

### Driver selection (static checks, `mesa/releases/` snapshots)

| Candidate | Archive checksum | minApi | NEEDED not on system | Bundled | Exports | Decision |
|---|---|---|---|---|---|---|
| Zenithblue v26.3.1 build 122i, adrenotools zip | OK (published SHA256SUMS) | 29 | none | — | HMI + vk_icd* | **Default** |
| Noysz FourFectVK test9 | OK (published SHA256SUMS.txt) | 29 | libdrm.so, libc++_shared.so, libz.so.1 | yes, all three | HMI + vk_icd* | Alternative |
| FristOneRR v1.2.0-beta | matches local record | **36** | libdrm.so, libzstd.so.1, libc++_shared.so | **no** | HMI + vk_icd* | Rejected: likely fails to load; Android 16+ only |
| JimVulkan v1.3.0 | — | — | — | — | — | Rejected: no v9 in its Mesa-26 line |

Licensing for redistribution: the Zenithblue binary combines Mesa (MIT), an
MIT kbase backend, and kbase UAPI headers (`GPL-2.0 WITH
Linux-syscall-note`, used through ioctls). Packages ship the Mesa license, the
Zenithblue `LICENSES/` texts and `NOTICE.md`. Noysz packages keep the
upstream license files (Mesa, libdrm, libc++, zlib) and README.

### Packages (`releases/`, hashes in `logs/release-sha256-phase3.txt`)

- `ValkyrieVK-MaliG57-{Switch-Peanuts,Winlator,Vita3K,MaliSX2}.zip`: Zenithblue
  driver (`libvulkan_panfrost.so` SHA-256 `62c2b3f9…3348`).
- `…-ALT-noysz-fourfectvk-test9.zip`: Noysz driver.
- Each zip contains: Adrenotools `meta.json` (schemaVersion 1), the driver and
  any bundled libraries, license files, and `PROVENANCE.json`
  (`modifiedByValkyrieVK: false`, `validatedByValkyrieVK: false`).
- The four 2026-12-15 zips that carried the unmodified baseline ICD were
  overwritten.

### Phase 3 status under the new scope

3.1–3.6 are complete. Gaps G1–G3 and G9 are delegated to the upstream driver
authors; G4–G6 are handled; G7 (WSI), G8 (API levels) and G10 (device
evidence) move to Phase 4 testing. Nothing here proves that the driver loads,
renders or runs an emulator on a G57 device.

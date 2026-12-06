# Phase 2–3: G57 Device Model and PanVK v9 Integration

**Record date:** 2026-12-06

## Status

- **Phase 2: complete.** The initial G57 compatibility matrix distinguishes
  two named MC2 devices from a SoC-level candidate whose exact handset is not
  documented. Known facts, unknowns, source pins, and evidence levels are
  recorded below and in `profiles/g57/`.
- **Phase 3: complete for source integration and native build verification.**
  The opt-in KBase backend has `/dev/mali*` discovery, a synchronous JM
  submit/completion path, eventfd-backed binary sync, and v9 physical-device
  dispatch. The v9 JM archive and full ICD compile with KBase enabled, and a
  second full ICD build passes with KBase disabled. No KBase device
  initialization or runtime workload has been verified; those hardware tests
  are open in Phase 4, and the backend remains experimental and not
  release-ready.
- **Not established:** ValkyrieVK has not initialized Vulkan on a physical G57
  device, passed device tests, or demonstrated Vulkan conformance.

Maintainer reports in the linked projects are not ValkyrieVK results. A
reported pass count, benchmark, or device profile is retained as a lead, not
promoted to independent validation.

## Phase 2 — Initial compatibility matrix

| Candidate | Hardware and kernel data reported by source | Android/userspace and WSI | Evidence and limitations |
|---|---|---|---|
| Lenovo TB336FU | MediaTek MT6835; Mali-G57 MC2; reported GPU ID `0x90930010`; Valhall v9; kbase JM. The pinned Zenithblue profile says kbase UAPI `11.0`; kernel release and Android API are not recorded there. | Android device; the exact Android release, loader configuration, vendor components and display path for the probe are not specified in the profile. | Zenithblue's pinned profile records an early PanProbe result of 1/17 and says the profile is not in the universal ICD. Separate later release/worklog claims must be treated separately; the profile and later claims are inconsistent. Maintainer-reported only. |
| Infinix Note 40 4G (X6853) | MediaTek Helio G99 / MT6789; Mali-G57 MC2; GPU ID reported as `9093` (the full revision value is not supplied); kbase driver `r54p1`, UAPI `11.46`, kernel `6.12.38-android16`. | The kernel release string contains `android16`, but the Android OS/API level is not independently specified. The pinned README discusses Winlator and desktop-driver paths, but does not establish a generic Android loader or WSI configuration. | Noysz Test 9 is a prerelease. Its project explicitly does not claim Vulkan conformance. The device/kernel and test results are upstream maintainer reports, not independently reproduced here. |
| Dimensity 6300 / MT6835, exact handset not identified by the reference README | Mali-G57 MC2; GPU ID `0x90930010`; Valhall v9; kbase JM. The README reports JM uAPI `11.38 / 11.46`; exact kernel and handset are not identified. | Android/Termux; Termux:X11, user-buffer import and MIT-SHM presentation are described by the reference. | Apexspan v1.3.0 is a separate experimental G57 reference. Its reported workloads and benchmarks are not independent validation, and this entry is a SoC-level candidate rather than a device profile. |
| mexicanbr0auth G57 tree, handset not identified in its pinned README | Mali-G57 MC2; kbase JM; uAPI `11.46`. Kernel and exact device are not established in the cited README. | Android/Termux and Termux:X11 are reported; WSI has an unresolved sampled-source texture issue in the README. | Experimental WIP and no detected source license. Research only; no code reuse. |

Machine-readable records:

- `profiles/g57/lenovo-tb336fu.json`
- `profiles/g57/infinix-note-40-x6853.json`
- `profiles/g57/mt6835-dimensity-6300-candidate.json`

### Phase 2 decisions

1. **Common target:** Valhall v9 Mali-G57 using the kbase Job Manager (JM)
   interface. Do not infer kbase compatibility from the GPU marketing name
   alone; query the actual GPU ID and kernel interface.
2. **Profiles:** start with Lenovo TB336FU and Infinix Note 40 4G as two
   separately recorded MC2 candidates. Keep the Dimensity 6300 entry as a
   SoC-level candidate until a specific device and kernel are identified.
3. **Common code boundary:** GPU identification, architecture-specific PanVK
   commands, and a kbase backend belong in shared code only when they use
   verified kernel capabilities. Kernel/UAPI variations, device quirks, and
   display/loader workarounds remain optional profiles.
4. **No proprietary payloads:** vendor firmware and OEM components are not
   included or redistributed. Their exact requirements and redistribution
   terms are unknown and must be checked on each target.
5. **No universal WSI assumption:** Termux:X11/MIT-SHM is a reference-specific
   presentation path, not a property of all Android G57 devices. Native Android
   surfaces remain unverified.
6. **Evidence levels:** `source-reported`, `source-profiled`,
   `build-tested-by-ValkyrieVK`, `initialization-tested-by-ValkyrieVK`, and
   `workload-tested-by-ValkyrieVK` are separate states. The candidate devices
   currently have source-reported evidence only.

### Reference pins

- [Zenithblue release `panvk-kbase-v26.3.1`](https://github.com/zenithblue-oss/panvk-kbase-android/tree/3c82008657f3edd44cc5fbed4c2f80f8a29c90fc)
  and its [G57 profile](https://github.com/zenithblue-oss/panvk-kbase-android/blob/3c82008657f3edd44cc5fbed4c2f80f8a29c90fc/profiles/g57-v9-jm.json).
- [Noysz Test 9 source](https://github.com/Noysz/panvk-g99-jm/tree/7f28e47db6e50215fbe2935cecaf048f23d6dbfb).
- [Apexspan v1.3.0 source](https://github.com/apexspan-svg/mesa-panvk-mali-g57/tree/24db5f50a3a34dfff1cec5034b811a1f3e07350f).
- [mexicanbr0auth G57 source](https://github.com/mexicanbr0auth/mesa-panvk-g57/tree/669c3a0d24a4e6266b80f853356f4ed79a5e329c).
- [Zenithblue JM atom-layout/fault-propagation patch 022](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/patches/jm-v9/022-kbase-jm-atom-layout-fault-propagation-teardown.patch),
  which attributes its 72-byte stride probe to MIT-licensed
  `bmdhacks/malisx2`.

## Phase 3 — Baseline trace and integration boundary

### 3.1 Baseline trace

The pinned clean source is `mesa/mesa-26.3.1/`.

- `src/panfrost/model/pan_model.c` already has model rows for Valhall v9
  product IDs `PAN_PROD_ID(9, 0, 1)` and `PAN_PROD_ID(9, 0, 3)`, both named
  Mali-G57. Identification in the shared model table is not Vulkan support.
- `src/panfrost/vulkan/meson.build` includes architecture 9 in the JM build
  list; the KBase-enabled build produces `libpanvk_v9.a`.
- `panvk_macros.h` and `panvk_physical_device.c` now register v9 dispatch. The
  physical-device gate accepts v9 only when the KBase backend created the
  device; a DRM-backed v9 device is rejected.
- `panvk_instance.c` scans `/dev/mali0` through `/dev/mali63` before falling
  back to ordinary DRM render-node enumeration. This discovery path has not
  been exercised on an Android device.
- Some common feature declarations use architecture thresholds such as
  `PAN_ARCH >= 9`. Those thresholds do not prove that the v9 execution,
  synchronization, memory, or kbase paths implement the advertised feature.

### 3.2 Ordered gap list

| Priority | Missing capability | Required work | Acceptance evidence |
|---|---|---|---|
| P0 | KBase KMD runtime behavior is unverified | The opt-in backend now negotiates JM uAPI, probes atom stride, discovers KBase nodes, and submits jobs synchronously. Validate address-space, BO lifetime/mapping, event ordering, errors, and teardown on hardware. | Android arm64 build, backend tests, DRM regression build, and physical G57 initialization/workloads. |
| P0 | v9 JM has compile evidence only | The v9 JM archive and dispatch path build, including architecture-specific draw/compute code. KBase device creation and the v9 command stream have not been tested on hardware. | Android arm64 build plus a physical G57 initializing and exercising v9 JM. |
| P0 | KBase JM synchronization is limited | KBase uses eventfd-backed binary sync handles and host waits; each submitted atom blocks the caller until its completion event. Sync-file import/export and external semaphore/fence extensions are intentionally unavailable for KBase. | Verify Vulkan wait/signal behavior, atom error propagation, timeout behavior, and lifecycle on hardware; exercise multiqueue and semaphore/event workloads. |
| P1 | Kernel interfaces vary | Record and negotiate actual kbase UAPI and required capabilities; do not assume the profile's `11.0` and another project's `11.46` are interchangeable. | Per-device probe output and tested minimum/maximum UAPI. |
| P1 | Per-device display and loader integration is unclear | Keep Android loader/ICD, Termux:X11, USER_BUFFER/MIT-SHM, and any AHB path separate from shared GPU submission. | Explicit tests per selected surface path; no implicit global workaround. |
| P1 | v9 feature declarations are unvalidated | Audit each feature against implementation and CTS evidence; avoid blanket lowering of architecture guards. | Feature-by-feature positive tests and negative controls. |
| P2 | No ValkyrieVK hardware evidence | Run discovery, initialization, smoke rendering, lifecycle, WSI and targeted CTS on the named devices. | Captured device/kernel/uAPI details, logs, exact artifact hash and repeatable results. |

### 3.3 Shared path versus profiles

- **Shared candidate path:** Mali-G57 model/ID identification, Valhall v9
  shader/command implementation, and a kbase JM backend selected by detected
  kernel interface.
- **Profile-only concerns:** device names and aliases, observed kbase UAPI
  range, Android build/API constraints, loader variables, display path, and
  explicitly justified quirks. Profiles must not spoof GPU IDs or silently
  change reported capabilities.
- **Out of scope for the first G57 increment:** G52/G68 enablement, CSF
  devices, universal Android WSI, benchmark optimization, and claims of Vulkan
  conformance.

### 3.4–3.5 Integration and build status

The implementation is an opt-in KBase KMD backend on the pinned clean Mesa
26.3.1 base. Its code was ported from the MIT-licensed `kbase_kmod.c` in the
[Zenithblue pin](https://github.com/zenithblue-oss/panvk-kbase-android/tree/3c82008657f3edd44cc5fbed4c2f80f8a29c90fc),
with its MIT SPDX notice retained. The Arm KBase UAPI header from that tree is
also included with its original `GPL-2.0 WITH Linux-syscall-note` SPDX notice.
The backend is enabled only with `-Dpanfrost-kbase=true`; it rejects CSF
devices. It now probes JM atom layout, uses a synchronous JM submit callback,
and supplies eventfd-backed binary synchronization to PanVK. `/dev/mali*`
discovery and architecture-9 dispatch are wired into PanVK. Sync-file
import/export, general external-memory export, and WSI are not implemented,
so the corresponding external semaphore/fence/memory and swapchain
extensions are disabled for KBase devices.
The stride-probe approach is adapted from Zenithblue patch 022, which credits
MIT-licensed `bmdhacks/malisx2`; the probe treats a refused 72-byte atom as the
stock 56-byte layout and an accepted probe as the 64-byte MediaTek layout.
That inference still requires verification against the target G57 kernels.
The available G57 patches are not a self-contained, tested port onto that
base:

- Zenithblue's [v9 JM backend patch 002](https://github.com/zenithblue-oss/panvk-kbase-android/blob/3c82008657f3edd44cc5fbed4c2f80f8a29c90fc/patches/jm-v9/002-panvk-v9-valhall-jm-backend.patch)
  explicitly depends on the full `g615-v11-csf` patch families applied to
  Mesa commit `5a07217f034b3e50d8c7c7794f97a2df1742613b`, not the clean
  26.3.1 baseline. Applying the whole series would add a broad, unrelated
  patch stack rather than the focused v9 increment required here.
- Zenithblue's kbase hook patch cites
  `wonderkast02/panvk-g720-kbase-csf`; GitHub does not report a repository
  license. Its patch metadata says the relevant hook code was taken verbatim.
  That is not cleared for copying into ValkyrieVK.
- Zenithblue's `NOTICE.md` documents the tree's mixed licensing and identifies
  MIT per-file code, Mesa-derived patches, and GPL-2.0 WITH Linux-syscall-note
  kbase UAPI headers. The
  [FristOne source pin](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/tree/efd07bab401b263a9ac114560ecdb9a2934f5d43)
  is a useful v9 JM reference, but has no repository-level license metadata;
  inspect the origin and license of each exact file before reuse.
- Noysz and mexicanbr0auth remain reference-only because their repositories
  have no detected license. No code from those trees was copied.

**Phase 3 source integration and native build verification are complete;
end-to-end G57 runtime validation remains open in Phase 4.** The KBase backend
implements KBase discovery, host-backed
binary sync operations, and a synchronous one-atom submit/completion path.
PanVK queue waits, event operations, and outgoing semaphore signals use the
host sync provider; KBase queue-signal transfer waits for the internal queue
sync and signals the destination handle. The DRM Panfrost backend remains on
its existing sync-file path. With `-Dpanfrost-kbase=true`, the native KMD
library, PanVK v6/v7/v9 JM archives, and `libvulkan_panfrost.so` linked
successfully. A second full ICD build with `-Dpanfrost-kbase=false` also
passed, checking that the optional backend does not break the default path.
The v9 draw path is an
architecture-specific adaptation of the file-level MIT-licensed source at
the [FristOne pin](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/tree/efd07bab401b263a9ac114560ecdb9a2934f5d43);
unsupported tessellation code was not ported because this baseline does not
advertise tessellation for v9. The KBase node discovery, submit/sync paths,
and physical-device dispatch compile, but none has been validated on an
Android target. Submission, wait, and sync failures propagate as Vulkan
device-loss errors instead of being silenced by assertion-only handling.

The first experimental v9 compile probe exposed mismatches in JM
command-buffer, dispatch, and draw code: the existing implementation assumed
Bifrost framebuffer bookkeeping, invocation/descriptor-table layouts, and
renderer-state structures that Valhall v9 does not define. Architecture-
specific adaptations were then added and isolated from v6/v7. The v9 draw
path and indirect-draw patch kernel now compile, as do the v6/v7 archives and
full ICD. This does not yet validate the v9 command stream on hardware.

A second isolated native probe with `-Dpanfrost-kbase=true` confirmed that the
KBase KMD library and existing PanVK v6/v7 archives compile. The v9 frame
shaders, JM compute-dispatch, precompiled-compute objects, and complete
`libpanvk_v9.a` archive now compile after architecture-specific descriptor,
payload, command-buffer, and draw handling. The full ICD links as well. This
is compile evidence only: this environment has no `/dev/mali*`, Android
Debug Bridge, `vulkaninfo`, or Vulkan CTS runner, so it cannot produce G57
initialization or workload evidence.

The v9 compute descriptor/payload changes were adapted from the file-level
MIT-licensed JM compute sources in the
[FristOne pin `0c9dce3`](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/tree/0c9dce35094dbe89c412b79bf57c6067c7b97e59);
the local Mesa MIT notices remain intact. Those source files do not provide a
complete v9 graphics path.

**The native 3.5 compile/link checks for this increment pass.** The Phase 1
clean-baseline build does not count as a build of G57 support. KBase BO/VM
operations, node discovery, JM submission/sync, and v9 dispatch have compile
evidence only. Android compilation, real KBase initialization, graphics or
compute workloads, and Vulkan CTS remain Phase 4 validation items. The
synchronous bootstrap is
an intentional performance tradeoff and is not evidence that the hardware
path works.

### 3.6 Known limitations and safe-use note

- Upstream Mesa 26.3.1 has no PanVK v9/JM runtime support in this baseline.
  This worktree adds discovery and dispatch code, but has no KBase/G57 runtime
  result.
- Zenithblue's release, Noysz's test builds, and Apexspan's driver are
  experimental references; their results do not transfer to ValkyrieVK.
- Do not install the current artifact as a G57 driver. The KBase v9/JM path
  has not been validated on a physical device and is not release-ready.
- Do not apply a patch merely because it compiles on a different Mesa base or
  one device. Preserve the clean release and provenance for each downstream
  change.

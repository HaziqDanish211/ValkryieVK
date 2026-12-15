# Phase 0–2 Research and Integration Plan

**Record date:** 2026-12-07
**Status:** Phases 0–2 research gates are complete. No community driver fork
has been merged wholesale. Baseline compilation and other projects' device
reports are not ValkyrieVK runtime validation.

## Phase 0 — Sources, provenance, and scope

### Scope

- Initial GPU target: Arm Mali-G57, Valhall v9, Job Manager (JM).
- Initial baseline: official Mesa 26.3.1 release.
- Device support is conditional on the actual GPU ID, kbase kernel interface,
  userspace, loader, and presentation path. “Universal” means a common path for
  compatible configurations, not guaranteed operation on every G57 device.
- G52, G68, CSF GPUs, universal Android WSI, and performance claims are outside
  this initial scope.

### Reviewed sources

| Source | Pin/revision reviewed | Assessment and reuse boundary |
|---|---|---|
| [Mesa upstream](https://gitlab.freedesktop.org/mesa/mesa) | `mesa-26.3.1`, `fec8830e9c94b1d67f3d8469467d5529fb2978cd` | Clean baseline. Preserve Mesa's per-file notices and licensing. Upstream documentation does not establish G57 PanVK runtime support. |
| [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android/tree/3c82008657f3edd44cc5fbed4c2f80f8a29c90fc) | Release `panvk-kbase-v26.3.1`, commit `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc` | Best Mesa-26 G57 comparison reference. Mixed licensing: repository tools have MIT notices, Mesa-derived patches retain their applicable terms, and kbase UAPI headers include GPL-2.0 WITH Linux-syscall-note. Audit each file and its history before reuse. Release/test claims are maintainer reports. |
| [FristOneRR/FristOneRR-Panvk-Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver) | v1.2.0-beta, `769c439209ace62f3b6b2f070dd976e85d15030e` | Useful release/reference, but not a patch set to combine wholesale. The driver repository declares MIT. Its linked [source repository](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/tree/efd07bab401b263a9ac114560ecdb9a2934f5d43) publishes Mesa source and attribution/code-origin records; preserve Mesa's per-file notices and review credited third-party origins before reusing changes. Current v3.7.0 is based on Mesa 27 and outside the pinned Mesa-26 baseline. |
| [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm/tree/7f28e47db6e50215fbe2935cecaf048f23d6dbfb) | Test 9, `7f28e47db6e50215fbe2935cecaf048f23d6dbfb` | Relevant G57 MC2 / Helio G99 JM comparison, but experimental and explicitly not Vulkan-conformant. The README says licenses and attribution remain with the respective source patches; retain those patch-level terms and notices rather than applying a blanket repository license. |
| [bmdhacks/malisx2](https://github.com/bmdhacks/malisx2/tree/11f03ca291aa19fe2c26e88abe80a50e3ba20859) | v0.7.1, `11f03ca291aa19fe2c26e88abe80a50e3ba20859` | Separate kbase Vulkan implementation aimed at ARMSX2 and other Android emulators, now covering Mali-G31 through G720. It is not a PanVK patch stack. The repository is MIT-licensed and Mesa-derived sources keep their own notices. The maintainer reports Vulkan conformance and emulator validation; only consider narrowly relevant code after file-level provenance review and preserve applicable licenses and notices. |
| [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk) | Mesa-26 tag v1.3.0, `fb3b49d016544c19d83e558462f2d29470e77c28` | MIT-licensed comparison. The Mesa-26 release is Bifrost-focused; the later G57-capable line is based on Mesa 27. Preserve notices and treat it as a comparison, not a drop-in Mesa-26 patch source. |

These are distinct implementations with different Mesa bases, interfaces,
device assumptions, and provenance. License declarations and source-level
notices must travel with the files they cover; a project's MIT license does
not replace Mesa or other contributors' notices. No community fork is approved
for wholesale merging. Before any individual patch is reused, pin its commit,
establish file-level origin/license, preserve notices, isolate the change, and
test it against the clean baseline.

## Phase 1 — Reproducible baseline

### Pinned build

- Upstream source: `mesa-26.3.1`, commit
  `fec8830e9c94b1d67f3d8469467d5529fb2978cd`.
- Official source archive SHA-256:
  `4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961`.
- Android target: arm64-v8a, Android API 35. API 29 is not claimed or tested.
- Toolchain: Android NDK r30 (`30.0.16248370`), Clang 21.0.0,
  Meson 1.5.0, Ninja 1.11.1.
- Mesa configuration built for the Android target: release build, Android
  platform, Panfrost Vulkan driver, Android stubs, with OpenGL/EGL/GLES/GLX/GBM
  disabled. The clean build completed 1,113 Ninja steps.
- A separate x86_64 clean upstream Mesa build also completed. A distinct
  Zenithblue comparison tree was built separately; its patches were not
  imported into the baseline.

The Android upstream artifact was ELF64 AArch64,
`libvulkan_panfrost.so`, SHA-256
`169d2fbf2ed572fd01c405ce20776b253e4ac5cf944cf6a9cd37b779ac7d2252`.
The native x86_64 artifact SHA-256 was
`05b8719b4229209f1b70d7c793740621dea9a3ef810c3ff3357d7e18e935627e`.
These hashes and build results are recorded compile evidence, not proof of
driver loading, device discovery, rendering, or conformance. No physical-G57
runtime test was performed.

### Comparison is not a dependency

Zenithblue's pinned release uses its own Mesa base
`5a07217f034b3e50d8c7c7794f97a2df1742613b` plus a separately pinned patch
series; its release notes identify the resulting driver as Mesa
`26.3.0-devel`, not the official `mesa-26.3.1` source. Its patch series is
interdependent and broad. Compare selected behavior and patches, but do not
apply the entire series to the clean upstream baseline.

## Phase 2 — Candidate device model

| Candidate | Source-reported hardware/kernel details | Unknowns and evidence level |
|---|---|---|
| Lenovo TB336FU | MediaTek MT6835, Mali-G57 MC2, reported GPU ID `0x90930010`, kbase JM; a pinned source profile reports UAPI `11.0`. | Kernel release, Android API, loader, and display path are not established in that profile. Source-reported only; not independently tested by ValkyrieVK. |
| Infinix Note 40 4G (X6853) | Helio G99 / MT6789, Mali-G57 MC2, kbase `r54p1`, UAPI `11.46`, kernel `6.12.38-android16`, per the Noysz project. | Android OS/API and generic Android WSI/loader behavior are not independently established. Test 9 is prerelease maintainer evidence, not Vulkan conformance or ValkyrieVK validation. |
| Dimensity 6300 / MT6835 | Source reports Mali-G57 MC2, GPU ID `0x90930010`, kbase JM, and UAPI `11.38 / 11.46`. | Exact handset and kernel are not identified; treat as a SoC-level candidate, not a validated device profile. |

Keep kernel/UAPI variation, Android API, loader setup, display/WSI, and
device-specific workarounds in separately documented profiles. Do not infer
compatibility from the Mali-G57 name alone, spoof device IDs, include
proprietary firmware, or assume Termux:X11 behavior applies to native Android.
Current evidence for the candidates is source-reported only.

## Integration decision: upstream + the five listed projects

**Recommendation: combine findings, not repositories or whole patch stacks.**

1. Keep official Mesa 26.3.1 as the clean baseline and retain a reproducible
   upstream build.
2. Use Zenithblue as the primary Mesa-26 Android/kbase comparison, then
   compare its exact, licensed, minimal changes individually.
3. Use Noysz as a G57 MC2/JM test and behavior reference; retain each patch's
   own license and attribution, and do not assume G99-specific details are
   automatically portable.
4. Treat FristOneRR as a separate version/provenance line. Preserve Mesa and
   credited third-party notices in its source; Mesa-27 changes need deliberate
   backporting before they can fit a Mesa-26 baseline.
5. Do not merge malisx2 wholesale: it is an application-scoped, standalone
   kbase implementation, not PanVK. Compare only narrowly relevant code and
   preserve its MIT license plus any vendored-file notices.
6. Use JimVulkan's MIT-licensed work as a reference, but keep the Mesa version
   boundary explicit; do not transplant its Mesa-27 G57 path without a
   focused, tested backport.

### What a “cube check” proves

If “Cube check” means `vkcube`, use it as a **smoke test only**, after the
loader can enumerate the intended physical device and a known surface path is
configured. A successful rotating cube proves one basic render/present path
for that build/device combination; it does not prove broad API correctness,
stability, cross-device compatibility, or Vulkan conformance. A failed cube
is also ambiguous until loader/ICD discovery, device initialization, and WSI
are tested separately. Record the device/kernel/UAPI, Mesa and patch pins,
ICD selected, command, logs, and result. Follow with targeted Vulkan CTS and
repeatable workloads before making broader claims.

**Decision gate before merging any patch:** require a clean-base reproduction,
an exact source/license record, successful Mesa-26 build, and a focused
functional test. Hardware-only behavior remains unverified until run on named
devices. The project must not claim “universal G57” or conformance from
another project's results or a `vkcube` pass.

<div align="center">

# ValkyrieVK

### A Mali-focused PanVK research and integration project

**A fresh name. A clear target. One Vulkan stack to explore.**

[![Mesa target](https://img.shields.io/badge/Mesa-26.x-7b68ee?style=for-the-badge)](https://gitlab.freedesktop.org/mesa/mesa)
[![GPU target](https://img.shields.io/badge/GPU-Mali--G57-00a884?style=for-the-badge)](https://developer.arm.com/Processors/Mali-G57)
[![Driver](https://img.shields.io/badge/Driver-PanVK-3b82f6?style=for-the-badge)](https://docs.mesa3d.org/drivers/panfrost.html)
[![Status](https://img.shields.io/badge/status-early%20stage-orange?style=for-the-badge)](#roadmap)

*An independent rebrand and development effort originating from ZyqDriversMali.*

</div>

---

> **Project status:** ValkyrieVK is an early-stage source and integration project.
> Mali G57 support, Mesa 26 compatibility, Vulkan conformance, emulator support,
> and performance have **not** yet been established by this repository. No
> ready-to-install driver builds are currently provided here.
>
> The initial source inventory and Mesa baseline record is in
> [docs/phase-0-1-research-and-baseline.md](docs/phase-0-1-research-and-baseline.md).

## The vision

ValkyrieVK explores a PanVK-based graphics driver path for **Arm Mali-G57**
(`Valhall`, v9), with **Mesa 26.x** as its compatibility target. The project is
a clean new home and identity for work that began under
[ZyqDriversMali](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72).

The long-term goal is to investigate the changes needed to bring the relevant
Mali work forward, then evaluate it against Android devices and selected
emulator projects. The priority is **broad, reusable support across Mali-G57
devices**, rather than a driver fork tuned to one phone.

Here, *universal* means a common driver path for compatible Mali-G57 devices
where their kernel interfaces, firmware, and Android userspace allow it. It
does **not** mean every Android device, every Mali GPU, or guaranteed support
for every G57 device out of the box. Device-specific adaptations from open
source projects should be reviewed for license and upstream compatibility,
then kept as optional profiles or isolated fixes wherever possible—not baked
into the shared driver path by default.

## At a glance

| | Target |
|---|---|
| **Project** | ValkyrieVK |
| **Driver direction** | PanVK, Mesa's Vulkan driver for Panfrost GPUs |
| **GPU** | Arm Mali-G57 |
| **GPU architecture** | Valhall, v9 |
| **Mesa target** | Mesa 26.x; Mesa 26.3.1 is the pinned clean baseline |
| **Focus** | Source research, porting, integration, and validation |
| **Current state** | Early stage; hardware and emulator compatibility unverified |

## Roadmap

The roadmap is deliberately **stability-first**: each phase has sub-phases and
a completion gate. Later phases should build on verified results from earlier
ones. This is a plan, not a claim that any phase is already complete.

### Phase 0 — Scope, source review, and project foundations

- [x] **0.1 — Inventory and classify references:** identify relevant G57,
  PanVK, Mesa 26, Android, and emulator work; label sources, forks, device
  ports, releases, and documentation.
- [x] **0.2 — Record revisions and provenance:** note commit IDs or release
  tags, licenses, copyright notices, and attribution requirements.
- [x] **0.3 — Verify claims:** distinguish demonstrated features from
  maintainer reports and unverified assumptions.
- [x] **0.4 — Define support scope:** set Mali-G57 as the initial target and
  document excluded GPUs and configurations.
- [x] **0.5 — Set contribution expectations:** request source references,
  build results, and test evidence for compatibility changes.

**Exit gate:** source origins and licenses are understood; no unreviewed
third-party code is copied into the project.

### Phase 1 — Establish a reproducible Mesa 26 baseline

- [x] **1.1 — Pin Mesa 26.x:** select a source revision and document the
  host/target architecture, Android API level, and intended userspace.
- [x] **1.2 — Record the toolchain:** list compiler, build system, dependencies,
  and relevant configuration options.
- [x] **1.3 — Build the unmodified baseline:** follow Mesa's documented process
  before applying ValkyrieVK changes.
- [x] **1.4 — Reproduce from a clean checkout:** verify no local untracked
  files or undocumented steps are required.
- [x] **1.5 — Save baseline evidence:** record configuration, build output,
  generated artifacts, and existing PanVK limitations.

**Exit gate:** a clean checkout can be built using documented steps, and the
unmodified baseline's behavior is recorded.

Unmodified Mesa 26.3.1 and a separate Zenithblue comparison tree both compiled
for x86_64 and Android arm64/API 35. Build configurations, toolchain pins, and
artifact hashes are recorded in
[the Phase 0–1 research record](docs/phase-0-1-research-and-baseline.md).
These compile checks do not prove driver loading, G57 runtime support, or
Vulkan conformance; no physical-device test has been performed.

The complete Mesa workspace is in [mesa/](mesa/): `mesa-26.3.1/` is the
unmodified source extracted from the checksum-verified official release;
`build-headless/` and `build-android-api35/` hold our successful native and
Android builds. The release archive and earlier `build/` and `build-no-llvm/`
configuration attempts are preserved there too. This workspace is about
1.6 GB; its build directories contain generated outputs and are tied to the
original build environment, while the NDK and temporary dependencies remain
outside the repo. Retain Mesa's file-level license and copyright notices.

### Phase 2 — Build a universal-first device model

- [x] **2.1 — List candidate G57 devices:** use public documentation and
  open-source device repositories.
- [x] **2.2 — Record hardware and kernel details:** capture model, SoC, GPU
  variant, kernel version, graphics interfaces, and known downstream patches.
- [x] **2.3 — Record Android and firmware requirements:** note userspace,
  loader assumptions, vendor components, and redistribution limits where known.
- [x] **2.4 — Compare device repositories:** identify reusable shared changes,
  device-specific quirks, and code that cannot be reused.
- [x] **2.5 — Define profiles and test coverage:** keep device quirks optional
  and select devices with meaningfully different software stacks.
- [x] **2.6 — Track evidence per device:** distinguish researched,
  build-tested, initialization-tested, and workload-tested results.

**Exit gate:** the initial compatibility matrix and the boundary between common
code and device-specific adaptations are documented.

The initial compatibility matrix, source pins, evidence levels, and explicit
unknowns are recorded in
[docs/phase-2-3-g57-compatibility.md](docs/phase-2-3-g57-compatibility.md);
machine-readable candidate profiles are in [profiles/g57/](profiles/g57/).
Phase 2's research gate is complete, but these are reference-reported candidates,
not devices validated by ValkyrieVK.

### Phase 3 — Integrate Mali-G57 support incrementally

- [x] **3.1 — Trace the baseline and compare references:** document current
  driver initialization and concrete differences in G57 source references.
- [x] **3.2 — Create a gap list:** tie each missing capability to a source,
  device requirement, or reproducible failure.
- [x] **3.3 — Separate common code from device profiles:** make shared support
  the default and isolate justified device-specific adaptations.
- [x] **3.4 — Implement the first focused integration increment:** add the
  opt-in KBase node discovery, v9 dispatch, synchronous JM submission, and
  eventfd-backed binary synchronization; runtime behavior remains unverified.
- [x] **3.5 — Build and check this increment:** native v6/v7/v9 and full ICD
  link checks pass with KBase enabled and disabled; Android and G57 runtime
  checks remain outstanding.
- [x] **3.6 — Document gaps and workarounds:** make partial support explicit.

**Exit gate:** the v9/KBase source integration is implemented on the pinned
baseline, native full-ICD builds pass with KBase enabled and disabled, and
evidence, provenance, and runtime gaps are documented. Physical-device
initialization and workloads are tracked in Phase 4.

**Phase 3 complete (source integration and native build verification):** this
worktree builds the v9/JM PanVK archive and full ICD, registers architecture 9
for dispatch, scans KBase `/dev/mali*` nodes, and contains a synchronous KBase
JM submit/eventfd-sync path. These paths have compile evidence only; no
compatible G57 device is available here to validate KBase initialization,
workloads, synchronization, or conformance. The backend is experimental and
is not a ready-to-install driver. Physical-device validation remains open in
Phase 4. Evidence and source provenance are recorded in the
[Phase 2–3 compatibility record](docs/phase-2-3-g57-compatibility.md).

### Phase 4 — Validate software integration and open-source compatibility

- [x] **4.1 — Define safe boundaries:** keep the experimental ICD process-local;
  no system-driver replacement or root access.
- [x] **4.2 — Verify build and loader packaging:** build Android arm64, check
  the ICD entrypoint export, manifest, dependencies, and bundle contents.
- [ ] **4.3 — Add reproducible software checks:** validate build configuration,
  source integration, packaging, and regression-sensitive code paths locally.
- [ ] **4.4 — Compare open-source implementations:** use the pinned PanVK/Mesa
  references in this README and the compatibility records; preserve licenses
  and distinguish upstream reports from ValkyrieVK test results.
- [ ] **4.5 — Triage software failures:** classify build, loader, API, and
  source-compatibility issues without requiring a phone.

Hardware workload, lifecycle, cross-device, and performance testing are
**optional follow-up work**, not blockers for these software checks. Emulator
or upstream-project results must not be presented as proof that this PanVK
build works on a Mali GPU.

**Current evidence:** the corrected Android ICD is built and its loader
entrypoint is exported, and an importer-format ZIP is available at
[`artifacts/ValkyrieVK-G57-PanVK-Android-driver.zip`](artifacts/ValkyrieVK-G57-PanVK-Android-driver.zip).
The user's Termux loader accepted the ICD and created a Vulkan instance, but
physical-device enumeration returned `VK_ERROR_INITIALIZATION_FAILED` (`-3`).
The exact reason for GPU discovery failure is unconfirmed; no more device
testing is required for the software-validation scope. ZIP import-format
validation is not GPU runtime validation. This artifact remains experimental
and is not a system-installable or release-ready driver. Details are recorded
in [the Phase 4 validation record](docs/phase-4-device-validation.md) and
[the G57 evidence matrix](profiles/g57/phase4-validation-matrix.json).

The Android arm64/API 35 package is rebuilt by the `Build G57 PanVK Driver`
GitHub Actions workflow. It runs for pushes to `main`, pull requests, and
manual dispatches, then publishes the import-format ZIP and build bundle as
workflow artifacts.

### Phase 5 — Evaluate open-source application integration

- [ ] **5.1 — Select a relevant reference project:** pin its exact source
  revision, license, and documented graphics path.
- [ ] **5.2 — Check driver selection mechanisms:** determine whether the
  application supports an external Vulkan ICD or uses the Android stock
  driver; do not assume a shader/pack import is a driver import.
- [ ] **5.3 — Keep integration experiments isolated:** do not mix app-specific
  changes into the shared PanVK driver path.
- [ ] **5.4 — Run available source/build tests locally:** document clearly
  which checks do not require GPU hardware.
- [ ] **5.5 — Record runtime as optional evidence:** report app/device behavior
  only when independently tested; otherwise label it unverified.

**Exit gate:** source-level integration findings and reproducible software
checks are documented. Hardware compatibility remains a separate, optional
claim and is never inferred from another project's results.

### Phase 6 — Prepare releases and maintain compatibility

- [ ] **6.1 — Publish reproducible build and device records:** include source,
  toolchain, tested devices, software stacks, and evidence levels.
- [ ] **6.2 — Prepare release notes and notices:** state changes, limitations,
  maturity, and third-party attribution.
- [ ] **6.3 — Document installation and rollback:** explain prerequisites and
  recovery steps for unsuccessful tests.
- [ ] **6.4 — Rerun the regression matrix:** verify supported devices before
  describing an update as stable.
- [ ] **6.5 — Triage reports and Mesa updates:** collect setup details and
  compare new Mesa revisions against the pinned baseline.

**Exit gate:** users can identify exactly what was tested, reproduce the build,
and understand its limitations before installing it.

Progress will be reflected here only as phases are verified. A checked item
or target device must be backed by recorded results; roadmap inclusion alone is
not a compatibility claim.

## Research and source references

These projects and resources were supplied as research references for the
Mali/PanVK/Mesa work. They are **not all ValkyrieVK dependencies**, and listing
them does not imply endorsement, affiliation, or upstream support.
The official Mesa source snapshot is in [mesa/](mesa/). ValkyrieVK includes
selected adaptations from license-reviewed references; source pins and
attribution are recorded in the
[research and compatibility records](docs/phase-0-1-research-and-baseline.md).

<details>
<summary><strong>Mesa, PanVK, and Mali driver projects</strong></summary>

- [Mesa — freedesktop.org GitLab](https://gitlab.freedesktop.org/mesa/mesa)
- [Mesa — GitHub mirror](https://github.com/mesa3d/mesa)
- [Mesa source archive](https://archive.mesa3d.org/)
- [Mesa 26.3.1 bug-fix release notes](https://docs.mesa3d.org/relnotes/26.3.1.html)
- [Mesa 26.3.0 source browser](https://elixir.bootlin.com/mesa/mesa-26.3.0/source)
- [mexicanbr0auth/mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57)
- [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm)
- [FristOneRR/FristOneRR-Panvk-Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver)
- [FristOneRR PanVK Driver v1.2.0-beta](https://github.com/FristOneRR/FristOneRR-Panvk-Driver/releases/tag/v1.2.0-beta)
- [FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source)
- [FristOneRR PanVK Source v1.2.0-beta tag](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/tree/v1.2.0-beta)
- [Vtgamer998/PanVK-v9-Driver](https://github.com/Vtgamer998/PanVK-v9-Driver)
- [0x8055/panvk-g52-oppo-a38](https://github.com/0x8055/panvk-g52-oppo-a38)
- [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android)
- [Zenithblue Mesa PanVK v26.3.1 release (Mesa 26.3.0-devel base)](https://github.com/zenithblue-oss/panvk-kbase-android/releases/tag/panvk-kbase-v26.3.1)
- [funnymdzz/mesa](https://github.com/funnymdzz/mesa)
- [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk)
- [JimVulkan PanVK v1.3.0 (Mesa 26.3.0-devel)](https://github.com/JimVulkan/mali-panvk/releases/tag/v1.3.0)
- [bmdhacks/malisx2](https://github.com/bmdhacks/malisx2)
- [apexspan-svg/mesa-panvk-mali-g57](https://github.com/apexspan-svg/mesa-panvk-mali-g57)
- [Apexspan PanVK Mali-G57 v1.3.0](https://github.com/apexspan-svg/mesa-panvk-mali-g57/releases/tag/v1.3.0)
- [ZyqDriversMali — starting-point revision](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72)

</details>

<details>
<summary><strong>Emulator and Android compatibility research targets</strong></summary>

These are projects to investigate as possible testing or integration contexts;
they are not confirmed to work with ValkyrieVK.

- [Lemon Project — GitHub](https://github.com/Ghael-V/Lemon-Project)
- [Lemon Project — official repository](https://git.lemon-emu.org/Lemon/Lemon-Project)
- [Sakura](https://github.com/911TOAST/Sakura)
- [MaliPeanutGPT (`peanuts-native-mali`)](https://github.com/Elphari97/peanuts-native-mali)
- [Peanuts Native](https://github.com/igawa6/peanuts-native)
- [nx2android](https://github.com/shirai91/nx2android)
- [BananaNative](https://github.com/Raphix91/BananaNative)
- [Hokkaido](https://github.com/pavelgajdo/Hokkaido)
- [Vita3K](https://github.com/vita3k/vita3k)
- [Vita3K-Plus](https://github.com/nckstwrt/Vita3K-Plus/)
- [Winlator](https://github.com/brunodev85/winlator)
- [WinlatorMali](https://github.com/GunaCharanTeja/WinlatorMali)

Peanuts Native and MaliPeanutGPT provide a custom GPU-driver ZIP importer
using a flat `meta.json` with `libraryName`; the shader/NUP “Import pack” is a
separate feature. The Android driver artifact is packaged for that importer,
but import compatibility does not prove Mali-G57 runtime compatibility.

</details>

## Credits and licensing

**Project maintainer:** [@HaziqDanish211](https://github.com/HaziqDanish211)<br>
**Previous project identity:** [ZyqDriversMali](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72)

Thanks to the Mesa, Panfrost/PanVK, Mali driver, and emulator communities, and
to the authors of the linked research projects. Please consult each upstream
repository for its contributors, license, and attribution requirements.

This repository's [MIT license](LICENSE) applies to ValkyrieVK-authored
materials only. It does **not** relicense Mesa or any third-party source code.
Any code brought in from another project must retain its applicable copyright
notices and license terms.

---

<div align="center">

**ValkyrieVK** · Exploring Mali graphics, one verified step at a time.

</div>

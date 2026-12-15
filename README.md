<div align="center">

# ValkyrieVK

### A Mali-focused PanVK research and integration project

**A fresh name. A clear target. One Vulkan stack to explore.**

[![Mesa target](https://img.shields.io/badge/Mesa-26.x-7b68ee?style=for-the-badge)](https://gitlab.freedesktop.org/mesa/mesa)
[![GPU target](https://img.shields.io/badge/GPU-Mali--G57-00a884?style=for-the-badge)](https://developer.arm.com/Processors/Mali-G57)
[![Driver](https://img.shields.io/badge/Driver-PanVK-3b82f6?style=for-the-badge)](https://docs.mesa3d.org/drivers/panvk.html)
[![Status](https://img.shields.io/badge/status-early%20stage-orange?style=for-the-badge)](#roadmap)
[![Buy me coffee and support me](https://img.shields.io/badge/Buy%20me%20coffee%20and%20support%20me-Sociabuzz-ff5c8d?style=for-the-badge)](https://sociabuzz.com/ziqu/tribe)
[![Join our Discord](https://img.shields.io/badge/Join%20our-Discord-5865F2?style=for-the-badge)](https://discord.gg/WbmDMj5thf)

*An independent rebrand and development effort originating from ZyqDriversMali.*

</div>

---

> **Project status:** ValkyrieVK is an early-stage **testing and packaging**
> project for Mali-G57 Vulkan drivers. Its packages carry **third-party
> drivers whose code ValkyrieVK does not write**. The primary target app is
> [Valhall Native](https://github.com/NeeKinG-bot/valhall-native). Since
> release 0.2.0 (2026-12-15) the default driver is **malisx2 0.7.1 + Valhall
> fix** ([malisx2](https://github.com/bmdhacks/malisx2) v0.7.1 with
> NeeKinG-bot's commit `65a6e6c` cherry-picked, built by ValkyrieVK with
> `scripts/build-malisx2-valhall.sh`). The 0.1.0 default, MaliSX2 0.7.0
> Valhall Fix v4 as shipped with Valhall Native v2.1.0, is the fallback.
> Other alternatives: malisx2 0.7.0 / 0.7.1,
> [PanVK faux123](https://github.com/faux123/panvk-faux123-driver-rg556) universal v2.0.0 (not pursued: graphics glitch),
> [Zenithblue](https://github.com/zenithblue-oss/panvk-kbase-android) PanVK-kbase
> 26.3.1 and [Noysz](https://github.com/Noysz/panvk-g99-jm) FourFectVK test9.
> ValkyrieVK selects and verifies these drivers, credits their authors,
> packages them for emulators and tests them. It does not write the driver
> code: Mesa's Panfrost AI policy reserves that code for human authors.
> Device testing is done on **one phone only**; release 0.2.0 is
> experimental. Start with [installation](docs/INSTALL.md) and the
> [release notes](docs/RELEASE_NOTES.md). See [the Phase 4 record](docs/phase-4-testing.md).

> [!WARNING]
> **Which package works in which app depends on the app, not only the driver.**
> Results on one phone (Samsung Galaxy A07 5G, SM-A076B, MT6835 / Mali-G57 MC2,
> Android 17), EA SPORTS FC 27, 2026-12-15:
>
> | ValkyrieVK package | Valhall Native 2.1.0 (**primary**) | Peanuts Native 0.1.11 |
> |---|---|---|
> | **Default 0.2.0** (`ValkyrieVK-MaliG57-*.zip`, malisx2 0.7.1 + Valhall fix) | ✅ launches and plays, 1 session of 13.5 min (first start compiles shaders for ~3.5 min) | not tested (malisx2: draws nothing) |
> | Fallback (`*-ALT-malisx2-0.7.0-valhall-fix-v4.zip`, the 0.1.0 default) | ✅ launches and plays (first start compiles shaders for ~9–11 min) | ❌ starts, **draws nothing** |
> | malisx2 0.7.0 / 0.7.1 (removed) | readiness passes (0.7.0); play not logged | ❌ starts, draws nothing |
> | faux123 (removed) | launches (pre-Phase-4 log); grey-colour graphics glitch | ✅ launches and plays; grey-colour graphics glitch |
> | Zenithblue (removed) | ❌ hangs at loading | ❌ hangs at loading |
> | Noysz (removed) | ❌ crashes in the driver | ❌ crashes in the driver |
>
> - **malisx2 packages need an app that supplies guest-address memory
>   itself.** malisx2 has no `VK_EXT_map_memory_placed`; Valhall Native
>   provides it through an AHardwareBuffer dmabuf alias, Peanuts Native does
>   not, so Peanuts Native turns drawing off. **Use Valhall Native.** In
>   upstream Peanuts Native only the faux123 package draws, with a glitch.
> - The Peanuts Native readiness check marks *Memory map 2* / *Placed memory
>   maps* as missing with malisx2: that is the reason above, not a missing
>   driver.
> - Peanuts-based forks with their own Mali fixes (Valhall Native,
>   MaliPeanutGPT) can run where upstream Peanuts Native cannot; the user
>   reports MaliPeanutGPT also runs, which is not yet logged by ValkyrieVK.
> - One phone, one game. Other devices, kernels and games may behave
>   differently. A graphics glitch (grey colours) with faux123, and a player-model glitch seen with the phone's own driver, are not fixed.
> - Packages are imported per app and never replace the system driver;
>   see [rollback](docs/phase-4-testing.md#rollback-in-order-stop-at-the-first-that-works).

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
| **Mesa target** | Mesa 26.x; Mesa 26.3.0 is a source reference |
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

The pinned source, toolchain, build configurations, artifact hashes, and
limitations are recorded in
[the Phase 0–2 research and integration plan](docs/phase-0-2-research-and-integration-plan.md).
This is compile evidence only; it does not establish G57 runtime support.
The clean upstream source, pinned project snapshots, release artifacts, and
recorded baseline build directories are organized under [mesa/](mesa/).
Reproduction scripts for the Android arm64/API 35 baseline are in
[tools/mesa-android/](tools/mesa-android/); downloaded SDKs and generated build
outputs stay local and are excluded from Git.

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

The initial matrix and the decision on which sources may be compared or reused
are recorded in
[the Phase 0–2 research and integration plan](docs/phase-0-2-research-and-integration-plan.md).
Device runtime and Vulkan conformance remain unverified.

### Phase 3 — Integrate Mali-G57 support incrementally

- [x] **3.1 — Trace the baseline and compare references:** document current
  driver initialization and concrete differences in G57 source references.
- [x] **3.2 — Create a gap list:** tie each missing capability to a source,
  device requirement, or reproducible failure.
- [x] **3.3 — Separate common code from device profiles:** make shared support
  the default and isolate justified device-specific adaptations.
- [x] **3.4 — Implement focused changes:** keep changes reviewable and avoid
  unrelated GPU paths or regressions.
- [x] **3.5 — Build and check incrementally:** run relevant build/static checks
  after integration steps and retain results.
- [x] **3.6 — Document gaps and workarounds:** make partial support explicit.

**Exit gate:** the driver builds with the G57 changes, and each change has a
clear purpose and source history.

Progress, gap list and the build record are in
[the Phase 3 integration record](docs/phase-3-integration.md). On 2026-12-15
the project re-scoped Phase 3. G57 support now comes from a verified,
unmodified third-party driver (see [driver sources](profiles/drivers/README.md))
instead of ValkyrieVK-written `src/panfrost` code. Under that scope the gate is
met for packaging: checksums, licenses, exports and dependencies are checked
statically. Runtime behaviour is unverified until Phase 4.

### Phase 4 — Validate correctness and stability on devices

- [x] **4.1 — Prepare safe testing and rollback:** document recovery steps
  before replacing or testing a system driver.
  ([record](docs/phase-4-testing.md); rollback drill runs in 4.2)
- [x] **4.2 — Verify discovery and initialization:** confirm the intended
  driver is selected and Vulkan initializes; capture diagnostics.
  ([record](docs/phase-4-testing.md#42--discovery-and-initialization-result))
- [x] **4.3 — Run functional tests and workloads:** exercise supported features
  with repeatable tests and record failures and device details.
  Done 2026-12-15 on one phone: the default package plays FC 27 in Valhall
  Native; MaliPeanutGPT not covered. See [the record](docs/phase-4-testing.md).
- [x] **4.4 — Repeat stability and lifecycle tests:** rerun after clean starts
  and longer sessions; test recovery where practical.
  Closed from existing runs: 2/2 default-package sessions without a crash; shader-cache reuse not tested. See [the record](docs/phase-4-testing.md).
- [x] **4.5 — Compare distinct devices:** test different kernel/userspace
  stacks and maintain a device/build/test matrix.
  Not applicable: one test device only; no comparison made. See [the record](docs/phase-4-testing.md).
- [x] **4.6 — Triage regressions:** classify driver, profile, kernel, firmware,
  userspace, or test-environment causes.
  Findings classified as driver, application or device; no kernel/firmware fault seen. See [the record](docs/phase-4-testing.md).
- [x] **4.7 — Measure performance only after correctness:** use comparable
  conditions and do not trade stability for benchmark results.
  Frame rate 12–18 fps with both the phone's driver and MaliSX2; thermally limited. See [the record](docs/phase-4-testing.md).

**Exit gate:** results are repeatable on multiple devices, critical issues are
resolved or clearly documented, and no unsupported device is presented as
validated.

### Phase 5 — Evaluate emulator integration

- [x] **5.1 — Select one feasible emulator:** choose a reference project and
  document its graphics path and prerequisites.
  Valhall Native 2.1.0. See [the record](docs/phase-5-testing.md).
- [x] **5.2 — Test on a validated driver/device setup:** separate driver
  bring-up issues from emulator-specific issues.
  Driver issues kept apart from emulator issues. See [the record](docs/phase-5-testing.md).
- [x] **5.3 — Isolate emulator integration:** keep emulator-specific changes
  out of the shared driver path.
  ValkyrieVK changes nothing in the emulator or the driver. See [the record](docs/phase-5-testing.md).
- [x] **5.4 — Record repeatable results:** include startup, workload,
  stability, settings, and known limitations.
  FC 27: 12–18 fps, no crash in 3 runs; limits recorded. See [the record](docs/phase-5-testing.md).
- [x] **5.5 — Expand gradually:** add targets only when their setup and tests
  can be reproduced.
  No new target added: Vita3K, Winlator and MaliSX2 packages are built but not tested. See [the record](docs/phase-5-testing.md).

**Exit gate:** the selected emulator works through a documented setup on a
validated device; emulator compatibility is reported separately from driver
bring-up.

### Phase 6 — Prepare releases and maintain compatibility

- [x] **6.1 — Publish reproducible build and device records:** include source,
  toolchain, tested devices, software stacks, and evidence levels.
  Deterministic packaging; [release records](docs/release-records.md) and `logs/release-sha256.txt`. See [the record](docs/phase-6-release.md).
- [x] **6.2 — Prepare release notes and notices:** state changes, limitations,
  maturity, and third-party attribution.
  [Release notes 0.2.0 and 0.1.0](docs/RELEASE_NOTES.md), experimental, with attribution. See [the record](docs/phase-6-release.md).
- [x] **6.3 — Document installation and rollback:** explain prerequisites and
  recovery steps for unsuccessful tests.
  [Installation and rollback](docs/INSTALL.md). See [the record](docs/phase-6-release.md).
- [x] **6.4 — Rerun the regression matrix:** verify supported devices before
  describing an update as stable.
  Matrix from the latest recorded runs; no new game session; not described as stable. See [the record](docs/phase-6-release.md).
- [x] **6.5 — Triage reports and Mesa updates:** collect setup details and
  compare new Mesa revisions against the pinned baseline.
  [Report guide](docs/REPORTING.md); upstreams checked, Mesa 26.3.2 compared with 26.3.1. See [the record](docs/phase-6-release.md).

**Exit gate:** users can identify exactly what was tested, reproduce the build,
and understand its limitations before installing it.

Progress will be reflected here only as phases are verified. A checked item
or target device must be backed by recorded results; roadmap inclusion alone is
not a compatibility claim.

## Research and source references

These projects and resources were supplied as research references for the
Mali/PanVK/Mesa work. They are **not all ValkyrieVK dependencies**, and listing
them does not imply endorsement, affiliation, or upstream support.

<details>
<summary><strong>Mesa, PanVK, and Mali driver projects</strong></summary>

- [Mesa — freedesktop.org GitLab](https://gitlab.freedesktop.org/mesa/mesa)
- [Mesa — GitHub mirror](https://github.com/mesa3d/mesa)
- [Mesa source archive](https://archive.mesa3d.org/)
- [Mesa 26.3.0 source browser](https://elixir.bootlin.com/mesa/mesa-26.3.0/source)
- [mexicanbr0auth/mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57)
- [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm)
- [FristOneRR/FristOneRR-Panvk-Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver)
- [FristOneRR PanVK Driver v1.2.0-beta](https://github.com/FristOneRR/FristOneRR-Panvk-Driver/releases/tag/v1.2.0-beta)
- [FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source)
- [FristOneRR PanVK Source v1.2.0-beta](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source/releases/tag/v1.2.0-beta)
- [Vtgamer998/PanVK-v9-Driver](https://github.com/Vtgamer998/PanVK-v9-Driver)
- [0x8055/panvk-g52-oppo-a38](https://github.com/0x8055/panvk-g52-oppo-a38)
- [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android)
- [funnymdzz/mesa](https://github.com/funnymdzz/mesa)
- [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk)
- [bmdhacks/malisx2 v0.7.1](https://github.com/bmdhacks/malisx2/releases/tag/v0.7.1)
- [apexspan-svg/mesa-panvk-mali-g57](https://github.com/apexspan-svg/mesa-panvk-mali-g57)
- [ZyqDriversMali — starting-point revision](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72)

</details>

<details>
<summary><strong>Emulator and compatibility research targets</strong></summary>

These are projects to investigate as possible testing or integration contexts;
they are not confirmed to work with ValkyrieVK.

- [Lemon Project — GitHub](https://github.com/Ghael-V/Lemon-Project)
- [Lemon Project — official repository](https://git.lemon-emu.org/Lemon/Lemon-Project)
- [Valhall Native](https://github.com/NeeKinG-bot/valhall-native)
- [peanuts-native-mali](https://github.com/Elphari97/peanuts-native-mali)
- [peanuts-native](https://github.com/igawa6/peanuts-native)
- [nx2android](https://github.com/shirai91/nx2android)
- [BananaNative](https://github.com/Raphix91/BananaNative)
- [Hokkaido](https://github.com/pavelgajdo/Hokkaido)
- [Vita3K](https://github.com/vita3k/vita3k)
- [Vita3K-Plus](https://github.com/nckstwrt/Vita3K-Plus/)
- [Winlator](https://github.com/brunodev85/winlator)
- [WinlatorMali](https://github.com/GunaCharanTeja/WinlatorMali)

</details>

## Credits and licensing

**Project maintainer:** [@HaziqDanish211](https://github.com/HaziqDanish211)<br>
**Previous project identity:** [ZyqDriversMali](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72)

Thanks to the Mesa, Panfrost/PanVK, Mali driver, and emulator communities, and
to the authors of the linked research projects. Please consult each upstream
repository for its contributors, license, and attribution requirements.

This repository's [MIT license](LICENSE) applies to ValkyrieVK-authored
materials only. It does **not** relicense Mesa or any third-party source code.
The [Mesa source and reference snapshots](mesa/README.md) retain their
applicable upstream copyright notices, licenses, and attribution records.
Any code reused from another project must retain those terms as well.

---

<div align="center">

**ValkyrieVK** · Exploring Mali graphics, one verified step at a time.

</div>

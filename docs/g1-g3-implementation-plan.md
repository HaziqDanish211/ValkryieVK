# G1-G3 implementation plan

**Audit date:** 2026-12-15  
**Baseline decision (user, 2026-12-15):** stay on Mesa 26.3.1; Mesa 27 is not a target.  
**Status:** Plan recorded. Update 2026-12-15: the ValkyrieVK-side G1 acceptance probe is written and built (`docs/g1-kbase-probe.md`); no Mesa source was changed.

## Policy and scope

G1 (kbase backend), G2 (PanVK v9 Job Manager), and G3 (kbase synchronization)
are in Mesa's `src/panfrost` code. The policy in the active Mesa checkout's
`AGENTS.md` prohibits AI changes to `src/panfrost` and
`src/gallium/drivers/panfrost`; Mesa's Panfrost AI policy asks contributors not
to use AI-generated patches. The request to remove ValkyrieVK's own restriction
does not override those upstream rules. AI assistance can still research,
specify, review human-authored patches, build them, and test them.

This plan is consequently an implementation-ready handoff, not a claim that
implementation has started. No changes were made to Mesa source.

## Repository audit

| Item | Observed state |
|---|---|
| Active Mesa worktree | `.work/mesa-valkyrie`, Mesa 26.3.1, clean branch `valkyrie`, HEAD `50922cf618e2747a4de0b0e40e9a7c03327a49fd` (0001 Android ICD exports) |
| Clean source checkout | `mesa/mesa-26.3.1`, version 26.3.1, HEAD `16dcf83c8e9eab5b64ba0e4db2d7c903f90681c5` |
| Existing Mesa 27 source/build | None found in local source directories, tags, or build directories |
| Existing Android build configuration | Android arm64/API 35, NDK r30; scripts select Mesa 26.3.1 |
| G1-G3 in ValkyrieVK's Mesa tree | Not implemented; the existing patch series contains only the Android ICD export change |
| Existing build evidence | The Phase 3 record reports a successful Mesa 26.3.1/API 35 build. This audit did not rebuild it or verify a Mesa 27 build. |

The current worktree and source revisions do not match the older hashes recorded
in `HANDOFF.md` and the comments in `scripts/prepare-valkyrie-tree.sh`. Reconcile
and pin the baseline before relying on those records for a new build. That
preparation script also removes its target worktree before recreating it; do not
run it over an active or valuable worktree without first preserving that tree.

The [official Mesa release notes](https://docs.mesa3d.org/relnotes.html) list
26.3.2 as the newest release observed during this audit and no 27.x release.
There is therefore no local Mesa 27 checkout or release build target to build
yet. A specific 27.x development commit/branch would need to be identified and
pinned before integration work or build claims are possible.

## G1 — Mali kbase backend

**Current gap:** PanVK instance creation only wires up DRM physical-device
enumeration. The current `pan_kmod_dev_create()` probes the DRM backends, and
`pan_kmod_dev_init()` requires a non-null `util_sync_provider`. An Android
`/dev/mali*` node is not a DRM render node, so adding a kbase backend alone
cannot make the device discoverable.

**Required implementation areas (human-authored):**

1. Add a kbase backend to `pan_kmod` with strict `KBASE_IOCTL_VERSION_CHECK`
   detection, kbase-specific device/BO/VM operations, allocator ownership, and
   correct context and fd lifecycle.
2. Add non-DRM discovery of `/dev/mali*` in PanVK without changing existing
   DRM enumeration or silently claiming unsupported devices.
3. Query and validate kbase GPU properties, map product IDs through the shared
   Panfrost model table, and gate supported architectures.
4. Implement complete memory paths needed by PanVK: allocation/free, mapping,
   import/export, commitment, execution/JIT initialization, and error paths.
5. Test discovery independently from device exposure first; then test actual
   physical-device initialization and memory operations on hardware.

The existing M1 discovery specification in
[`phase-3-integration.md`](./phase-3-integration.md) is a useful diagnostic
starting point, but it does not implement or validate a functional backend.

## G2 — PanVK v9 JM backend

**Current gap:** Mesa 26.3.1 has shared v9 Panfrost code, but the PanVK build
matrix omits v9 and its Job Manager architecture list contains only v6/v7.
The existing PanVK architecture dispatch has a v9 case in shared code, but
that does not build the missing per-architecture library or supply a working
v9 queue backend.

**Required implementation areas (human-authored):**

1. Port the v9 JM architecture/build wiring against the selected exact Mesa
   commit; do not treat enabling the arch number as a backend.
2. Implement and validate v9 physical-device limits, device setup, command
   recording, JM atom submission, queue/fence/semaphore behavior, and
   teardown.
3. Keep reported Vulkan features/extensions limited to behavior actually
   implemented and tested. Add support incrementally rather than importing a
   broad feature set from a fork.
4. Test G57 first, then other v9 products separately; record kernel/UAPI,
   firmware, GPU ID, app, and test evidence for each.

## G3 — kbase synchronization

**Important API distinction:** the Mesa 26.3.1 port needs to account for two
related but distinct synchronization layers:

* `util_sync_provider` is the mandatory `pan_kmod` abstraction consumed by
  `pan_kmod_dev_init()` and used by PanVK's DRM-syncobj-backed Vulkan sync
  type.
* PanVK's Vulkan `vk_sync_type` defines API-visible binary/timeline sync
  semantics, including pending queue work and external `SYNC_FD` operations.
  The Noysz reference patches add a CPU-backed Vulkan sync type and
  `SYNC_FD` handling; that does not by itself satisfy `pan_kmod`'s required
  `util_sync_provider`.

**Required implementation areas (human-authored):**

1. Decide and document how kbase kernel sync files, CPU completion, and Vulkan
   binary/timeline semantics map onto both APIs. Do not pass a null provider or
   disguise unsupported operations as success.
2. Define ownership, duplication, closing, timeout, reset, import/export, and
   error semantics for every sync fd and payload.
3. Ensure queue waits happen before dependent work and queue signals/fences
   become observable only after the corresponding work completes.
4. Test binary and timeline semaphores, fences, wait-any/all, timeouts,
   `SYNC_FD` import/export, fd reuse, device loss, and multi-submit ordering.
5. Measure CPU serialization and performance separately from correctness; a
   CPU-wait implementation is not evidence of asynchronous synchronization.

G3 is a prerequisite for full kbase device initialization in this Mesa
baseline. A read-only M1 probe can precede it, but a stub sync provider must
not be used to claim working G1/G2 support.

## Reference assessment

* [`zenithblue-oss/panvk-kbase-android`](../mesa/references/zenithblue-oss/panvk-kbase-android/README.md)
  provides separate `kbase-common` and `jm-v9` patch families and Android
  integration examples. Its patches target a Mesa 26.3.0-devel base and depend
  on extensive CSF families; the Phase 3 porting trial found API drift and
  patch failures against ValkyrieVK's 26.3.1 baseline.
* [`Noysz/panvk-g99-jm`](../mesa/references/Noysz/panvk-g99-jm/patches/README.md)
  contains a staged v9 JM implementation and device validation. Its own apply
  matrix marks early patches historical/superseded, and its v9 status notes
  substantial feature and correctness gaps. Use it as evidence and design
  reference, not as a ready-to-apply patch series.
* The Noysz [`kbase UAPI analysis`](../mesa/references/Noysz/panvk-g99-jm/docs/kbase-uapi-r54p1.md)
  records an observed MediaTek JM UAPI 11.46 surface. It cautions that structs
  may differ from the 11.43 public header; treat device-specific observations
  as evidence, not universal ABI guarantees.
* The Phase 3 comparison also records FristOneRR as the source lineage for
  parts of the JM port, JimVulkan as lacking v9 in its Mesa 26 line, and
  malisx2 as a separate Vulkan implementation rather than PanVK. Verify each
  source revision, file license, and base commit before any human-authored
  reuse.

## Practical sequence and gates

| Step | Work | Exit gate |
|---|---|---|
| 0. Pin target | Identify the intended Mesa 27.x source commit (or explicitly retain 26.3.1), record checksums/licenses, review its active `AGENTS.md`/`CLAUDE.md` and Panfrost policy, preserve a clean baseline, and reconcile stale build records. | Reproducible, policy-reviewed source tree and Android toolchain configuration |
| 1. M1 probe | Human-authored, read-only `/dev/mali*` probe and GPU/UAPI logging; no Vulkan device exposure or memory allocation. | Correct G57 model/UAPI logged; DRM enumeration unchanged; clean failure on unsupported nodes |
| 2. G3 design and implementation | Human-authored sync design covering both `util_sync_provider` and `vk_sync_type`, followed by focused implementations/tests. | Semantics and fd lifecycle pass host/unit tests and hardware sync tests |
| 3. G1 device bring-up | Human-authored kbase backend, discovery, properties, and complete memory lifecycle. | G57 physical device initializes, creates/uses/frees memory, and existing DRM paths regress cleanly |
| 4. G2 minimal v9 JM | Human-authored v9 build wiring and minimal queue/submit/render/compute path, then narrow feature increments. | Android arm64 build succeeds; smoke tests and selected Vulkan CTS pass without false feature reporting |
| 5. Integration and stability | Reproducible Mesa build, dependency/export checks, loader tests, Vulkan CTS, then per-app device tests and repeated lifecycle runs. | All results are recorded with exact source/build/device hashes; no unsupported pass claims |

Steps 1 and the G3/G1/G2 source changes are restricted to Mesa Panfrost code
and must be written by a human. I can continue with architecture review,
acceptance criteria, review of human-authored patches, and permitted build/test
work once a policy-compliant patch and a pinned source baseline are available.

## Current implementation-ready handoff

| Area | Permitted preparation | Required human implementation | Current gate |
|---|---|---|---|
| G1 | Kbase node and memory acceptance probe, dma-buf import tests, policy/build scripts | `pan_kmod` kbase backend, `/dev/mali*` discovery, BO/VM/context lifecycle | Probe 24/24 PASS; backend ABSENT |
| G2 | v9 job, atom, chain and exception acceptance tests | Mesa 26.3.1 v9 build wiring, JM queue/submit/command recording | Probe 2/2 PASS; PanVK v9 backend ABSENT |
| G3 | Timeline, sync-file export/import and dependency acceptance tests | Two-layer sync design for `util_sync_provider` and `vk_sync_type` | Probe 5/5 PASS; provider ABSENT |

Human patches must retain the exact Mesa 26.3.1 baseline, include a `From:`
author header, avoid `Generated-by: LLM` when touching restricted paths, and
pass `scripts/check-patch-policy.sh`.

Before applying a human patch:

1. Preserve the exact patch file and source commit used for the build.
2. Add the patch to `patches/valkyrie/series` in dependency order.
3. Run `scripts/check-patch-policy.sh patches/valkyrie/<patch>.patch`.
4. Build with `scripts/g1g3-gate.sh -s <serial> --mesa --prepare`.
5. Record the resulting `.so` hash and probe verdict in `HANDOFF.md`.

No patch for G1, G2 or G3 is currently present in the ValkyrieVK patch series.
The existing 0001 patch is limited to Android Vulkan ICD entrypoint exports and
is not a kbase, v9 or synchronization implementation.

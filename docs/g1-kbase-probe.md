# G1–G3 kbase acceptance probe (Mesa 26.3.1)

**Date:** 2026-12-15 · **Status:** built, host-tested, and **PASS on SM-A076B** (17/17 with `--events`, six runs).

## Why this exists and where it lives

The G1 backend itself (a `pan_kmod` kbase backend plus PanVK `/dev/mali*`
discovery) can only live in Mesa's `src/panfrost/`. Two upstream rules forbid
AI-written changes there:

| File | Rule |
|---|---|
| `.work/mesa-valkyrie/AGENTS.md` (also `CLAUDE.md`, and `mesa/mesa-26.3.1/AGENTS.md`), lines 20–29 | "Do not make changes to the following directories … `src/panfrost`, `src/gallium/drivers/panfrost`" |
| `mesa/mesa-26.3.1/docs/drivers/panfrost.rst`, "AI policy", lines 142–144 | "refrain from using AI to generate patches … please write the code you submit yourself" |

ValkyrieVK has no internal rule that requires humans to write G1–G3. The rules
above are the only constraint. The AI-written G1 work therefore lives in
ValkyrieVK's own MIT-licensed tree, `tools/kbase-g1-probe/`. It is a
standalone program, not a Mesa patch, and it is not meant to be pasted into
`src/panfrost`. It checks on the phone that the kernel interface the
human-written backend needs works, and it gives that backend pass/fail
acceptance tests.

## What it checks

| ID | Check | Why G1/G3 needs it |
|---|---|---|
| G1-01 | open `/dev/mali0` from the process | discovery path; SELinux/permissions |
| G1-02/03 | `GET_GPUPROPS` before any context, parse blob | `vkEnumeratePhysicalDevices` runs before a context exists |
| G1-04/05 | raw GPU ID → Panfrost `PAN_PROD_ID` → model; v9 JM gate; cores/JS/AS/VA bits | `pan_kmod_dev_props` and model lookup |
| G1-06 | JM `VERSION_CHECK` (major 11, minor negotiated); CSF detected and rejected | strict backend detection |
| G1-07/09 | `SET_FLAGS` + tracking page, context id | context creation |
| G1-08 | properties identical before/after context | can be cached at enumeration time |
| G1-10..12 | SAME_VA alloc, mmap, CPU pattern, `MEM_QUERY`, `MEM_FREE` + munmap | BO create/map/free |
| G1-13 | growable region + `MEM_COMMIT` (warning only) | heap/tiler growth |
| G1-14 | `MEM_EXEC_INIT` (warning only) | shader (EXEC_VA) allocations |
| G1-15 | `GET_CPU_GPU_TIMEINFO` monotonic | timestamp queries |
| G1-16 | 3× open/handshake/context/close | lifecycle / fd ownership |
| G3-01 | (`--events`) dependency-only atom → `BASE_JD_EVENT_DONE` with udata echoed, latency | completion path that a kbase sync provider builds on |
| G3-02 | (`--events`) two atoms with a data dependency → completion order | queue ordering semantics |
| G2-01 | (`--gpu-jobs`) v9 WRITE_VALUE job (genxml v9 Job Header/Write Value payload, core_req CS) → event DONE, job exception status DONE, value written | real GPU job submission on JM v9 |
| G2-02 | (`--gpu-jobs`) two-job chain (Next pointer, job 2 depends on job index 1) | job-chain linkage and in-chain dependencies, as PanVK JM uses |
| G3-03 | (`--sync`) `STREAM_CREATE` timeline | needed for sync_file export |
| G3-04 | (`--sync`) FENCE_TRIGGER gated by a CPU soft event (EVENT_WAIT + `SOFT_EVENT_UPDATE`): sync_file unsignaled before the gate, signaled after | `vkQueueSubmit` signal → exportable `SYNC_FD`, Android release fence |
| G3-05 | (`--sync`) FENCE_WAIT on an imported unsignaled sync_file holds a dependent atom across submits until the producer signals | `SYNC_FD` import / Android acquire fence; cross-submit waits |
| G1-17 | (`--import`) dma-buf from `/dev/dma_heap/system` → `MEM_IMPORT` UMM → mmap cookie → `MEM_QUERY` size; CPU view through kbase mapping (SIGBUS guarded) | BO import for AHB/WSI/external memory |
| G1-18 | (`--import`) v9 WRITE_VALUE into the import with an exclusive extres entry; CPU reads it through the dma-buf mmap under `DMA_BUF_IOCTL_SYNC`; release by munmap | GPU writes visible to dma-buf consumers (compositor, emulator AHB path) |
| G1-19 | (`--import`, info) same write without extres in a fresh context | whether the backend must list imported BOs on every atom |

Without `--gpu-jobs`/`--import` no GPU job chain is executed (`jc = 0`,
`core_req = BASE_JD_REQ_DEP`). No system driver is touched in any mode. The atom stride defaults to 64 bytes. That layout is
UK 11.20+ and has so far been observed only on MT6789/r54p1 (Noysz
reference). On SM-A076B (r56p0) it has to be confirmed with `--events`.

## Build and test evidence (2026-12-15, this codespace)

`scripts/build-kbase-g1-probe.sh` → exit 0 (log `logs/g1/build-kbase-g1-probe-20261215.txt`):

- `test_gpuprops` (host, ASan+UBSan): all tests passed. Covers blob parsing,
  truncation, duplicate keys, G57 `0x90930010` → `PAN_PROD_ID(9,0,3)` → G57,
  and CSF G610 marked non-JM.
- Host probe against `fake_kbase.so` (LD_PRELOAD G57/UK 11.46 emulation), all
  four modes gave the expected verdict (`logs/g1/fake-*.txt`):
  `g57` 17 pass / 0 fail; `csf` FAIL at G1-06 with CSF 1.22 identified;
  `noprops` FAIL at G1-02; `badorder` FAIL at G3-02.
- Android arm64 (NDK r30 clang, API 35, `-Wall -Wextra -Werror`, PIE,
  stripped): `tools/kbase-g1-probe/build/android-arm64/kbase-g1-probe`,
  SHA-256 `d500d1c931e4e8a8e084b5629a1506ec5cb97c0d85d19bb8069a77ea8e718f71`.

The fake only proves that the probe logic is self-consistent. It says nothing
about the real kernel.

## Device results (SM-A076B, MT6835, Android 17, kernel 6.18.21, 2026-12-15)

| Run | Binary | Result | Log |
|---|---|---|---|
| 1 | `9523830e…` | 13 pass, **1 fail**: G1-12 `MEM_FREE` on a mapped SAME_VA region → EINVAL | `logs/g1/kbase-probe-20261215T110311Z/` |
| 2 | `d500d1c9…` | 15/15 pass (no `--events`) | `…T110343Z/` |
| 3–8 | `d500d1c9…` | 17/17 pass with `--events` (×6) | `…T110344Z/`, `…T110347Z/`–`…T110351Z/` |

The fix after run 1: on this kernel the CPU mapping owns a SAME_VA region.
`munmap` releases it, and `MEM_QUERY` fails afterwards. `MEM_FREE` is only
for non-SAME_VA regions. A backend's BO-free path must follow this rule.

Confirmed on the device:
- `/dev/mali0` (`crw-rw-rw-`, `gpu_device`) opens from `adb shell`.
- GPU ID `0x90930010` → G57 r0p1. It has 2 cores, JS 0x7, AS 0xff, 48-bit VA and 40-bit PA.
- The kernel reports UK 11.46.
- The 749-byte property blob (83 entries) is identical before and after context creation.
- Growable commit and EXEC_INIT work, and GPU timestamps increase monotonically.
- The 64-byte atom is accepted. Dependency-only atoms complete with udata echoed in 13–25 µs, in dependency order.

Not covered yet:
- the app (untrusted_app) context;
- real GPU job chains;
- dma-buf/AHB import;
- kernel sync-fd fences;
- JIT.

## G2/G3 extension results (probe 0.2.0, `--all`, 2026-12-15)

All 22 checks pass in 6 out of 6 runs (`logs/g1/kbase-probe-20261215T110752Z/`,
`…T110758Z/`–`…T110802Z/`, plus `…T110850Z/` from the gate). Binary SHA-256
`222fe7d95a776d9b474a79b2345fa3af61e7e902860c90a73f49ad825f3c683a`.

- G2-01: the WRITE_VALUE job wrote `0x2a2a2a2a`. The event is `0x1` (DONE) and
  the job header's exception status is `0x1`. The Noysz reference saw
  TERMINATED (`0x4`). We did not get that with a header built to genxml v9:
  word 4 = `type << 1 | index << 16`, bit 0 clear.
- G2-02: a chain of two jobs both completed in a single atom.
- G3-04/05: the exported sync_file stayed unsignaled until the gate opened.
  An imported, unsignaled fence held the dependent atoms back, and nothing
  completed for 100 ms before the signal. Event order was 32 → 33 → 34 → 35.
- logcat showed no Mali/kbase errors, and the system driver SHA-256 is
  unchanged (`c9e12d1a…f1ad`).

## dma-buf import results (probe 0.3.0, `--all`, 2026-12-15)

`--import` (part of `--all`) covers G1-17 to G1-19. It allocates a 4-page
dma-buf from `/dev/dma_heap/system`. That node is `0444`, labelled
`dmabuf_system_heap_device`, and readable from `shell`. The probe imports the
buffer with `KBASE_IOCTL_MEM_IMPORT` (nr 22, type UMM). A v9 WRITE_VALUE job
then writes into it, and the CPU reads the result back through the dma-buf's
own mmap between `DMA_BUF_IOCTL_SYNC` start and end.

All 24 checks passed in 10 out of 10 runs with binary SHA-256
`aea9b66a5eee8be943e6b4fb34bbe474b14a748d39c1c6235d08ead7482b46c1`
(`logs/g1/kbase-probe-20261215T111723Z/`, `…T111731Z/`–`…T111738Z/`,
`…T111819Z/` from the gate, `…T111827Z/`, `…T111828Z/`). logcat showed no
Mali/kbase errors, and the system driver SHA-256 is unchanged.

Observed on SM-A076B (r56p0, UK 11.46):

- The import is accepted with CPU and GPU RD/WR plus `SAME_VA` requested.
  `out.flags` = `0x500f`: `NEED_MMAP` (bit 14) and bit 12, not `SAME_VA`.
- `out.gpu_va` is an **mmap cookie** (`0x41000` = 65 << 12), not a GPU
  address. The address `mmap(kbase_fd, cookie)` returns is the GPU VA.
  Using the cookie as a GPU address faults: TERMINATED, an earlier buggy run
  `…T111654Z/`. The zenithblue reference comment says NEED_MMAP returns a real
  GPU VA. On this kernel it does not.
- Touching the kbase CPU mapping of the import raises **SIGBUS**. The first
  build crashed on it (`…T111624Z/`, exit 135). CPU access must use the
  dma-buf mmap.
- `munmap` of the kbase mapping releases the import. `MEM_QUERY` fails
  afterwards, and no `MEM_FREE` is needed.
- With `BASE_JD_REQ_EXTERNAL_RESOURCES` and one exclusive extres entry, the
  GPU write lands (event DONE, value `0x56414c4b`), and every other word is
  unchanged.
- G1-19, informational, run in a fresh context: the same job **without**
  extres also lands. The import is GPU-mapped at import time on this kernel,
  so per-atom extres is optional here. It is still the portable choice for
  kernels built with `CONFIG_MALI_DMA_BUF_MAP_ON_DEMAND`.

## What this means for the human-written Mesa 26.3.1 patches

Facts the `src/panfrost` work can rely on for SM-A076B (r56p0, UK 11.46):

1. **G1 kmod:** identify JM with `VERSION_CHECK` nr 0 at major 11. Properties
   can be read before a context exists. Free SAME_VA BOs with `munmap`, not
   `MEM_FREE`. `MEM_COMMIT` and `EXEC_INIT` are available. The device node
   opens from the shell domain and from apps (`0666`). For BO import
   (AHB/WSI dma-bufs), take the GPU VA from `mmap(kbase_fd, out.gpu_va
   cookie)`, map the CPU view through the dma-buf fd and not the kbase
   mapping (SIGBUS), and release with `munmap`.
2. **G2 v9 JM:** submit job chains with one atom per chain (core_req CS for
   compute/write-value), using the genxml v9 header as-is.
3. **G3 sync:** the kernel provides everything a `util_sync_provider` and
   `SYNC_FD` import/export need:
   - completion events per atom;
   - DATA/ORDER dependencies;
   - FENCE_TRIGGER (export) on a STREAM_CREATE timeline;
   - FENCE_WAIT (import);
   - CPU-signalled soft events, usable for binary/timeline emulation on the
     CPU side.

   A sync provider still has to be designed in Mesa. It cannot be a null or
   stub provider.

## Integration gate

`scripts/g1g3-gate.sh -s <serial> [--mesa] [--prepare]` runs three gates:

1. the probe with `--all` on the device;
2. `scripts/check-patch-policy.sh` on every patch in the series;
3. with `--mesa`, an Android API 35 build of the 26.3.1 tree, then a check
   for a kbase backend in the resulting `.so`.

`prepare-valkyrie-tree.sh` now runs the policy check before applying each
patch. It reads the restricted list from Mesa's own `AGENTS.md`. Any patch
that touches those directories and carries `Generated-by: LLM` is rejected.

Result on 2026-12-15 (`logs/g1/g1g3-gate-20261215.txt`):

| Gate | Result |
|---|---|
| kernel | PASS |
| policy | PASS (0001) |
| mesa | PASS (incremental, exit 0, `.so` SHA-256 `938710c1…9603`) |
| kbase_backend | ABSENT, as expected until a human patch lands |

## Running it on the phone

```sh
scripts/build-kbase-g1-probe.sh
adb connect 100.104.68.4:<port>        # Tailscale ADB
scripts/run-kbase-g1-probe.sh -s 100.104.68.4:<port>
scripts/run-kbase-g1-probe.sh -s 100.104.68.4:<port> --events
scripts/run-kbase-g1-probe.sh -s 100.104.68.4:<port> --all      # + G2/G3
```

Output goes to `logs/g1/kbase-probe-<UTC>/` (`device.txt`, `probe.txt`,
`logcat-tail.txt`, `SHA256SUMS`). Questions the first device run answered
(all resolved, see above):

1. Can the `adb shell` SELinux domain open `/dev/mali0`? If G1-01 fails with
   EACCES, the probe has to run from an app context instead (Termux-style
   untrusted_app). That would be a test-harness limit, not a G1 result.
2. Does r56p0 report UK 11.x ≥ 11.46, and does it accept the 64-byte atom?
3. Are pre-context properties identical after context creation on this
   kernel (G1-08)?

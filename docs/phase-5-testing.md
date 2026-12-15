# Phase 5 — Emulator integration (opened 2026-12-15 by the user)

## 5.1 — Emulator selected: Valhall Native 2.1.0

Chosen from Phase 4 evidence: the only host where the default ValkyrieVK
package (MaliSX2 Valhall Fix v4) launches and plays FC 27 (4.3-D1, 4.3-V2),
and the user's primary target. Package `dev.nxnative.android.mali`,
version 2.1.0 (versionCode 27).

## User goal (2026-12-15)

EA SPORTS FC 27: higher performance, **35–55 fps**, and fewer stadium crowd
NPCs (the cheering supporters).

## What the logs and host docs say

Game copy: FC 27 update 1.8d.f570 (v524288), main build ID `464512B32A94DD3B`.

Already applied by Valhall Native in every 4.3 run (log `…-164100.log`):
- 60 fps unlock: `DM_FPS_TARGET=60`; "Frostbite simulation rate ForceSimRate
  30, MaxSimFps 30 → 60" and "FIFA frame regulator (target) 30 → 60 fps"
  (host row `DM_FPS_LOCK_ROWS` for build `464512b3…`). No external 60 fps
  patch is needed or would add anything. Upstream warning from the Eden
  patch author for the same mechanism: the simulation follows the frame
  rate, so below 60 fps the game runs in slow motion.
- Resolution: auto-tune already uses `DM_RES_SCALE=0.5` (1920x1080 targets
  rendered at 960x540). 0.5 is the lowest value the host accepts.
- Mali auto profile: `DM_VK_MALI_LOAD_DC=1`, `DM_VK_TEX_MEMO_WAYS=4`,
  `DM_VK_ADPF_CAP_PCT=70`, thermal guard 72 °C.

Measured (4.7): 12–18 fps, **GPU busy p50 41.5–44.7 ms per frame** with
the default driver (32.7–37.0 ms with the phone's driver). A 42 ms GPU frame
caps the rate near 24 fps even with zero CPU cost. 35 fps needs ≤ 28 ms,
55 fps ≤ 18 ms: a 35–60 % cut in GPU work beyond the half resolution
already applied.

Crowd: no host switch, cheat, or published patch reduces the FC 27 crowd
(checked: Valhall Native README, COMPATIBILITY.md, env_switches.tsv,
`dm/games/0100C49025D3E000/`; hamza-sahin/fc27-60fps-eden targets 1.8c,
build `FB81983A…`, frame rate only; the GBAtemp FPSLocker thread could not
be read, HTTP 403). Making one would mean reverse-engineering the game's
code for this build; not in ValkyrieVK's scope.

Remaining levers to test (host switches, one at a time, A/B against D1):
1. `DM_RES_SCALE_POT=1` — also scales power-of-two targets such as shadow
   maps (off by default).
2. `DM_FPS_TARGET=30` — the game's own rate: no slow motion, steadier pacing;
   caps at 30, below the user's target.
3. Driver: the phone's driver used ~20–30 % less GPU time per frame (4.7).

Sources: https://github.com/NeeKinG-bot/valhall-native (docs/env_switches.tsv,
dm/games/0100C49025D3E000/README.md), https://github.com/hamza-sahin/fc27-60fps-eden.

## 5.2-P1 — `DM_RES_SCALE_POT=1` (set 2026-12-15 17:13, user-approved)

Wrote `/sdcard/Android/data/dev.nxnative.android.mali/files/env.txt` with
the single line `DM_RES_SCALE_POT=1` (no env.txt existed before). Rollback:
delete that file. Pending: one FC 27 session with the default package; the
log must show the switch was read (`[nxlaunch] env DM_RES_SCALE_POT=1`),
then compare against D1 (12.9 fps median, GPU busy p50 44.7 ms).

### 5.2-P1 result

Evidence: `logs/phase5/5.2-P1-res-scale-pot-20261215T092422Z/`, log `…20261215-171456.log`.

| | D1 (no env.txt) | P1 (`DM_RES_SCALE_POT=1`) |
|---|---|---|
| Switch read | — | yes (`[adv] DM_RES_SCALE_POT=1 (env.txt)`) |
| Shader prewarm | 559.6 s (new cache) | **1.6 s** (cache from D1 reused) |
| fps median (p10–p90), first fifth dropped | 12.9 (9.0–15.1) | 14.1 (12.3–15.6) |
| GPU busy p50 | 44.7 ms | 43.5 ms |
| App report avg | 18.1 fps, 13 min | 16.3 fps, 9 min, 341 stutters |
| Crash | none | none (frame 8352, 544.9 s, stopped by the user) |

Result: **no meaningful gain** — 1.2 ms (≈3 %) less GPU time, inside the
spread between sessions; thermal status 2 again. env.txt removed
2026-12-15 (back to defaults).

Side result for 4.4: the shader cache **is reused** on a second start with
the same driver name (prewarm 1.6 s vs 559.6 s).

### Texture and crowd reduction (checked 2026-12-15)

User question: why not reduce textures, and the crowd still shows.
- Valhall Native `docs/env_switches.tsv` (898 switches, fetched 2026-12-15):
  no switch lowers texture size, mip level or LOD, and none skips draws or
  crowd. `DM_GFX_QUALITY` works only for games whose profile has a
  `render_cfg` row; FC 27's `dm/games/0100C49025D3E000/game.tsv` has none.
- Game mode is already handheld (`DM_OPMODE=0`) and render targets are
  already at 0.5 scale.
- Crowd and texture choices are the game's own; changing them needs a
  build-specific game patch (cheat or code patch). None is published for
  1.8d.f570; writing one means reverse-engineering FC 27, outside
  ValkyrieVK's scope.

## Phase 5 closed (2026-12-15, at the user's instruction)

The user chose not to run more sessions. `DM_FPS_TARGET=30` was approved but
**not set and not tested**; it stays an option (see the slow-motion note
above). No env.txt is on the phone.

### 5.1 — Selected: Valhall Native 2.1.0
Graphics path: Peanuts NVN→Vulkan translation; a custom Vulkan driver is
imported per app (*Settings › GPU driver*, stored under
`/data/user/0/dev.nxnative.android.mali/files/gpu_drivers/<meta name>/`).
Prerequisites: Android 13+, Vulkan 1.3, timeline semaphores, dynamic
rendering, and guest-address memory, which Valhall Native supplies through a
GPU-coherent AHardwareBuffer dmabuf alias when the driver lacks
`VK_EXT_map_memory_placed` (this is what lets MaliSX2 work).

### 5.2 — Driver bring-up vs emulator issues
| Issue | Driver or emulator | Evidence |
|---|---|---|
| Zenithblue hang, Noysz crash | driver (same in two hosts) | 4.2-Z1, pre-4.2 Valhall logs |
| MaliSX2 draws nothing in Peanuts Native, works in Valhall Native | emulator (AHB alias only in Valhall) | 4.2-M1, 4.3-V2 |
| Dual-source blend warnings | emulator/game profile (same count with system driver) | 4.6 T5 |
| 12–18 fps in FC 27 | device GPU limit (both drivers), thermal | 4.7, 5.2-P1 |

### 5.3 — Integration kept separate
ValkyrieVK changes nothing in the emulator or the driver: packages carry
unmodified third-party drivers; all emulator-side behaviour comes from
Valhall Native itself (its auto-tune and FC 27 profile). The only
emulator-side change tried, `env.txt`, is per app and was removed.

### 5.4 — Repeatable results (Valhall Native 2.1.0, FC 27 1.8d.f570, SM-A076B)
Setup: import `ValkyrieVK-MaliG57-Switch-Peanuts.zip` (SHA `5cb25c6a…`) in
*Settings › GPU driver*; app defaults (60 fps target, 0.5 render scale,
handheld, Mali auto profile); evidence by `scripts/phase4_collect.sh`.

| Run | Start-up (shader prewarm) | Session | fps median | GPU busy p50 | Crash |
|---|---|---|---|---|---|
| V2 (same library, ALT name) | 676 s, new cache | 15 min | 15.1 | 41.5 ms | no |
| D1 (default) | 560 s, new cache | 13 min | 12.9 | 44.7 ms | no |
| P1 (default + `DM_RES_SCALE_POT=1`) | **1.6 s**, cache reused | 9 min | 14.1 | 43.5 ms | no |

Known limitations: one phone and one game; first start with a new driver
name takes 9–11 min; 12–18 fps, thermally limited; no way to reduce
textures or crowd; possible slow motion below 60 fps; faux123 not pursued;
MaliPeanutGPT untested with ValkyrieVK packages.

### 5.5 — Expand gradually: no new target added
Vita3K-Plus (`org.vita3kplus.emulator`) and Eden nightly are installed, and
the Winlator / Vita3K / MaliSX2 zips are built, but none has a reproducible
test. Following the rule "add targets only when their setup and tests can
be reproduced", no target was added. Not a pass for those emulators.

**Exit gate:** met for Valhall Native on one device (documented setup,
compatibility reported apart from driver bring-up). The device is the only
one tested; "validated" means validated on SM-A076B only.

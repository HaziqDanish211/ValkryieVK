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

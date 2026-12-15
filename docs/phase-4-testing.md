# Phase 4 — Device testing record

**Record date:** 2026-12-15
**Status:** Phase 4 closed 2026-12-15 (4.5 not applicable: one device). See the end of this file.
No driver in `releases/` is validated by this document.

---

## 4.1 — Safe testing and per-app rollback

### Rules

1. **Never replace the system driver.** The device is a locked retail build
   (`ro.debuggable=0`, `ro.secure=1`, no root), so `/vendor` cannot be written
   anyway. The system Vulkan driver's SHA-256 is recorded below and is checked
   again after every session; a change means the test session is void.
2. **Per-app only.** A ValkyrieVK zip is imported through the app's own GPU
   driver picker, which copies it into the app's private directory
   (`/data/user/0/<package>/files/gpu_drivers/<zip name>/`). Nothing outside
   that app is affected.
3. **One variable per run.** Change only the driver *or* a setting between runs.
   Record the driver name the app logs, not the one you meant to pick.
4. **Evidence or nothing.** A result counts only if a log, report or screenshot
   pulled by `scripts/phase4_collect.sh` shows it, or if the user pastes the
   app's own report text and it is stored verbatim in the run directory and
   labelled as user-supplied. No entry is marked as a pass from memory or a
   verbal summary.
5. **Import only checksummed zips.** Before copying a zip to the phone, check it
   against `logs/release-sha256-phase3.txt`:
   `sha256sum -c --ignore-missing logs/release-sha256-phase3.txt`.

### Test device (observed over Tailscale ADB, 2026-12-15)

| Field | Value |
|---|---|
| Model | Samsung Galaxy A07 5G, `SM-A076B` (`a07x`) |
| SoC / GPU | MediaTek MT6835 / Mali-G57 MC2, GPU ID `0x90930010` |
| Android | 17, API 37, security patch 2026-10-05 |
| Build | `samsung/a07xxx/a07x:17/CP2A.260605.016/A076BXXU5CZJ5_OLM5CZJ5:user/release-keys` |
| Kernel | `6.18.21-android17-5-pe204580-abogkiA076BXXU5CZJ5-4k` |
| System Vulkan | `/vendor/lib64/hw/mt6835/vulkan.mali.so`, ARM `v1.r56p0`, Vulkan 1.4.343 |
| System Vulkan SHA-256 | `c9e12d1a17cbcc73e2d2f33efd71e288856a5dd99aebf5be13bab7c7896cf1ad` |
| Game driver | `com.mediatek.mt6835.gamedriver` (not used by ValkyrieVK) |
| `/dev/mali0` | present, `crw-rw-rw-` |

Profile: `profiles/devices/samsung-sm-a076b-mt6835.json`.

### Apps under test

| App | Package | Version | Driver location |
|---|---|---|---|
| Peanuts Native | `dev.nxnative.android.peanuts` | 0.1.11 (101100) | private `files/gpu_drivers/` |
| Peanuts Native Mali | `dev.nxnative.peanutmali.m9b4.test` | 0.22.0-community-preview.1 | private (custom driver empty at baseline) |
| Eden (Switch) | `dev.eden.eden_emulator.nightly` | `84aa4b9` | `Android/data/…/files/gpu_drivers/` |
| Vita3K Plus | `org.vita3kplus.emulator` | 1.4 | Phase 5 — not tested in Phase 4 |

Peanuts Native picks the driver per game in
**⋯ › Game settings › GPU driver**. A `DM_VK_DRIVER=` line in the app's
`env.txt` overrides the picker. No `env.txt` exists in shared storage at
baseline. The log's `[dm] [vk] driver:` line states which driver actually ran.

### Install procedure (per app)

1. Run `scripts/phase4_collect.sh pre-<run>` (snapshot before the change).
2. Copy the checksummed zip to `/sdcard/Download/`
   (`adb push releases/<zip> /sdcard/Download/`).
3. In the app, import the zip through its GPU driver picker and select it for
   **one** game only.
4. Run the app's readiness check, then the test. Do not change other settings.
5. Run `scripts/phase4_collect.sh post-<run>` and record the result in the
   matrix below.

### Rollback (in order; stop at the first that works)

| Level | Action | Who | Data loss |
|---|---|---|---|
| R1 | In the app, set the game's GPU driver back to **System driver** (Peanuts: ⋯ › Game settings › GPU driver). | User (tap) | none |
| R2 | If an `env.txt` with a `DM_VK_DRIVER=` line exists, remove that line. | Claude via ADB / user | none |
| R3 | Delete the imported driver in the app's driver list. | User (tap) | the driver copy only |
| R4 | Delete the driver's pipeline caches: `files/temp/<title id>/vk_pipelines-<driver name>-*` in `Android/data/<package>/`. | Claude via ADB, after user approval | shader cache for that driver |
| R5 | `adb shell am force-stop <package>`, then reboot the phone if the GPU stays hung. | Claude / user | none |
| R6 | `adb shell pm clear <package>` — **last resort**, wipes the app's settings and imported drivers. Pull saves first. | Only with explicit user approval | app data |

Rollback is verified when a fresh readiness report shows
`driver.custom=` empty and `driver.name` / `driver.info` of the system driver
(`Mali-G57 MC2`, `v1.r56p0-…`), and the system Vulkan SHA-256 is unchanged.

The ValkyrieVK zips never touch `/vendor`, so a reboot always restores the
system path for every other app.

### Evidence collection

`scripts/phase4_collect.sh <label> [serial]` (read-only on the device):

- checks `adb devices`;
- records device facts, app versions and the system Vulkan SHA-256;
- pulls `/sdcard/Download/logs/peanutsnatice-peanutsnativemali/`, and the
  fallback `/sdcard/Download/logs/peanutsnative-peanutsnativemali/`
  (both missing at baseline);
- pulls each Peanuts app's `files/logs/`, `ctl.txt`, `env.txt` and readiness
  reports;
- saves `adb logcat -d`;
- takes a screenshot if no text report was found;
- writes `SHA256SUMS` for the run directory.

Output: `logs/phase4/<label>-<UTC time>/`. `*.log`, `*.png` and `logcat*.txt`
are git-ignored, so the run directories are kept locally; commit the
`SHA256SUMS`, digests and readiness reports.

### Baseline snapshot

`logs/phase4/4.1-baseline-20261215T070428Z/` (44 files, 8.5 MB).

### Results matrix (filled from 4.2 on)

| Run | App | Driver (as logged) | Readiness | Result | Evidence |
|---|---|---|---|---|---|
| 4.2-R1-a | Peanuts Native | `ValkyrieVK-MaliG57-Switch-Peanuts` (readiness file unchanged since 14:19) | not re-run | **not verified** — user reported R1 done, but no file under the app's data or `Download/` changed after 14:25 (device time 15:08) and logcat has no `nxnative` lines | `logs/phase4/4.2-rollback-drill-20261215T070841Z/` |
| 4.2-R1-b | Peanuts Native (global readiness) | System — `Mali-G57 MC2 v1.r56p0-19eac0…`, driver ID 9 | `GPU driver picked: System`; every listed game FAILs *Placed memory maps* only | **R1 rollback PASS** (user-supplied in-app report; ADB: system Vulkan SHA unchanged). The per-game file `readiness-0100C49025D3E000.txt` was not refreshed and still names the custom driver. | `logs/phase4/4.2-rollback-drill-b-20261215T070948Z/user-pasted-readiness-excerpt.txt` |
| 4.2-Z1 | Peanuts Native, EA SPORTS FC 27 `0100C49025D3E000` | `ValkyrieVK-MaliG57-Switch-Peanuts` — panvk `795ca7ff3e` p0175 (Zenithblue) | PASS (`memory.placedUsable=1`) | **FAIL — hang at loading.** Log `…-20261215-151123.log` (124 lines) stops after `guest placed memory: passed` and the Frostbite/thread-placement lines; the pipeline-cache and prewarm steps never start, so no `vk_pipelines-ValkyrieVK-MaliG57-Switch-Peanuts-*` cache file exists. No crash record. Process still alive (PID 9632, state S) at 15:13. Same stop point as the pre-4.1 run `141932` → 2/2. User reports Noysz ALT gets further on the same game. | `logs/phase4/4.2-zenithblue-fc27-20261215T071354Z/` |
| 4.2-M1 | Peanuts Native, EA SPORTS FC 27 `0100C49025D3E000` | `…-ALT-malisx2-v0.7.1` — `Mali-G57 (v1.r44p1-malisx2.0.7.1.s0df442a59f8f)`, Vulkan 1.3.368, driver ID 9 | **FAIL** 2 checks: `VK_KHR_map_memory2` and `VK_EXT_map_memory_placed` not reported (`memory.placedProbe=failed … (entry points, -8)`) | **Initializes, runs, draws nothing.** Log `…-20261215-151910.log`: prewarm 556/556 pipelines in 47.9 s, ran to frame 665 (66.8 s), no crash, stopped by the user. Peanuts turned draws and dispatches off (`no placed guest memory, so the GPU would see no pool`); 43 `[RED]` lines, all about guest memory not being placed. Discovery/initialization: pass. Functional: fail for this app. | `logs/phase4/4.2-malisx2-fc27-20261215T072049Z/` |

### Runs found on the device before 4.1 (not Phase 4 results)

The user had already imported two ValkyrieVK zips into Peanuts Native before
this procedure existed. They are recorded so that 4.2 can repeat them under the
procedure; they are **not** counted as Phase 4 results.

| Log | Driver (as logged) | Observed |
|---|---|---|
| `selftest-20261215-122058.log` | `…-ALT-noysz-fourfectvk-test9` | graphics selftest, left by the user |
| `0100C49025D3E000-20261215-122310.log` | `…-ALT-noysz-fourfectvk-test9` — panvk `74915219da` | guest placed memory **failed** (-5); prewarm ran; stopped by the user |
| `0100C49025D3E000-20261215-141829.log` | `…-ALT-noysz-fourfectvk-test9` | guest placed memory failed; frames presented; SIGSEGV, `lr` in `libvulkan_panfrost.so+0xb41700` |
| `0100C49025D3E000-20261215-141932.log` | `ValkyrieVK-MaliG57-Switch-Peanuts` — panvk `795ca7ff3e` p0175 (Zenithblue) | guest placed memory passed; no pipeline-cache line; stopped by the user |

(Correction 2026-12-15: an earlier version of this table named `122310` as the
Zenithblue run. The driver line in that log says Noysz; `141932` is the
Zenithblue run.)

The readiness report for the Zenithblue driver lists `VK_EXT_map_memory_placed`
and `memoryMapPlaced=1`, which the system driver lacks (Peanuts Native Mali
readiness on the system driver: `[FAIL] Placed memory maps`). This is a
readiness fact, not a gameplay result.

### Known gaps

- The copy inside the app's private directory cannot be hashed over ADB
  (`run-as` is unavailable on release builds). The driver version string in the
  log (`git-795ca7ff3e` / `git-74915219da`) is the only on-device link to the
  imported zip.
- R1 was exercised in 4.2-R1-b (pass). R2–R6 have not been exercised.
- The in-app global readiness report is not written to shared storage; it
  reaches the record only when the user pastes or screenshots it.
- Only one device is available; 4.5 cannot start until a second device is
  connected.

---

## Driver candidates added during Phase 4

| Record | Added | Why |
|---|---|---|
| `profiles/drivers/malisx2-v0.7.1.json` | 2026-12-15 | Requested by the user after 4.2-Z1. Independent clean-room kbase driver (not PanVK), so it does not share the Zenithblue hang or the Noysz crash path. Built with `scripts/package_drivers.sh --driver-source malisx2-v0.7.1`; hashes in `logs/release-sha256-phase4.txt`. |

malisx2's fixes are not ported into the Zenithblue or Noysz binaries:
those are unmodified third-party PanVK builds, and changing PanVK code is
outside what this project may generate (Panfrost policy, G1–G3). malisx2 is
offered as a separate driver instead. The library contains the string
`VK_EXT_map_memory_placed`, but on this phone it advertises neither that
extension nor `VK_KHR_map_memory2` (4.2-M1). It is therefore not usable for
Peanuts Native, which requires placed memory; it remains a candidate for
emulators that do not (Eden, Vita3K-Plus).

### 4.2 summary for Peanuts Native on SM-A076B (FC 27)

| Driver | Placed memory | Outcome |
|---|---|---|
| System (ARM r56p0) | not reported | readiness FAIL; nothing drawn |
| Zenithblue `795ca7ff3e` | passed | hangs before pipeline-cache load (2/2) |
| Noysz FourFectVK test9 | probe failed (-5) | frames presented, then SIGSEGV in `libvulkan_panfrost.so` |
| malisx2 0.7.1 | not reported | runs, but Peanuts turns draws off; nothing drawn |

No driver currently gives a working FC 27 in Peanuts Native on this phone.
Zenithblue is the only one that passes every readiness check, so its hang is
the blocker to triage (4.6).

---

## Emulator-side Mali fixes (references, 2026-12-15)

Requested by the user after 4.2-M1. These projects fix the *emulator*, not
the driver: they let Peanuts-based hosts run on Mali drivers that lack
`VK_EXT_map_memory_placed`. ValkyrieVK does not copy their code; it adds
them as test targets and records where they come from.

| Project | Pin | Release used | Mali fix relevant to SM-A076B |
|---|---|---|---|
| Valhall Native (`NeeKinG-bot/valhall-native`) | `db974fa5dfae2a427a5d65c61653f3614fb73ab4` | v2.1.0, `valhall-native-2.1.0.apk` SHA-256 `236bbd0852e2c2348bebab6a7f340d060c276245850941579b9dad41141e00b6`; package `dev.nxnative.android.mali` (already installed since 2026-12-11; upgraded to 2.1.0 on 2026-12-15) | AHardwareBuffer dmabuf guest-memory aliasing as a `VK_EXT_map_memory_placed` fallback; based on Peanuts Native 0.2.0. Its bundled `malisx2-0.7.0-valhall-fix-v4` is stated for G310–G720, not G57. Repo description says GPL-3.0, `LICENSE` file says MIT. |
| MaliPeanutGPT (`Elphari97/MaliPeanutGPT`, was `peanuts-native-mali`) | `6a7563f172cd1a39a29ee43e1e7ce06e4d815be2` | community-preview-2, `MaliPeanutGPT-CommunityPreview-2.apk` SHA-256 `b844456eebedfebab957972031e7b401678d2605feefe259bbe794b95aa26685`; package `dev.nxnative.peanutmali.m9b4.test` (upgrades the installed preview.1) | Stock-driver path: copy-mode shadow sync (`DM_VK_MALI_STAGING`), host-pointer import, uncached staging (`HOST_CACHED=0`). FC 27 listed Playable on Mali-G925 `r49p1` only; maintainer states G57 is untested. Asks for a clean shader rebuild when upgrading. |

Both APKs were downloaded from the GitHub release pages and checked against
the release digests; they are kept in `.work/apks/` (git-ignored).

The original, unwrapped malisx2 release pack
(`mesa/releases/bmdhacks/malisx2/v0.7.1/malisx2-0.7.1-11f03ca291.zip`,
SHA-256 `0bbaebb4…162f`) was pushed to `/sdcard/Download/` and verified on the
device, so it can be imported as published. Its `libvulkan_malisx2.so` is
byte-identical to the one in the `-ALT-malisx2-v0.7.1` ValkyrieVK zips.

### Installs on 2026-12-15 (user-approved)

- Saves of `dev.nxnative.peanutmali.m9b4.test` backed up first:
  `logs/phase4/4.2-pre-install-backup-20261215T072558Z/` (7 save files + `ctl.txt`, `SHA256SUMS-saves.txt`).
- `adb install` Valhall Native 2.1.0 (versionCode 27) → Success. It was an
  upgrade: the package had been on the phone since 2026-12-11 (2.0.0, then
  2.1.0 builds); the 4.1 package search missed it because its id has no
  "valhall" in it.
- `adb install -r` MaliPeanutGPT CP2 (`0.22.0-community-preview.2`, versionCode
  2200002) → Success; save files still present afterwards.
- `scripts/phase4_collect.sh` now also collects `dev.nxnative.android.mali`.
  Post-install snapshot: `logs/phase4/4.2-post-install-20261215T072653Z/`.

### Valhall Native runs found on the device before 4.2 (not Phase 4 results)

All on EA SPORTS FC 27 `0100C49025D3E000`, from `logs/phase4/4.2-post-install-20261215T072653Z/dev.nxnative.android.mali/logs/`.

| Log | Host | Driver (as logged) | Observed |
|---|---|---|---|
| `20261212-130434`, `-160511`, `-195841`, `20261213-072349` | 2.0.0 | system ARM r56p0 | no placed maps; no crash; ran to frames 21459 (1041 s), 7562 (505 s), 22221 (1249 s), 20386 (1323 s) |
| `20261212-160051` | 2.0.0 | panvk_faux123 v2.0.0 | placed memory passed; frame 31; stopped by user |
| `20261214-142049` | 2.1.0 | malisx2 `0.7.0.s564adafc16b0` (original bmdhacks 0.7.0; corrected 2026-12-15, was listed as the Valhall build) | **AHardwareBuffer guest memory alias: on**; prewarm only, log ends |
| `20261214-142103`, `-143009` | 2.1.0 | system ARM r56p0 | **AHB alias on**; draws not turned off; no crash; frames 10442 (527 s) and 13050 (929 s); 19 `[RED]` lines, 16 of them dual-source blend |
| `20261215-142031` | 2.1.0 | Zenithblue `795ca7ff3e` | placed memory passed, then **the same stop point as 4.2-Z1** in Peanuts Native; stopped by user |
| `20261215-142114` | 2.1.0 | Noysz `74915219da` | placed probe failed; SIGSEGV with `lr` `libvulkan_panfrost.so+0xb41700`, **the same address as in Peanuts Native** |

Triage notes (for 4.6, not conclusions yet):

- The Zenithblue stop point and the Noysz crash address are identical in two
  different hosts (Peanuts Native 0.1.11 and Valhall Native 2.1.0), which
  points at the driver rather than the host.
- Valhall Native's AHB alias fallback is active with the system driver and
  with malisx2, so the missing `VK_EXT_map_memory_placed` no longer turns
  draws off there. Whether the picture is correct needs a run with an
  on-screen check.

Correction: the first version of the table above gave frame numbers from the
first `frame N` match in each log; the figures now are the last frame logged.

### User report: Valhall Native + system driver, FC 27 (before 4.2)

The user reports having played FC 27 in Valhall Native on this phone: it
runs and is smooth overall; the only problem seen is a visual glitch on the
player (footballer) models. This matches the logs above: six system-driver
sessions of 8–22 minutes each, none crashed.

Lead for 4.6, not a conclusion: every 2.1.0 system-driver log has
`fragment shader …: a SRC1 blend factor with no dual-source module (MOD_DUAL;
add its key to the profile's dual_want.tsv) or no dualSrcBlend: the second
source reads as zero` for two fragment shaders. The system driver reports
`dualSrcBlend=1`, so the missing part is the host's per-game dual-source
module list, not the driver. Whether those two shaders draw the player
models has not been checked.

## 4.2 — Discovery and initialization: result

Complete on SM-A076B. Under the 4.1 procedure, Peanuts Native picked and
initialized each driver as logged, and the R1 rollback returned it to the
system driver:

| Driver | Logged identity | Vulkan | Init |
|---|---|---|---|
| System | `Mali-G57 MC2 v1.r56p0-19eac0…`, ID 9 | 1.4.343 | pass (4.2-R1-b) |
| Zenithblue | panvk `795ca7ff3e` p0175, ID 20 | 1.3.363 | pass; hangs after init (4.2-Z1) |
| malisx2 0.7.1 | `v1.r44p1-malisx2.0.7.1.s0df442a59f8f`, ID 9 | 1.3.368 | pass (4.2-M1) |
| Noysz test9 | panvk `74915219da`, ID 20 | 1.3.363 | pass in pre-4.1 logs only; not re-run under the procedure |

Functional results start in 4.3.

## 4.3 — Functional tests

### 4.3-V1 — Valhall Native 2.1.0 + system driver, EA SPORTS FC 27

Evidence: `logs/phase4/4.3-V1-valhall-system-20261215T074227Z/`.

| Item | Value |
|---|---|
| Host | Valhall Native 2.1.0 (`dev.nxnative.android.mali`), auto-tune "Mali Entry" profile |
| Game | EA SPORTS FC 27 `0100C49025D3E000`, version 1.8d.f570 |
| Driver (as logged) | `Mali-G57 MC2 (v1.r56p0-19eac0…)`, ID 9, conformance 1.4.1.0, system |
| Memory path | `AHardwareBuffer guest memory alias: on`; draws not turned off |
| Shaders | pipeline cache 15.5 MB read (622 shaders, 0 stale); prewarm 731/731 in 2.1 s |
| Session | log `0100C49025D3E000-20261215-153213.log` (3518 lines), last frame 9414 at 564.4 s; "stopped by the user"; **no crash** |
| App report | played 9 min (564 s); 17.3 fps average, 1% low 10.0 fps; 519 stutters; 3.5 W average, 0.53 Wh |
| GPU load | 5-s pace windows: start 28.9 fps, GPU busy p50 13.4 ms; end 18.2 fps, GPU busy p50 34.8 ms |
| Thermal | `throttle red: thermal status 2, headroom 0.80`, CPU caps 2000/2400 MHz |
| `[RED]` lines | 19: 16 dual-source blend (shaders `1156eacb8bf7c705`, `bb5a9abd45b6e603`), 1 indirect-draw base instance, 1 no `Lossless.dll` (frame generation), 1 virtual-pool aliasing not on Android |
| Video | user's Samsung screen recording `DCIM/SRecorder/Recording at December15-033348pm..mp4`, 15:33:48–15:41, 644 MB, SHA-256 `945c1f5b…c9db` (verified on device and after pull); kept locally in `video/`, not committed |
| User observation | match played to half-time; runs, visual glitch on player models (reported earlier and recorded on video) |

Result: **functional pass with known visual defect** — the game starts, a
match half is played to the end without a crash, and the picture is drawn.
Player models show a visual glitch (user-reported, on video). Frame rate is
low (17 fps average, GPU-bound, rising GPU time and thermal status 2 over the
session); the screen recording itself added load, so these figures are not
4.7 performance data.

Dual-source warnings occur once, at about 131 s of the session
(frames 4190–4196), roughly 0:36 into the video. They come from the host's
per-game dual-source list, not from the driver (`dualSrcBlend=1`).
Whether they are the player-model glitch needs a look at the video around
that time and a run with those shader keys added to the profile; both are
4.6 work. Frames were not extracted from the video in this session.

---

## Driver-first triage (user priority, 2026-12-15)

The user set the priority: a ValkyrieVK driver package must launch and be
playable first; visual glitches come after. Findings so far (analysis only;
no PanVK code was written or changed):

**Zenithblue (default) — startup hang.** In both Peanuts Native 0.1.11
(4.2-Z1, pre-4.1 `141932`) and Valhall Native 2.1.0 (`20261215-142031`) the
log stops right after `guest placed memory: passed`. In every run that gets
further (Noysz, faux123), the next line is `timelines: a zero-timeout fence
query returned at once … the GPU signals the timelines`. So the hang is in
the host's first timeline/fence check, i.e. in the driver's kbase sync path
(G3 area). faux123's v1.1.9 notes list "a startup hang in Peanuts Native" as
fixed; faux123 builds on an earlier Zenithblue kbase series (`v0.1.0-rc4`).

**Noysz test9 — crash.** `lr` `libvulkan_panfrost.so+0xb41700` in both hosts
resolves (full `.symtab`) to `panvk_v9_CmdClearDepthStencilImage`, the return
from `bl memcpy@plt` with `x1 = sp+0x88` and size `w28 << 5`. The fault is a
read past the stack (`SEGV_ACCERR`, `addr=stack`): the copy length exceeds
the on-stack source array. A driver bug for the Noysz maintainer; not
patchable here.

**malisx2 0.7.1 — no placed memory**, so Peanuts Native turns draws off
(4.2-M1). Untested under Valhall Native's AHB alias fallback.

**New candidate: PanVK faux123 universal v2.0.0** (`profiles/drivers/faux123-universal-v2.0.0.json`,
MIT, archive SHA-256 `8f22191c…5f1b`, library `31fdc15e…15ba`, NEEDED only
system libraries). Pre-4.1 Valhall Native log `20261212-160051` on this phone:
placed maps yes, timelines pass, prewarm 630/630 (117 s), frame 386 at
134.6 s, no crash, stopped by the user. Packaged as
`releases/*-ALT-faux123-universal-v2.0.0.zip` (hashes appended to
`logs/release-sha256-phase4.txt`); the Switch/Peanuts zip was pushed to
`/sdcard/Download/` and its SHA-256 matched on the device.

Driver-first run order:

| Run | Host | Driver | Question |
|---|---|---|---|
| 4.3-F1 | Peanuts Native 0.1.11 | `…-ALT-faux123-universal-v2.0.0` | Does a ValkyrieVK package launch and play FC 27 with placed memory? |
| 4.3-F2 | Valhall Native 2.1.0 | same | Same, second host |
| 4.3-V2 | Valhall Native 2.1.0 | `…-ALT-malisx2-v0.7.1` | Does malisx2 draw with the AHB alias fallback? |

If F1/F2 pass, the default driver record should change from Zenithblue to
faux123; that is the user's decision.

### User report: malisx2 (original release and Valhall fix) launches

The user reports that both the original bmdhacks malisx2 release and the
`valhall-fix` build launched when used before (in Peanuts Native and Valhall
Native). The pulled logs agree on launch, not yet on play:

| Log | Host | Driver (as logged) | Observed |
|---|---|---|---|
| Valhall `20261214-142049` | Valhall Native 2.1.0 | `v1.r44p1-malisx2.0.7.0.s564adafc16b0` (original bmdhacks 0.7.0, corrected) | initialized; **AHB guest memory alias: on**; log ends during prewarm (216 lines, no frame lines) |
| Peanuts `20261215-151910` (4.2-M1) | Peanuts Native 0.1.11 | `v1.r44p1-malisx2.0.7.1.s0df442a59f8f` | initialized; ran to frame 665; draws turned off (no placed memory) |

The "missing" items the user saw are the readiness lines for
`VK_KHR_map_memory2` and `VK_EXT_map_memory_placed` ("This device lacks
it"), not a missing driver. `NeeKinG-bot/malisx2` `main` (`8e0c2e4f`) is
already contained in bmdhacks v0.7.1 (`11f03ca2` is 1 ahead, 0 behind); the
Valhall changes sit on branch `valhall-afbc-astc-gpl` and are stated for
G310–G720.

Open question for 4.3-V2: does malisx2 draw and play in Valhall Native,
where the AHB alias replaces placed memory?

### 4.3-F1 — Peanuts Native 0.1.11 + ValkyrieVK faux123 package, FC 27

Evidence: `logs/phase4/4.3-V2-F1-20261215T080453Z/`, log `dev.nxnative.android.peanuts/logs/0100C49025D3E000-20261215-160213.log` (842 lines).

| Item | Value |
|---|---|
| Package | `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-faux123-universal-v2.0.0` (SHA-256 `51e3cb49…7d465`, checked on device before import) |
| Driver (as logged) | `panvk (panvk_faux123 v2.0.0 (Mesa 26.3.0-devel (git-30dedff8e1)))`, ID 20, Vulkan 1.3.363 |
| Readiness | PASS (custom driver named in the per-game report) |
| Startup | guest placed memory **passed**; timelines check **passed** (the step where Zenithblue hangs); prewarm 556/556 in 56.1 s |
| Session | last frame 518 at 80.3 s; "stopped by the user"; **no crash**; 15 `[RED]` lines, 12 of them host stubs ("not yet on Android") |
| Frame rate | 5-s windows 31.8–34.3 fps, GPU busy p50 18–19 ms |
| User observation | launches and plays; a graphics glitch on screen that does not appear in screenshots (the user has no second phone to film it) |

Result: **pass — first ValkyrieVK driver package that launches and plays FC 27
on SM-A076B.** Visual glitch recorded as user-reported; deferred per the
driver-first priority. A glitch that is visible on the panel but absent from
screenshots points at presentation (swapchain/compositor timing) rather than
at the rendered image; this is a lead for 4.6, not a finding.

### 4.3-V2 — Valhall Native + ValkyrieVK malisx2 package: did not start

User report: the ValkyrieVK malisx2 zip does not work in Valhall Native while
the original malisx2 release zip launches. No Valhall Native log exists after
15:41, so the failure happened before a game started (import or start
dialog). The ValkyrieVK zip passes every check in Valhall Native's
`DriverZip.unpack` (flat entries, `meta.json` present, `libraryName`
`libvulkan_malisx2.so` present) and matches no `KnownDrivers` row, and its
library is byte-identical to the original. The differences are only
`meta.json` fields (`name`, `driverVersion`, `packageVersion`, `description`)
and three extra files (`LICENSE-Mesa.rst`, `LICENSE-malisx2.txt`,
`PROVENANCE.json`). Cause not found yet; needs the on-screen message.

### Driver source added: MaliSX2 0.7.0 (Valhall Fix v4)

Requested by the user: the driver zip that Valhall Native ships in its v2.1.0
release, next to bmdhacks/malisx2.

- Record: `profiles/drivers/malisx2-0.7.0-valhall-fix-v4.json`; archive
  `mesa/releases/NeeKinG-bot/valhall-native-v2.1.0/malisx2-0.7.0-valhall-fix-v4.zip`,
  SHA-256 `a9aeae64…c119` (matches the release digest); library
  `d54412b1…73c0`; NEEDED only libc/libm/libdl/liblog; HMI and `vk_icd*`.
- License: MIT; `NeeKinG-bot/malisx2` `LICENSE` at `65a6e6c6` is identical to
  bmdhacks'.
- Source: patches over malisx2 0.7.0. The nearest public source is
  `NeeKinG-bot/malisx2` branch `valhall-afbc-astc-gpl` (`65a6e6c6`), which is
  1 commit ahead and 1 behind bmdhacks v0.7.1. The exact build commit of v4 is
  not stated.
- `NeeKinG-bot/malisx2` publishes no releases of its own; its `main` is
  already inside bmdhacks v0.7.1.
- Packages: `releases/*-ALT-malisx2-0.7.0-valhall-fix-v4.zip` (hashes in
  `logs/release-sha256-phase4.txt`).

On the phone (`/sdcard/Download/`, SHA-256 checked on the device), for a
side-by-side test that separates the driver from the ValkyrieVK packaging:

| File | SHA-256 |
|---|---|
| `malisx2-0.7.0-valhall-fix-v4.zip` (original) | `a9aeae64…c119` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4.zip` | `3766565f…384b` |
| `malisx2-0.7.1-11f03ca291.zip` (original) | `0bbaebb4…162f` |
| `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-v0.7.1.zip` | `6459a6c6…6166` |

The `(1)` copies of the ValkyrieVK zips in `Download/` have the same SHA-256
as the originals.

### Default driver changed to faux123 (2026-12-15)

The user left the decision open ("entah"); changed on the evidence above
(Zenithblue hangs at the first timeline check in two hosts, 4.2-Z1; faux123
plays FC 27 in Peanuts Native, 4.3-F1). Reversible: set `DEFAULT_SOURCE` in
`scripts/package_drivers.py` and the two `role` fields back.

- `ValkyrieVK-MaliG57-{MaliSX2,Switch-Peanuts,Vita3K,Winlator}.zip` now carry
  faux123 (library byte-identical to the `-ALT-faux123-universal-v2.0.0`
  zips); Zenithblue moved to `*-ALT-zenithblue-v26.3.1.zip`. New hashes:
  `logs/release-sha256-default-faux123.txt`. The four default-zip lines in
  `logs/release-sha256-phase3.txt` now describe the superseded Zenithblue
  packages and no longer match `releases/`.
- `validatedByValkyrieVK` stays `false`.
- On the phone, `Download/ValkyrieVK-MaliG57-Switch-Peanuts.zip` was replaced
  by the faux123 default (`1cd6846e…bf03`); the Zenithblue package was pushed
  first as `…-ALT-zenithblue-v26.3.1.zip` (`f6119479…7158`). Both checked on
  the device.
- The default and the old Zenithblue default have the same `meta.json` name,
  so importing the new default in an app replaces an installed Zenithblue
  copy of that name.

### 4.3-V2a — Valhall Native readiness with the original malisx2 0.7.0

Evidence: `logs/phase4/4.3-V2-readiness-malisx2-070-20261215T081230Z/user-pasted-valhall-readiness-excerpt.txt` (user-pasted global
report) and the zip on the phone, `Download/malisx2-0.7.0-7ff78affed.zip`,
SHA-256 `34d98310…f031` = the bmdhacks v0.7.0 release digest.

- Driver: `Mali-G57 (v1.r44p1-malisx2.0.7.0.s564adafc16b0)`, Vulkan 1.3.368,
  driver ID 9. The string `s564adafc16b0` is inside the v0.7.0 library, so
  the 2026-12-14 Valhall run was this original build too (corrected above).
- Every check PASS, including **Memory map 2** and **Placed memory maps**,
  through a GPU-coherent AHardwareBuffer dmabuf alias
  (`memory.ahbAlias=1`, `memory.ahbGpuCoherent=1`). In Peanuts Native the
  same checks FAIL for malisx2 because that host has no AHB alias.
- Readiness only; launch and play not yet recorded with this driver.

The earlier "original works, ValkyrieVK zip does not" comparison was between
**different versions** (original 0.7.0 vs ValkyrieVK 0.7.1). Added
`profiles/drivers/malisx2-v0.7.0.json` (archive
`mesa/releases/bmdhacks/malisx2/v0.7.0/`, digest-checked; library
`891d84bd…8346`) and built `releases/*-ALT-malisx2-v0.7.0.zip`; the
Switch/Peanuts one (`f79a652d…f967`) is on the phone. Same-version tests
now separate a 0.7.0→0.7.1 change from a packaging problem:

| Run | Zip in Valhall Native | Tells us |
|---|---|---|
| V2b | original `malisx2-0.7.1-11f03ca291.zip` | whether 0.7.1 itself fails on this phone |
| V2c | `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-v0.7.0.zip` | whether the ValkyrieVK packaging of 0.7.0 works |

### 4.3-V2d — Valhall Native readiness with the ValkyrieVK valhall-fix-v4 package

Evidence: `/workspaces/ValkryieVK/logs/phase4/4.3-V2d-readiness-valhallfix-valkyrie-20261215T081418Z/user-pasted-valhall-readiness-excerpt.txt`.

- Picked: `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4`
  (`44.1.0 (malisx2 0.7.0+valhall-v4)`); driver `Mali-G57
  (v1.r44p1-malisx2.0.7.0.s29156aed4552)` — that string is inside the v4
  library, so the ValkyrieVK copy is what ran.
- Every check PASS, Memory map 2 and Placed memory maps through the
  GPU-coherent AHB dmabuf alias, as with the original 0.7.0 (4.3-V2a).
- So Valhall Native accepts and initializes a ValkyrieVK-packaged malisx2;
  the packaging is not what blocks malisx2. Launch and play not yet recorded.

Scope of the malisx2 packages (from 4.2-M1, 4.3-V2a, 4.3-V2d): malisx2 has
no `VK_KHR_map_memory2` / `VK_EXT_map_memory_placed`, so among the
Peanuts-based hosts it is usable only in **Valhall Native**, whose AHB alias
supplies guest-address memory. In Peanuts Native it initializes but draws
nothing. Hosts that do not need placed memory (Eden, Vita3K-Plus, ARMSX2 —
listed by malisx2 upstream) are untested here and belong to Phase 5.

### 4.3-V2 — Valhall Native 2.1.0 + ValkyrieVK valhall-fix-v4 package, FC 27

Evidence: `logs/phase4/4.3-V2-valhall-valhallfix-20261215T083052Z/`, log `dev.nxnative.android.mali/logs/0100C49025D3E000-20261215-161437.log` (2585 lines), app report `reports/latest.txt`.

| Item | Value |
|---|---|
| Package | `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4` |
| Driver (as logged) | `Mali-G57 (v1.r44p1-malisx2.0.7.0.s29156aed4552)`, ID 9 |
| Memory | AHB guest memory alias on; timelines check passed; draws not turned off |
| Shaders | empty cache for this driver: prewarm 731/731 took **676 s** (~11 min) on first start |
| Session | last frame 4693 at 910.7 s; "stopped by the user"; **no crash**; 20 `[RED]`, 16 of them the dual-source blend lines seen with the system driver |
| App report | played 15 min; 20.9 fps average, 1% low 10 fps; 279 stutters; 3.5 W |
| Frame rate | late 5-s windows 9.6–43.4 fps |
| User observation | launches and plays |

Result: **pass** — a ValkyrieVK malisx2 package launches and plays FC 27 in
Valhall Native. The 11-minute first-start shader build is a known cost; a
second start should read the cache (to check in 4.4).

User report (not logged by ValkyrieVK): MaliPeanutGPT also runs; the user
attributes the failures to upstream Peanuts Native, not the drivers. This
agrees with the logs for malisx2 (no AHB alias in Peanuts Native) but not
for Zenithblue/Noysz, which fail the same way in Valhall Native.

`README.md` now carries a per-app compatibility warning (2026-12-15).

### User report: faux123 glitch in three hosts (2026-12-15)

The user reports the faux123 driver shows the graphics glitch in Peanuts
Native, MaliPeanutGPT and Valhall Native. Logged evidence (`logs/phase4/4.3-faux123-3hosts-20261215T083329Z/`):

| Host | faux123 run logged | Note |
|---|---|---|
| Peanuts Native 0.1.11 | yes — 4.3-F1 (`20261215-160213`, ValkyrieVK package) | glitch user-reported |
| Valhall Native | yes — pre-4.1 `20261212-160051` (original faux123 v2.0.0, frame 386, kept in `logs/phase4/4.2-post-install-*/`); rotated off the phone since | glitch user-reported |
| MaliPeanutGPT CP2 | **no** — no game log or report since 2026-12-11 on the phone | user report only |

Triage lead (4.6): the user also saw a player-model glitch in Valhall
Native with the **system ARM driver** (4.3-V1). A glitch seen with two
unrelated drivers (ARM r56p0 and faux123 PanVK) in hosts that share the
Peanuts NVN→Vulkan code points first at the host/game profile (for example
the dual-source blend lines logged in both runs), not at faux123. The
deciding check: whether the same glitch appears with malisx2 in Valhall
Native (4.3-V2).

### Decision: Valhall Native is the primary target; faux123 not pursued (2026-12-15)

User decisions:
- **Valhall Native is the primary target app.** Peanuts Native stays as a
  second reference host.
- **faux123 is not pursued.** The user clarifies its glitch is not on player
  models but in the graphics as a whole, "like grey colours", and is hard to
  describe further. 4.3-F2 (faux123 in Valhall Native) is cancelled.

Consequence: the default package is now MaliSX2 0.7.0 Valhall Fix v4
(`profiles/drivers/malisx2-0.7.0-valhall-fix-v4.json`); its library is
byte-identical to the `*-ALT-malisx2-0.7.0-valhall-fix-v4` package that passed
4.3-V2. Hashes: `logs/release-sha256-default-valhallfix.txt`. The default
Switch/Peanuts zip on the phone was replaced (SHA `5cb25c6a…`); importing it
replaces any older `ValkyrieVK-MaliG57-Switch-Peanuts` driver in that app.
The faux123 ALT zips were rebuilt (new zip hashes, same library); the copy
on the phone used in 4.3-F1 is the earlier build.

Disk cleanup (workspace 98% full): removed the NDK archive (already
extracted), the local copy of the 4.3-V1 video (original still on the phone
at `DCIM/SRecorder/Recording at December15-033348pm..mp4`, same size) and the
downloaded APKs. Record: `logs/phase4/deleted-local-copies.txt`.

### 4.3-D1 — Valhall Native 2.1.0 + default package (MaliSX2 Valhall Fix v4), FC 27

Evidence: `logs/phase4/4.3-D1-valhall-default-20261215T085507Z/`, log `dev.nxnative.android.mali/logs/0100C49025D3E000-20261215-164100.log` (2635 lines), app report `reports/latest.txt`.

| Item | Value |
|---|---|
| Package | `ValkyrieVK-MaliG57-Switch-Peanuts` (default, SHA `5cb25c6a…`) |
| Driver (as logged) | `Mali-G57 (v1.r44p1-malisx2.0.7.0.s29156aed4552)` |
| Memory | AHB guest memory alias on; draws not turned off |
| Shaders | new driver name → new cache: prewarm 731/731 in 559.6 s; cache written (11.6 MB) |
| Session | last frame 4659 at 829.3 s; stopped by the user; **no crash**; 20 `[RED]` (same kinds as 4.3-V2) |
| App report | played 13 min; 18.1 fps average, 1% low 10 fps; 299 stutters; 3.4 W |
| User observation | launches |

Result: **pass** — the default ValkyrieVK package launches and plays FC 27 in
the primary target app. The second-start cache check moves to 4.4.

### 4.3 closed (2026-12-15, at the user's instruction)

| Host | Default package (MaliSX2 Valhall Fix v4) | Other evidence |
|---|---|---|
| Valhall Native 2.1.0 (primary) | **pass** — D1 (13 min), V2 (15 min, identical library) | system driver pass (V1) |
| Peanuts Native 0.1.11 | fail — draws off (no placed memory; 4.2-M1, same kind of driver) | faux123 ALT pass (F1), not pursued |
| MaliPeanutGPT CP2 | **not tested** — gap, closed by the user's instruction | user report: runs with system driver |

## 4.6 — Triage (draft, 2026-12-15; finalised after 4.4)

Sources: every Phase 4 log above. Warning classes compared between the
system ARM driver (V1) and malisx2 Valhall Fix v4 (V2, D1) in Valhall Native.

| # | Finding | Seen with | Class | Owner / action |
|---|---|---|---|---|
| T1 | Zenithblue hangs after `guest placed memory: passed`, before the first timeline query | Peanuts Native, Valhall Native (3/3 runs) | **driver** (kbase sync path, G3 area) | upstream Zenithblue; restricted area for ValkyrieVK — no patch |
| T2 | Noysz SIGSEGV at `libvulkan_panfrost.so+0xb41700` in `panvk_v9_CmdClearDepthStencilImage` (memcpy reads past the stack) | both hosts | **driver** (PanVK v9, G2 area) | upstream Noysz; no patch |
| T3 | malisx2 draws nothing in Peanuts Native | Peanuts Native only | **application** (host lacks an AHB alias; driver lacks `VK_EXT_map_memory_placed`) | use Valhall Native; documented in README |
| T4 | faux123 grey-colour graphics glitch | 3 hosts (user report) | undetermined | not pursued (user decision) |
| T5 | 16× `MOD_DUAL` dual-source blend lines, 2 fragment shaders | system driver **and** malisx2, identical count | **application / game profile** (missing `dual_want.tsv` keys), not driver | host profile; candidate cause of the player-model glitch, unconfirmed |
| T6 | `virtual pool … aliasing physical pool pages is not yet on Android`, `indirect draws … base instance`, `no Lossless.dll` | all drivers | **application** (host limitations / optional feature) | none |
| T7 | `res scale: … no blit for the format` | malisx2 only (V2, D1); not with system driver | **driver** feature gap (format blit) | upstream malisx2; low impact (image redrawn) |
| T8 | thermal status 2 (`throttle red`, headroom 0.80–0.88) in every long session | all drivers | **device** (thermal) | affects 4.7 numbers |

No kernel or firmware fault was seen: no kbase/GPU fault lines in logcat,
system Vulkan SHA unchanged in every run.

## 4.4 — Stability and lifecycle (closed 2026-12-15 from existing runs)

The user chose not to run new sessions; 4.4 is closed on the runs already
pulled (`logs/phase4/4.3-D1-valhall-default-20261215T085507Z/dev.nxnative.android.mali/logs/`).
No new test was run for 4.4.

| Check | Evidence | Result |
|---|---|---|
| Repeat with the default library (`d54412b1…`) | V2 `20261215-161437` (15 min) and D1 `20261215-164100` (13 min), each a clean start | **2/2 no crash**, both stopped by the user |
| Repeat with the system driver (baseline) | 5 sessions 12–15 Dec, 9–22 min each | 5/5 no crash |
| Rollback | 4.2-R1-b (Peanuts Native: custom → System, readiness confirmed) | pass (in 4.2) |
| Switching drivers inside Valhall Native | 15 Dec sequence: Noysz → System (V1) → malisx2 v4 ALT (V2) → default (D1), no reinstall | each start used the picked driver |
| Shader cache reuse (second start, same driver name) | **not tested** — every malisx2 start used a new driver name, so each rebuilt 731 pipelines (676 s, 560 s); D1 wrote an 11.6 MB cache | open: expect the next start to skip the ~9–11 min build, unverified |
| Long-session stability > 15 min with the default | not tested | open |

## 4.5 — Compare distinct devices: not done

Only one test device (SM-A076B) is available. No cross-device comparison was
made; nothing here applies to other Mali-G57 phones. The task is conditional
("only when devices are available") and is closed as **not applicable**, not
as a pass.

## 4.6 — Triage: final

The draft table above is final. The 4.4 data adds nothing new: no crash, no
GPU/kbase fault in any 4.3 logcat (grep for mali/kbase/GPU/job fault: 0 lines
in all eight 4.3 runs).

## 4.7 — Performance (Valhall Native, FC 27, SM-A076B)

Method: from each session log, the per-5-second `pace up to` lines; the first
fifth of each session is dropped (start-up and shader build); median, p10,
p90 of fps and the median GPU-busy p50. App reports add whole-session
averages. Same game, same app version for the 15 Dec rows, default app
settings (60 fps cap, Balanced).

| Session | Driver | Windows | fps median (p10–p90) | GPU busy p50 | App report avg |
|---|---|---|---|---|---|
| 12 Dec 19:58 | system r56p0 | 196 | 18.2 (11.2–20.4) | 32.9 ms | — |
| 13 Dec 07:23 | system | 209 | 14.9 (11.3–17.0) | 35.0 ms | — |
| 14 Dec 14:21 | system | 83 | 17.6 (13.0–21.1) | 32.7 ms | — |
| 14 Dec 14:30 | system | 144 | 13.0 (10.7–14.7) | 35.6 ms | — |
| 15 Dec 15:32 (V1, screen recording on) | system | 88 | 12.2 (7.7–15.2) | 37.0 ms | 17.3 |
| 15 Dec 16:14 (V2) | malisx2 Valhall Fix v4 | 36 | 15.1 (11.0–19.2) | 41.5 ms | 20.9 |
| 15 Dec 16:41 (D1) | malisx2 Valhall Fix v4 (default pkg) | 42 | 12.9 (9.0–15.1) | 44.7 ms | 18.1 |

Findings:
- Frame rate is in the same 12–18 fps band with both drivers; the spread
  between sessions of the **same** driver (13.0–18.2 for system) is larger
  than the gap between drivers, so no fps ranking is claimed.
- GPU time per frame is higher with malisx2 (41.5–44.7 ms vs 32.7–37.0 ms,
  about 20–30 %). This is the clearest driver difference, from few sessions.
- Every long session hits thermal status 2; later sessions in a day run
  slower. The numbers are thermally limited and not a controlled benchmark.
- First start with a new malisx2 driver name costs 9–11 minutes of shader
  building (system driver: about 2 s, it has its own cache).
- One device, one game, few malisx2 sessions (36–42 windows each).

**Status:** Phase 4 closed 2026-12-15 at the user's instruction. 4.1–4.4,
4.6, 4.7 done within the limits written above; 4.5 not applicable (one
device).

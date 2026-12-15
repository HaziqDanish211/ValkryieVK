# Installing and removing a ValkyrieVK driver package

ValkyrieVK packages are per-app driver zips. Each one is imported inside an
emulator and used by that emulator only. A package never replaces the
phone's own Vulkan driver, and no root is needed.

**Tested on one phone only:** Samsung Galaxy A07 5G (SM-A076B, MT6835 /
Mali-G57 MC2, Android 17). On other phones it may not work. See
[what was tested](release-records.md).

## 1. Check that your phone fits

| Requirement | How to check |
|---|---|
| Arm Mali-G57 GPU on a MediaTek or Samsung chip, using the Mali kbase kernel driver | Your emulator's readiness report shows `Mali-G57` |
| Android 10 (API 29) or newer; Valhall Native needs Android 13 | Settings › About phone |
| A 64-bit ARM phone (`arm64-v8a`) | Readiness report |
| About 1 GB of free storage for the shader cache | Settings › Storage |

## 2. Choose the package

| App | Package | Status on the test phone |
|---|---|---|
| **Valhall Native 2.1.0** (recommended) | `ValkyrieVK-MaliG57-Switch-Peanuts.zip` (0.2.0: malisx2 0.7.1 + Valhall fix) | plays EA SPORTS FC 27 at 12–18 fps |
| Valhall Native 2.1.0, fallback | `ValkyrieVK-MaliG57-Switch-Peanuts-ALT-malisx2-0.7.0-valhall-fix-v4.zip` (the 0.1.0 default) | plays FC 27 at 12–18 fps |
| Peanuts Native 0.1.11 | **not supported**: the default draws nothing there | see the [compatibility warning](../README.md) |
| MaliPeanutGPT, Eden, Vita3K, Winlator, ARMSX2 | the `-Vita3K`, `-Winlator` and `-MaliSX2` zips exist | **not tested** |

Only the default driver is released. Packages with other drivers (faux123,
malisx2 0.7.0/0.7.1, Zenithblue, Noysz) were removed on 2026-12-15 because
they hang, crash, draw nothing or show a graphics glitch on the test phone.
They can still be rebuilt with `scripts/package_drivers.sh --driver-source <id>`.

## 3. Verify the download

Compare the zip's SHA-256 with the value in
[`logs/release-sha256.txt`](../logs/release-sha256.txt):

```sh
sha256sum ValkyrieVK-MaliG57-Switch-Peanuts.zip
```

Each zip contains `meta.json`, the driver library, its license files and
`PROVENANCE.json`. `PROVENANCE.json` names the upstream source
and the library's SHA-256.

## 4. Install in Valhall Native

1. Copy the zip to the phone, for example to `Download/`.
2. In Valhall Native, open **Settings › GPU driver**, import the zip, and
   pick it.
3. Start the game. **The first start builds every shader and takes about
   3–4 minutes with the 0.2.0 default (9–11 with Valhall Fix v4).** Do not close the app during this step. Later starts read
   the cache and take seconds.
4. If you want to report a result, the app's readiness report and its
   session report (in `Android/data/dev.nxnative.android.mali/files/`) hold
   what is needed.

Importing a zip with the same name replaces the previous copy of that
driver in the app.

## 5. If something goes wrong: rollback

Try these in order and stop at the first that works.

| Step | What to do | What you lose |
|---|---|---|
| R1 | In the app, set **GPU driver** back to **System**. | nothing |
| R2 | If you made an `env.txt` in the app's folder, delete it, or delete its `DM_VK_DRIVER=` line. | nothing |
| R3 | Delete the imported driver from the app's driver list. | that driver copy |
| R4 | Delete that driver's shader cache, the `files/temp/<title id>/vk_pipelines-<driver name>-*` files in `Android/data/<app>/`. | its shader cache |
| R5 | Force-stop the app. If the screen stays frozen, restart the phone. | nothing |
| R6 | **Last resort:** clear the app's data (Settings › Apps). **Back up your saves first.** | the app's settings, drivers and saves |

Rollback has worked when the readiness report shows the phone's own driver
(on the test phone: `Mali-G57 MC2`, `v1.r56p0-…`) and no custom driver.
Other apps are never affected, because the package lives inside one app.

## Known limitations

- One phone, one game tested.
- EA SPORTS FC 27 runs at 12–18 fps on Mali-G57 MC2. The limit is the GPU.
  Below 60 fps the game may run in slow motion.
- Crowd and texture detail cannot be lowered from the emulator.
- Each new driver name needs another shader build (3–4 min with the 0.2.0 default).

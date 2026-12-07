# Phase 4: Software Validation (Hardware Optional)

**Record date:** 2026-12-07

## Status

- **Hardware testing is optional and is not a Phase 4 blocker.** Continue with
  source, build, loader-package, and regression checks locally; users do not
  need to install or repeatedly copy artifacts to a phone.
- The Android arm64/API 35 ICD builds and exports
  `vk_icdGetInstanceProcAddr`. In the user's one Termux run, the loader accepted
  the ICD and created a Vulkan instance, but physical-device enumeration
  returned `VK_ERROR_INITIALIZATION_FAILED` (`-3`). `/dev/mali0` is present
  with permissive Unix mode bits, while Termux runs in the SELinux
  `untrusted_app` domain. SELinux denial is a possible cause, not confirmed.
- No more device attempts are required for the current software-validation
  scope. Do not treat source reports or another project's test results as
  ValkyrieVK runtime evidence.

**Correction:** the ICD built before this fix never searched `/dev/mali*`.
`HAVE_PAN_KMOD_KBASE` reached only the kmod library, so PanVK discovery was
compiled out and `kbase_kmod_is_device()` always returned false. The earlier
enumeration failure is therefore not evidence of an SELinux denial. A rebuilt
ICD has not been tested yet, and KBase devices still do not expose
`VK_KHR_swapchain` or `VK_KHR_external_memory_fd`.

The experimental KBase backend is not release-ready. Never install or replace
a system Vulkan driver.

## Software validation scope

The current Phase 4 exit gate is reproducible software evidence:

- Android arm64 build succeeds with the documented configuration.
- ICD exports and manifest fields match the process-local loader interface.
- Packaged shared-library dependencies and license notices are present.
- The Peanuts Native/MaliPeanutGPT `meta.json` ZIP format is validated locally;
  app installation is separate from GPU runtime success.
- Source changes are compared with the relevant pinned Mesa/PanVK references.
- Regression-sensitive code paths receive focused build or host-side tests
  where they can run without a Mali kernel device.

These checks do **not** prove KBase initialization, GPU enumeration,
workloads, stability, Vulkan conformance, or performance. Physical-device
results are optional future evidence and must be recorded separately.

The generated import archive is
`artifacts/ValkyrieVK-G57-PanVK-Android-driver.zip`. It includes
`libvulkan_panfrost.so`, `libdrm.so`, `libc++_shared.so`, and a flat
`meta.json` with `libraryName` for the documented app importers.

Use the open-source PanVK/Mesa projects listed in the README and the Phase 0–3
compatibility record to compare implementation approaches and reported device
coverage. For each comparison, record the repository, exact revision, license,
and whether a result is independently reproduced. Peanuts Native and
MaliPeanutGPT support importing custom GPU-driver ZIPs with a `meta.json` and
`libraryName`; their shader/NUP import is a separate feature. A successful ZIP
import is packaging evidence, not proof of PanVK runtime compatibility.

## 4.1 Safe testing and rollback

### Before testing

1. Use a spare or test device with a full battery and at least 20% free
   storage. Do not use a primary device for the first runtime test.
2. Back up user data and vendor partition data. A driver test must not be
   assumed to be isolated from the rest of Android.
3. Record the current build, bootloader state, Android release/API level,
   kernel release, kbase driver/uAPI version, GPU ID, and Vulkan driver
   selection before installing anything.
4. Preserve the original ICD, loader configuration, system properties,
   application/package data, and `adb shell` diagnostics in a dated folder.
5. Verify that recovery is available through the device vendor, bootloader,
   recovery mode, or previously downloaded stock software before proceeding.
6. Do not clear test evidence, application data, or reboot into recovery while
   a test is in progress.

The host inventory script performs read-only collection:

```sh
scripts/collect-g57-device-info.sh
scripts/collect-g57-device-info.sh <output-directory>
```

The script uses `adb` and never flashes, repartitions, installs APKs, changes
system properties, or removes applications.

### Installation boundary

No Phase 4 result permits a direct global replacement of the vendor Vulkan
ICD. Install only through a user-controlled test package or test `android.mk`
layout with the loader pointed at ValkyrieVK. If the loader cannot expose the
test driver, stop and collect loader/SELinux/logcat diagnostics instead.

Before installation, record:

- exact ValkyrieVK commit;
- Mesa 26.3.1 source archive SHA-256;
- Android artifact SHA-256 and ELF/AArch64 target;
- KBase option: enabled or disabled;
- profile/file used, if any;
- loader variables and property overrides used;
- application and Vulkan test package versions.

Do not use profiles to spoof a GPU ID or capability. Profile fields describe
reported or measured evidence only.

### Rollback

If a device freezes, fails to boot, loses display output, cannot recover via
normal reboot, or triggers repeated kernel crashes:

1. Stop testing and disconnect all test-only profiles/APKs where possible.
2. Reboot once from the normal boot menu. Do not repeat rapid automatic loads.
3. Restore the original test package/ICD and loader configuration only if the
   system remains accessible.
4. Reboot and verify the vendor Vulkan ICD is selected before further testing.
5. If the system is inaccessible or unstable, use vendor-authorized recovery
   or restore the previously verified stock image.
6. Record the final recovery method and do not claim the driver works until
   the vendor baseline is restored and tested.

No reboot loop, boot failure, kernel panic, or display loss should be worked
around by masking the first failure. Kernel logs and reproduction context are
required evidence.

## Optional future hardware evidence

Each test session must retain a unique session folder containing:

- device/build/kernel/Android inventory;
- complete GPU ID and `/dev/mali*` discovery;
- exact ValkyrieVK and Mesa artifact hashes;
- `vulkaninfo` output or the equivalent loader error;
- `logcat`, kernel/kbase diagnostics, and crash/reboot state;
- test command and ordered pass/fail output;
- start/end timestamps and software revisions;
- pass/fail classification and whether the result reproduced.

Test progression must follow this order:

1. baseline vendor ICD discovery and initialization;
2. clean ValkyrieVK ICD discovery and initialization;
3. one known graphics workload;
4. lifecycle and repeated start/stop;
5. distinct devices and kernel/userspace stacks;
6. targeted CTS only after basic correctness and stability;
7. performance only after correctness and repeated stability.

Evidence classification:

- `build-tested-by-ValkyrieVK`;
- `initialization-tested-by-ValkyrieVK`;
- `workload-tested-by-ValkyrieVK`;
- `repeatability-tested-by-ValkyrieVK`.

Passing a single workload on one unit is not a universal G57 result and is not
Vulkan conformance evidence. Vulkan CTS pass counts must remain clearly
separate from maintainer reports and must retain exact test package/configuration
pins.

## Optional hardware reference procedure

The following instructions are for a future, voluntary device test only. They
are not required for current Phase 4 work; do not repeat the Termux test unless
the user explicitly decides to resume hardware validation.

### Discovery and initialization

The first experimental Android arm64/API 35 KBase-enabled ICD is available in
`artifacts/g57-android-api35/`. It is not installable as a system driver. A
no-root Termux enumeration probe is provided for a process-local test:

1. Download/extract the artifact bundle into a private Termux directory.
   Keep both `libc++_shared.so` and `libvulkan_panfrost.so` beside the
   manifest. The ICD must export `vk_icdGetInstanceProcAddr` for the
   process-local Termux loader.
2. Install only the Termux test dependencies:

   ```sh
   pkg install clang vulkan-headers vulkan-loader-generic libdrm
   ```

3. Compile the C probe and point this process at the test ICD:

   ```sh
   clang -Wall -Wextra -o g57-vulkan-enumerate g57-vulkan-enumerate.c -lvulkan
   export LD_LIBRARY_PATH="$PWD:$PREFIX/lib"
   export VK_DRIVER_FILES="$PWD/panfrost_icd.termux.json"
   ./g57-vulkan-enumerate
   ```

These settings affect only the current Termux shell. Do not copy the ICD into
Android system/vendor directories, set global properties, use root, or replace
the OEM driver. This is experimental code that submits KBase ioctls; if the
probe hangs, the phone freezes, or the kernel reports a fault, stop and do not
repeat it. Enumeration is not a workload or stability pass.

The host ADB runner remains available when a computer is later available:

```sh
scripts/run-g57-validation.sh
scripts/run-g57-validation.sh <artifact.so> <session-directory>
```

The runner first records the inventory, then checks:

- exactly one authorized ADB device is connected;
- `/dev/mali*` nodes exist;
- Mali/kbase diagnostics identify the device;
- the selected Vulkan ICD and `vulkaninfo` output are captured;
- the artifact hash and repository revision are recorded.

No physical-device pass may be inferred from an ELF build or a host build.

### Functional workloads

Run only small, repeatable workloads with exact packages and checksums:

- native `vkvia` or equivalent Vulkan API smoke;
- a simple triangle or clear-and-present workload;
- a compute dispatch workload;
- a fence/semaphore wait/signal workload;
- a clean image and buffer lifecycle workload.

For each workload, retain its source/package revision, command line,
stdout/stderr, logcat slice, kernel slice, exit code, and reboot state.

### Stability and lifecycle

Repeat each passing workload for at least five clean application starts.
Test process destroy/recreate, queue idle and device wait, app/background
switching, rapid create/destroy cycles, and one longer soak run. Separate
application failures from driver crashes and kernel faults.

No result is valid if the device rebooted unless reboot-free recovery and
repeatability are demonstrated afterward.

### Cross-device matrix

Keep rows for separately identified devices and kernels. The repository matrix
template is `profiles/g57/phase4-validation-matrix.json`. A row must include:
device, exact SoC/GPU ID, kbase/uAPI/kernel release, Android/API/loader,
artifact hash, test package hashes, pass/fail counts, and log/session paths.

Do not merge a pass from one device into another profile. A second device
only raises evidence if the implementation and test process are repeatable.

### Hardware triage

Every failure needs a primary category:

- `artifact/build`;
- `loader/install`;
- `KBase KMD/kernel`;
- `PanVK v9 command stream`;
- `synchronization`;
- `memory/VM/address-space`;
- `WSI/userspace`;
- `firmware/vendor`;
- `test application`;
- `unknown`.

Attach a minimal reproduction, exact first failing call, logcat/kbase excerpt,
relevant commit diff, and next non-destructive test.

### Performance

Performance work starts only after initialization, workloads, lifecycle, and
multi-device reproducibility. Record clock/thermal state, app package,
resolution, frame count, run duration, and at least three runs. Report medians
and variance; do not publish a single run or trade device stability for a
benchmark.

## Gate state

| Gate | Status | Current evidence |
|---|---|---|
| Gate | Status | Current evidence |
|---|---|---|
| 4.1 | Complete | Safe boundary: no system ICD replacement or root required |
| 4.2 | Complete for packaging | Android ICD builds; entrypoint and manifest verified; loader accepted ICD and created an instance |
| 4.3 | In progress | Add focused, reproducible local software checks |
| 4.4 | In progress | Compare source with pinned open-source references; upstream reports are not ValkyrieVK passes |
| 4.5 | Ready | Software triage and evidence policy documented |
| Hardware runtime | Optional / unresolved | Termux instance creation succeeded; physical-device enumeration returned -3; exact KBase/SELinux cause unknown |
| Workloads, lifecycle, performance | Deferred | Require hardware and are outside the current software-validation exit gate |

Only captured results may be marked complete. Software validation must never be
described as hardware compatibility or Vulkan conformance.

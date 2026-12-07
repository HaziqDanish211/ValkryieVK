# Phase 0–1: Research and Mesa Baseline

**Record date:** 2026-12-06
**Status:** Phase 0 and the Phase 1 baseline-build gate are complete. Android
arm64/API 35 compile artifacts were produced for both clean upstream Mesa and
the separate Zenithblue comparison tree. Neither artifact has been tested on a
device; this is not evidence of G57 runtime support or Vulkan conformance.

This record separates upstream facts, project-maintainer reports, and
ValkyrieVK validation. Repository descriptions and test results below are
references, not independent proof that a feature works.

## Initial scope

- **GPU:** Arm Mali-G57 (Valhall v9), initially focused on the Job Manager
  (JM) path.
- **Support strategy:** one reusable G57-family path, with device-specific
  requirements tracked as profiles and compatibility evidence. “Universal”
  does not mean every G57 device is supported without validation.
- **Kernel interface:** Android `kbase` JM. Device-specific uAPI versions and
  userspace/display paths must be recorded separately.
- **Mesa baseline:** official bug-fix release `mesa-26.3.1`,
  commit `fec8830e9c94b1d67f3d8469467d5529fb2978cd`. Mesa's release notes
  describe 26.3.1 as a bug-fix update to 26.3.0.
- **Initial userspace target:** Android/Termux, arm64-v8a, API 35, Mali-G57
  kbase JM. API 35 was selected for these baseline builds; API 29 remains
  unverified and is not implied by Zenithblue's script default.
- **Toolchain pin:** official Android NDK r30 (`30.0.16248370`), Clang
  21.0.0, Meson 1.5.0, and Ninja 1.11.1. The NDK archive's published SHA-1 is
  `5107f898313790e449e87eee2183d9a20602dee9`.

The official [Panfrost/PanVK documentation](https://docs.mesa3d.org/drivers/panfrost.html)
describes PanVK as experimental and does not list Vulkan support for G57 in its
hardware table. That upstream status is separate from the experiments reported
by the device-focused projects below.

## Reference inventory

Moving branch heads were recorded on 2026-12-06. Use the commit or tag—not
`main`/`master`—when reproducing a comparison.

| Reference | Revision recorded | Role and evidence classification | License/provenance status |
|---|---|---|---|
| [Mesa upstream](https://gitlab.freedesktop.org/mesa/mesa) | `mesa-26.3.1`, `fec8830e9c94b1d67f3d8469467d5529fb2978cd` | Selected clean baseline: official bug-fix release, before any community patch. | Mesa has file-level license/copyright notices; preserve them and check the files actually changed. |
| [Mesa source archive](https://archive.mesa3d.org/) | `mesa-26.3.1.tar.xz`; SHA-256 `4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961` | Official release tarball for a reproducible source download. | Same Mesa source notices apply. |
| [Mesa 26.3.0 source browser](https://elixir.bootlin.com/mesa/mesa-26.3.0/source) | `mesa-26.3.0` | User-supplied read-only browser, one Mesa patch release behind the selected baseline. Do not use it to inspect 26.3.1-only changes. | Same Mesa source notices apply. |
| [mexicanbr0auth/mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57) | `669c3a0d24a4e6266b80f853356f4ed79a5e329c` | Direct G57 MC2 / kbase JM reference. Its README reports Android/Termux, uAPI 11.46, initialization and rendering tests, and an unresolved sampled-texture/WSI issue. These remain maintainer-reported results. | No top-level license file or GitHub license detected. Do not copy until applicable file licenses are established. |
| [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm) | Test 9: `7f28e47db6e50215fbe2935cecaf048f23d6dbfb` | G57 MC2 / Helio G99 reference. The prerelease reports 3,754 Pass / 1,890 NotSupported / 14 Fail among 5,658 tracked CTS cases, explicitly not Vulkan conformance. | No top-level license file or GitHub license detected. Do not copy without permission/licensing clarification. |
| [FristOneRR PanVK Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver) | User-listed v1.2.0-beta, `769c439209ace62f3b6b2f070dd976e85d15030e` | User-listed beta package; latest v3.7.0 is based on Mesa 27.0.0-devel and is outside this Mesa-26-only scope. | Driver repo reports MIT; linked source repo has no detected top-level license and documents copied-code ancestry. Do not assume the source tree is cleared for reuse. |
| [FristOneRR PanVK Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source) | `v1.2.0-beta`, `efd07bab401b263a9ac114560ecdb9a2934f5d43` | Source/provenance research. The README itself discloses code matches and credits to other PanVK projects; inspect its history and file-level origins before any reuse. | No top-level license detected. The tag exists, but a GitHub Release for this source tag was not found. |
| [Vtgamer998/PanVK-v9-Driver](https://github.com/Vtgamer998/PanVK-v9-Driver) | `3731808843e295591137f3eed17b02f136d46c10` | Mali-G68 MC4 / Valhall v9 reference, not the initial G57 target. | No top-level license file or GitHub license detected. Research only unless licensing and relevance are established. |
| [0x8055/panvk-g52-oppo-a38](https://github.com/0x8055/panvk-g52-oppo-a38) | `c23d479ada9964ee9c4f55ca625d418488465103` | Mali-G52 / Oppo A38 device-specific research, outside initial G57 scope. | No top-level license file or GitHub license detected. Research only. |
| [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android) | Release `panvk-kbase-v26.3.1`, `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc` (published 2026-10-31) | Mesa-26 Android kbase release pipeline with pinned upstream source and patch-series hash. Its final 122i worklog reports PanProbe 41/41 and PanPlay 1–9 on one Lenovo TB336FU Mali-G57 MC2; this remains maintainer-reported evidence, not conformance or multi-device proof. The `g57-v9-jm` profile JSON still describes an earlier 1/17 probe, so the tag's G57 metadata is internally inconsistent. Android package SHA-256: `0c61ef0cdd5c9314715c4a0cc34a5929dbd727ce7a30545b947577e83600b900`. | `NOTICE.md` documents mixed licensing: repository tooling MIT, Mesa-derived patches retain Mesa terms, and vendored kbase UAPI headers are GPL-2.0 WITH Linux-syscall-note. Audit patch origins and retain notices before reuse. |
| [funnymdzz/mesa](https://github.com/funnymdzz/mesa) | `6598829019c0746aa8e473b4ae1c980cbfa6ea4b` | Mesa fork; useful for comparing PanVK changes against its upstream base. | GitHub identifies it as a fork but detects no repository license. Mesa file notices do not automatically license undocumented fork changes. |
| [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk) | Mesa-26 tag v1.3.0, `fb3b49d016544c19d83e558462f2d29470e77c28` | Non-prerelease Mesa 26.3.0-devel source release, but its release notes describe Bifrost-only support. G57/Valhall support appears in v1.4.0 after moving to Mesa 27.0.0-devel, so it is not a Mesa-26 G57 implementation candidate. | MIT license found; preserve Mesa and project notices. |
| [bmdhacks/malisx2](https://github.com/bmdhacks/malisx2) | `a307d86028d2f46a3860311ac463d57ab59df0cc` | Broader Mali/kbase implementation reference; assess each change for G57 relevance and correctness. | GitHub reports `NOASSERTION`; no reuse until licensing is clarified. |
| [apexspan-svg/mesa-panvk-mali-g57](https://github.com/apexspan-svg/mesa-panvk-mali-g57) | v1.3.0, `24db5f50a3a34dfff1cec5034b811a1f3e07350f` | Direct G57 MC2 / Dimensity 6300 release with checksummed assets, JM/WSI/workload claims and benchmark comparisons. Experimental and evidenced on a narrower device set. | MIT `LICENSE` found. The file states Mesa's original notices still apply to Mesa files. |
| [ZyqDriversMali starting revision](https://github.com/HaziqDanish211/ZyqDriversMali/tree/f6f231b994f15addd40a5d40a35b522371d2e72) | `f6f231b994f15addd40a5d40a35b522371d2e720` | Prior project source and build-path reference. Its README pins a Mesa `26.3.0-devel` commit and a community patch series; this differs from the clean release baseline selected above. | Repository MIT license; its README points to `driver/THIRD_PARTY_NOTICES.md`. Preserve those notices if the prior source is migrated. |

### Findings and reuse rules

1. G57 projects describe different devices, kbase uAPI versions, display paths,
   Android userspaces, and workloads. A successful result on one device is not
   evidence of universal G57 compatibility.
2. G99/G68/G52 references can help explain related architecture or interfaces,
   but their hardware-specific code is not automatically suitable for G57.
3. Some source repositories do not state a license, and one source README
   explicitly documents code copied from other projects. Missing license
   metadata is not permission to copy.
4. No code from community driver forks has been copied into ValkyrieVK.
   The official Mesa 26.3.1 source is vendored separately in `mesa/` from
   its checksum-verified release archive, with the original notices retained.
   Repositories without a clear license are recorded as **not approved for
   code reuse**; this is a provenance result, not a claim that their code is
   open source.
5. Before reusing any code, record its exact source commit, compare the
   relevant file and history with Mesa and other credited sources, confirm
   license compatibility, retain copyright/license notices, and document the
   reason for the change and its tests. Prefer a small attributable patch over
   wholesale source replacement.
6. **Phase 0–1 comparison set:** keep upstream Mesa as the clean baseline and
   use Zenithblue, Noysz/panvk-g99-jm, and Apexspan as separate references
   only. Do not combine their patch stacks or copy their code into ValkyrieVK
   in these phases; record each source's evidence and limitations
   independently.

### Stability decision

- **Use Mesa 26.3.1 as the clean Phase 1 baseline**, not ZyqDriversMali's
  modified tree and not a development snapshot. The official release notes
  call 26.3.1 a bug-fix release after 26.3.0.
- **Do not call any community G57 driver stable or universal.** Mesa's current
  upstream Panfrost table has no Vulkan entry for G57; it describes PanVK
  support as experimental where applicable.
- **Preferred Mesa-26 G57 comparison reference (not an implementation
  dependency):** Zenithblue
  `panvk-kbase-v26.3.1`. It has an immutable release tag, exact upstream
  Mesa/patch-series pins, a G57 JM profile, build/validation scripts, and
  published G57 test evidence. Important version distinction: the release
  label is `v26.3.1`, but its own release notes identify the built driver as
  Mesa `26.3.0-devel` (`git-795ca7ff3e`, patch `p0175`); it is not a build of
  the official Mesa `mesa-26.3.1` tag.
- Zenithblue reports G57 MC2 tests on one device (Lenovo TB336FU), including
  PanProbe 41/41 and PanPlay scenarios 1–9 in its final 122i worklog. Its
  `g57-v9-jm.json` profile still reports an earlier PanProbe 1/17 result and
  says the profile is not in the universal ICD. Treat the conflicting
  in-repository records as a provenance caveat; neither report proves
  universal G57 support or Vulkan conformance.
- Apexspan v1.3.0 remains a separate secondary Mesa-26 G57 comparison
  reference (MIT, Mesa 26.3.0-devel, G57 MC2 / Dimensity 6300). Its release is
  experimental and narrower in device/build evidence than Zenithblue.
- JimVulkan v1.3.0 is MIT and Mesa-26-based, but its tagged release is
  Bifrost-focused; the later G57-capable release moved to Mesa 27, outside the
  requested scope.
- Noysz Test 9 is a Mali-G99 JM comparison reference with detailed test
  counts, but is a prerelease with no detected source license; it is not direct
  G57 implementation evidence. FristOneRR v3.7.0 is a published package, but
  its source provenance needs a separate file-level licensing review.
  mexicanbr0auth's G57 tree is Mesa 26.3.0-devel but has no detected license
  and reports an unresolved WSI issue. These remain research-only.

## Phase 1 baseline procedure

The baseline must be built from a clean Mesa checkout before importing any
community patches. The command shape below follows the
[Mesa build documentation](https://docs.mesa3d.org/meson.html) and
[Panfrost build documentation](https://docs.mesa3d.org/drivers/panfrost.html).
The following exact configuration was built successfully on the native host;
it disables window-system and OpenGL targets and does not produce or validate
an Android build.

```sh
curl -fLO https://archive.mesa3d.org/mesa-26.3.1.tar.xz
echo "4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961  mesa-26.3.1.tar.xz" | sha256sum --check
tar -xf mesa-26.3.1.tar.xz
meson setup build mesa-26.3.1 \
  -Dvulkan-drivers=panfrost -Dgallium-drivers=panfrost -Dplatforms= \
  -Dopengl=false -Dglx=disabled -Degl=disabled -Dgles1=disabled -Dgles2=disabled
meson configure build
ninja -C build
```

Host build result: Mesa `26.3.1`, GCC `13.3.0`, Meson `1.5.0`, Ninja `1.11.1`,
LLVM `18.1.3`, and `glslangValidator 15.1.0`; `ninja` completed successfully.
The host `libvulkan_panfrost.so` is x86_64, SHA-256
`05b8719b4229209f1b70d7c793740621dea9a3ef810c3ff3357d7e18e935627e`.
Other generated host tools include `panfrost_compile` and `mesa_clc`.

The separately built Zenithblue comparison tree uses Mesa
`5a07217f034b3e50d8c7c7794f97a2df1742613b` plus its pinned release patches.
Its documented preparation script applied 228 base patches and 170 `jm-v7-wip`
patches (`p0175`, resulting tree HEAD `158a9662bae0a217e23d9085a7a0e6814206af40`).
The native Meson build completed; its x86_64 `libvulkan_panfrost.so` SHA-256 is
`0939bceb2c32617d1e9763e56e688186e718b9d48a2c218c801faec4e9b4ac77`. This
build is a compile check of the community patch stack, not an Android binary.
The patch preparation reported a trailing-whitespace warning in
`jm-v9/002-panvk-v9-valhall-jm-backend.patch`, but completed without patch
offset/fuzz failures.

### Android arm64/API 35 builds

The Android cross-builds used the official Android NDK r30
(`30.0.16248370`) with its `aarch64-linux-android35-clang` compiler (Clang
21.0.0). The upstream Mesa 26.3.1 archive was independently configured from
the clean source tree using Meson 1.5.0 and Ninja 1.11.1; the cross-file
selected Android/Bionic, AArch64 little-endian, and API 35. The relevant
Meson options were `buildtype=release`, `platforms=android`,
`android-stub=true`, `gallium-drivers=`, `vulkan-drivers=panfrost`,
`mesa-clc=system`, `precomp-compiler=system`, with OpenGL, EGL, GLES, GLX,
GBM, libunwind, and zstd disabled. Ninja completed all 1,113 build steps.

The Zenithblue Android comparison build used its pinned Mesa/patch worktree
and `scripts/build-android.sh --profile g57-v9-jm --api 35 --ndk
/tmp/valkyrievk-phase1-android-ndk/android-ndk-r30`, with the NDK-built
dependencies and host code-generation tools. It also completed successfully.
The release worktree is a comparison build, not source imported into this
repository.

| Android artifact | ELF target | SHA-256 | Result |
|---|---|---|---|
| Upstream Mesa 26.3.1 `libvulkan_panfrost.so` | ELF64, little-endian AArch64 | `169d2fbf2ed572fd01c405ce20776b253e4ac5cf944cf6a9cd37b779ac7d2252` | Cross-build succeeded; unstripped |
| Zenithblue G57 comparison `libvulkan_panfrost.so` | ELF64, little-endian AArch64 | `3945c93b82c5d2a7e53f6afdd10f2d6e6064add58d93ef1312e2edeae6893ace` | Android build succeeded; stripped |

The complete Mesa worktree is also preserved in the repository under `mesa/`:
`mesa-26.3.1/` is the unmodified upstream source, `mesa-26.3.1.tar.xz` is the
verified release archive, `build-headless/` and `build-android-api35/` are the
successful build directories, and `build/` plus `build-no-llvm/` are earlier
incomplete configuration attempts. Generated build files retain paths and
toolchain assumptions from the original environment, so they are evidence
and not portable build directories. The NDK, dependencies, and original
temporary worktree remain under `/tmp`, outside this repository. No community
driver fork patches were copied in. Successful compilation and ELF
inspection do not establish driver loading, Vulkan functionality, G57
operation, or conformance; no physical-device runtime test was performed.

### Current environment snapshot

The host is Ubuntu 24.04.5, x86_64, with Git 2.56.0, Clang 18.1.3, GCC 13.3.0,
Python 3.14.2, LLVM 18.1.3, Bison 3.8.2, Flex 2.6.4, Ninja 1.11.1, and
`glslangValidator` 15.1.0. Meson 1.5.0 was installed in a temporary Python
virtual environment because Ubuntu's Meson 1.3.2 is below Mesa 26.3.1's
minimum. The LLVM-SPIR-V and Clang development libraries required for
configuration were installed from Ubuntu packages.

The official Mesa 26.3.1 archive was fetched to
`/tmp/valkyrievk-phase1-mesa-26.3.1/`, checksum-verified, extracted, configured,
and built successfully as described above. The Zenithblue tag and pinned Mesa
base/patch stack were separately fetched and built under `/tmp`. Android API
35 cross-builds completed with NDK r30 as recorded above. Device-specific
kernel/uAPI, driver loading, and runtime behavior remain unverified.

### Current gates

- **Phase 0.1:** initial reference inventory and classification recorded above.
- **Phase 0.2:** source revisions and known/unknown license status are
  recorded; sources without clear licensing are excluded from code reuse.
  Recheck file-level notices before any future patch is copied.
- **Phase 0.3:** initial claim classification is complete; independent
  reproduction on matching devices remains open.
- **Phase 1.1:** complete. Mesa 26.3.1 source commit/archive checksum,
  Android arm64 target, and API 35 baseline target are pinned. API 29 is not
  claimed or tested.
- **G57 comparison build (not imported):** Zenithblue
  release `panvk-kbase-v26.3.1`, Mesa base `5a07217f034b3e50d8c7c7794f97a2df1742613b`
  (`26.3.0-devel`), patch-series ID
  `sha256:374b7b830111a848515d3e0ec41a60b902bc57938deb420ecea7de8a03f58ecd`.
- **Phase 1.2:** complete. Host and Android toolchains, NDK revision, API,
  build system versions, and relevant build options are recorded above.
- **Phase 1.3:** complete. Unmodified Mesa 26.3.1 built for native x86_64 and
  Android arm64/API 35. The separate Zenithblue comparison tree also built
  for both targets.
- **Phase 1.4:** complete for the recorded build environment. The upstream
  build used the checksum-verified official archive in an out-of-tree build;
  Zenithblue used its immutable release and pinned Mesa/patch stack in a
  separate worktree. A second-machine reproduction is not claimed.
- **Phase 1.5:** complete for compile evidence. Host and Android artifact
  hashes, target architectures, configurations, and build outcomes are
  recorded above. Device runtime and compatibility remain unverified.

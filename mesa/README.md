# Mesa and PanVK source snapshots

This directory separates the clean upstream baseline from downstream source
references and their published build outputs. The snapshots are for research;
they are not merged, installed, or asserted to work together.

## Layout

- `mesa-26.3.1/` — clean official Mesa 26.3.1 source, extracted from the
  checksum-verified upstream release archive.
- `source-archives/mesa-26.3.1.tar.xz` — the original upstream archive; its
  SHA-256 is recorded below.
- `references/` — source snapshots at the immutable revisions listed below.
  Upstream source files, copyright notices, licenses, and project evidence are
  preserved as published.
- `releases/` — published release assets for the matching reference projects.
  These binaries are untrusted research artifacts; they have not been run.
- `builds/upstream/` — previously recorded clean Mesa baseline build
  directories for native x86_64 and Android arm64/API 35. They are tied to the
  original host/toolchain and were copied from baseline workspace commit
  `c236a10`, not rebuilt here.

The Zenithblue release's checksum manifest also lists its PanPlay and PanProbe
APK dependencies; those assets are included so the published checksums can be
verified. They are separate applications, not PanVK driver outputs.

## Reference pins

| Directory | Source | Revision |
|---|---|---|
| `references/zenithblue-oss/panvk-kbase-android/` | [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android) | `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc` |
| `references/FristOneRR-Admin/FristOneRR-Panvk-Source/` | [FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source) | `efd07bab401b263a9ac114560ecdb9a2934f5d43` |
| `references/Noysz/panvk-g99-jm/` | [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm) | `7f28e47db6e50215fbe2935cecaf048f23d6dbfb` |
| `references/bmdhacks/malisx2/` | [bmdhacks/malisx2](https://github.com/bmdhacks/malisx2) | `07bfdbfd86a726f8bcc12e72f1c52c41d0bb8958` (`v0.6.2`) |
| `references/JimVulkan/mali-panvk/` | [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk) | `fb3b49d016544c19d83e558462f2d29470e77c28` (`v1.3.0`) |

These are source snapshots, not full Git clones; history remains available at
the linked repositories and pinned revisions. Noysz identifies licensing and
attribution per source patch. The FristOneRR source documents Mesa and
third-party code origins. Follow those file-level notices; do not treat a
project-level license as replacing Mesa or another contributor's terms.

## Baseline and evidence

- Mesa tag: `mesa-26.3.1`, source commit
  `fec8830e9c94b1d67f3d8469467d5529fb2978cd`.
- Official source archive SHA-256:
  `4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961`.
- Android baseline target: arm64-v8a, API 35, NDK r30
  (`30.0.16248370`).
- Recorded upstream Android ICD SHA-256:
  `169d2fbf2ed572fd01c405ce20776b253e4ac5cf944cf6a9cd37b779ac7d2252`.
- Recorded native x86_64 ICD SHA-256:
  `05b8719b4229209f1b70d7c793740621dea9a3ef810c3ff3357d7e18e935627e`.

The copied build directories are generated evidence and contain machine-local
paths. Build completion does not prove that the ICD loads, discovers a G57,
renders a cube, or passes Vulkan conformance. See
[`../docs/phase-0-2-research-and-integration-plan.md`](../docs/phase-0-2-research-and-integration-plan.md)
for the integration recommendation and evidence limits.

These snapshots and artifacts occupy several gigabytes. The baseline native
ICD and PanPlay APK each exceed GitHub's 100 MB per-file limit for regular Git
pushes. Keep these large outputs out of an ordinary commit; publish them as
release assets or use Git LFS if they need to be hosted in this repository.

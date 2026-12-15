# Driver sources

ValkyrieVK does not write the Mali-G57 kernel-interface or v9 code itself (see
the Mesa/Panfrost AI policy in `CLAUDE.md`). Packages carry a third-party
driver binary, unchanged. ValkyrieVK verifies, credits, packages and tests it.

| File | Role | Why |
|---|---|---|
| `zenithblue-v26.3.1.json` | alternative (default until 2026-12-15) | minApi 29, no libdrm/libc++ dependency, published source pin and license notice |
| `noysz-fourfectvk-test9.json` | alternative | G57/G99-specific test build; bundles its own libraries |
| `malisx2-v0.7.0.json` | alternative | bmdhacks malisx2 0.7.0 (MIT); the version seen passing Valhall Native readiness on SM-A076B |
| `malisx2-v0.7.1.json` | alternative | Independent clean-room kbase driver (bmdhacks/malisx2, MIT); `libvulkan_malisx2.so`, needs only libc/libm/libdl/liblog |
| `faux123-universal-v2.0.0.json` | alternative, not pursued | PanVK faux123 universal (MIT), Zenithblue rc4 kbase series + faux123 fixes; only PanVK build seen passing placed memory and the timeline check on SM-A076B |
| `malisx2-0.7.0-valhall-fix-v4.json` | **default** (since 2026-12-15, second change) | MaliSX2 0.7.0 patched for Valhall Native (as shipped in its v2.1.0 release), MIT; stated for G310–G720 |

Not used: FristOneRR v1.2.0-beta (`minApi` 36, needs `libdrm.so`,
`libzstd.so.1` and `libc++_shared.so`, none of them bundled), and
JimVulkan v1.3.0 (no v9 support in its Mesa-26 line).

`scripts/package_drivers.sh` checks `archiveSha256` and every listed file hash
before packaging. A `null` hash means "copy if present"; license and readme
files are not hashed.

Default changed 2026-12-15: Zenithblue hangs at the first timeline check on
SM-A076B in two hosts (Phase 4.2-Z1); faux123 launches and plays FC 27 in
Peanuts Native (4.3-F1). Neither is validated by ValkyrieVK.

Default changed again 2026-12-15 (user decision): Valhall Native is the
primary target app, where MaliSX2 0.7.0 Valhall Fix v4 launches and plays FC 27
(4.3-V2). faux123 is not pursued: the user sees a grey-colour graphics glitch
with it in Peanuts Native, MaliPeanutGPT and Valhall Native.

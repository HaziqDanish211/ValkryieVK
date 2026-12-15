# Driver sources

ValkyrieVK does not write the Mali-G57 kernel-interface or v9 code itself (see
the Mesa/Panfrost AI policy in `CLAUDE.md`). Packages carry a third-party
driver binary, unchanged. ValkyrieVK verifies, credits, packages and tests it.

| File | Role | Why |
|---|---|---|
| `zenithblue-v26.3.1.json` | default | minApi 29, no libdrm/libc++ dependency, published source pin and license notice |
| `noysz-fourfectvk-test9.json` | alternative | G57/G99-specific test build; bundles its own libraries |
| `malisx2-v0.7.1.json` | alternative | Independent clean-room kbase driver (bmdhacks/malisx2, MIT); `libvulkan_malisx2.so`, needs only libc/libm/libdl/liblog |
| `faux123-universal-v2.0.0.json` | alternative | PanVK faux123 universal (MIT), Zenithblue rc4 kbase series + faux123 fixes; only PanVK build seen passing placed memory and the timeline check on SM-A076B |
| `malisx2-0.7.0-valhall-fix-v4.json` | alternative | MaliSX2 0.7.0 patched for Valhall Native (as shipped in its v2.1.0 release), MIT; stated for G310–G720 |

Not used: FristOneRR v1.2.0-beta (`minApi` 36, needs `libdrm.so`,
`libzstd.so.1` and `libc++_shared.so`, none of them bundled), and
JimVulkan v1.3.0 (no v9 support in its Mesa-26 line).

`scripts/package_drivers.sh` checks `archiveSha256` and every listed file hash
before packaging. A `null` hash means "copy if present"; license and readme
files are not hashed.

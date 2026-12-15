#!/usr/bin/env python3
"""Build ValkyrieVK Adrenotools .zip packages, one per emulator profile.

Driver sources (see profiles/drivers/README.md):
  default                      third-party driver from profiles/drivers/<id>.json
  --driver-source <id>         pick another driver source record
  --local-build [path]         ValkyrieVK's own Mesa build (loader tests only)
  --out-dir DIR                where zips go (default: releases/)

Every package for one run carries the same driver binary. Emulator profiles
only change names and metadata.
"""
import argparse
import hashlib
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
NDK_BIN = ROOT / ".tools/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin"
DEFAULT_SOURCE = "malisx2-0.7.1-valhall-valkyrievk"
PACKAGE_VERSION = "0.2.0"
LOCAL_BUILD = ROOT / "mesa/builds/valkyrie-android-api35-patched/src/panfrost/vulkan/libvulkan_panfrost.so"

# Libraries an Adrenotools-loaded Vulkan HAL module may take from the system.
SYSTEM_LIBS = {
    "libc.so", "libm.so", "libdl.so", "liblog.so", "libz.so",
    "libnativewindow.so", "libsync.so", "libhardware.so", "libvulkan.so",
    "libandroid.so",
}


def die(msg):
    sys.exit(f"package_drivers: {msg}")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def tool(name, *args):
    exe = NDK_BIN / name
    if not exe.exists():
        die(f"NDK tool not found: {exe}")
    return subprocess.run([str(exe), *args], check=True, capture_output=True, text=True).stdout


def check_driver(staging, library):
    so = staging / library
    if "AArch64" not in tool("llvm-readelf", "-h", str(so)):
        die("driver is not AArch64")
    exports = tool("llvm-nm", "-D", "--defined-only", str(so)).split()
    if "HMI" not in exports:
        die("driver does not export HMI (Android HAL entry point)")
    needed = [l.split("[")[1].rstrip("]") for l in tool("llvm-readelf", "-d", str(so)).splitlines()
              if "(NEEDED)" in l]
    missing = [n for n in needed if n not in SYSTEM_LIBS and not (staging / n).exists()]
    if missing:
        die(f"driver needs libraries that are neither system nor bundled: {missing}")
    return needed, "/dev/mali" in so.read_bytes().decode("latin-1")


def stage_third_party(src, staging):
    archive = ROOT / src["archive"]
    if not archive.exists():
        die(f"archive missing: {archive}")
    if sha256(archive) != src["archiveSha256"]:
        die(f"archive checksum mismatch: {archive}")
    with zipfile.ZipFile(archive) as z:
        names = set(z.namelist())
        for name, digest in src["files"].items():
            if name not in names:
                if digest:
                    die(f"{name} missing from {archive.name}")
                continue
            target = staging / name
            target.write_bytes(z.read(name))
            if digest and sha256(target) != digest:
                die(f"checksum mismatch for {name} in {archive.name}")
    for dest, rel in src.get("licenseFiles", {}).items():
        target = staging / dest
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / rel, target)


def stage_local(path, staging, allow_no_kbase):
    if not path.exists():
        die(f"local build not found: {path}")
    shutil.copyfile(path, staging / "libvulkan_panfrost.so")
    shutil.copyfile(ROOT / "mesa/mesa-26.3.1/docs/license.rst", staging / "LICENSE-Mesa.rst")
    return {
        "id": "valkyrievk-local",
        "role": "local",
        "displayName": "ValkyrieVK Mesa 26.3.1 build",
        "upstream": "https://gitlab.freedesktop.org/mesa/mesa/-/tags/mesa-26.3.1",
        "sourceCommit": "fec8830e9c94b1d67f3d8469467d5529fb2978cd + patches/valkyrie/series",
        "minApi": 35,
        "driverVersion": "Mesa 26.3.1 (PanVK, ValkyrieVK)",
        "allowNoKbase": allow_no_kbase,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--driver-source", default=DEFAULT_SOURCE)
    ap.add_argument("--local-build", nargs="?", const=str(LOCAL_BUILD))
    ap.add_argument("--allow-no-kbase", action="store_true")
    ap.add_argument("--out-dir", default=str(ROOT / "releases"))
    args = ap.parse_args()

    out_dir = pathlib.Path(args.out_dir)
    out_dir.mkdir(exist_ok=True)
    profiles = sorted((ROOT / "profiles/emulators").glob("*.json"))
    if not profiles:
        die("no emulator profiles")

    with tempfile.TemporaryDirectory() as tmp:
        base = pathlib.Path(tmp) / "driver"
        base.mkdir()
        if args.local_build:
            src = stage_local(pathlib.Path(args.local_build), base, args.allow_no_kbase)
        else:
            rec = ROOT / "profiles/drivers" / f"{args.driver_source}.json"
            if not rec.exists():
                die(f"unknown driver source: {args.driver_source}")
            src = json.loads(rec.read_text())
            stage_third_party(src, base)

        library = src.get("library", "libvulkan_panfrost.so")
        needed, has_kbase = check_driver(base, library)
        if not has_kbase and not (args.local_build and args.allow_no_kbase):
            die("driver has no Mali kbase backend; it cannot find a Mali-G57 on Android")

        if src["role"] == "default":
            suffix = ""
        elif src["role"] == "local":
            suffix = "" if has_kbase else "-NO-KBASE-TEST"
            suffix = "-LOCAL" + suffix
        else:
            suffix = "-ALT-" + src["id"]

        driver_sha = sha256(base / library)
        for prof_path in profiles:
            prof = json.loads(prof_path.read_text())
            name = prof["package"] + suffix
            credit = (f"Driver: {src['displayName']}" +
                      (f" ({src['upstream']})" if src.get("upstream") else ""))
            meta = {
                "schemaVersion": 1,
                "name": name,
                "description": f"{prof['displayName']}. {credit}. Unvalidated by ValkyrieVK."
                               if has_kbase else
                               f"{prof['displayName']}. LOADER TEST ONLY: no Mali kbase backend.",
                "author": "ValkyrieVK (packaging); driver by its upstream authors",
                "packageVersion": PACKAGE_VERSION,
                "vendor": src.get("vendor", "Mesa"),
                "driverVersion": src["driverVersion"],
                "minApi": src["minApi"],
                "libraryName": library,
            }
            prov = {
                "profile": prof["id"],
                "targets": [t["name"] for t in prof["targets"]],
                "driverSource": src["id"],
                "driverUpstream": src.get("upstream"),
                "driverSourceCommit": src.get("sourceCommit"),
                "driverArchiveSha256": src.get("archiveSha256"),
                "driverSha256": driver_sha,
                "needed": needed,
                "kbaseBackend": has_kbase,
                "modifiedByValkyrieVK": src.get("modifiedByValkyrieVK", src["role"] == "local"),
                "validatedByValkyrieVK": False,
            }
            stage = pathlib.Path(tmp) / name
            shutil.copytree(base, stage)
            (stage / "meta.json").write_text(json.dumps(meta, indent=2) + "\n")
            (stage / "PROVENANCE.json").write_text(json.dumps(prov, indent=2) + "\n")
            out = out_dir / f"{name}.zip"
            out.unlink(missing_ok=True)
            with zipfile.ZipFile(out, "w") as z:
                for f in sorted(stage.rglob("*")):
                    if f.is_file():
                        info = zipfile.ZipInfo(f.relative_to(stage).as_posix(),
                                               date_time=(1980, 1, 1, 0, 0, 0))
                        info.compress_type = zipfile.ZIP_DEFLATED
                        info.external_attr = 0o644 << 16
                        info.create_system = 3
                        z.writestr(info, f.read_bytes(), compresslevel=9)
            print(f"Created {out}")


if __name__ == "__main__":
    main()

# Reporting a result

A report is only useful if it says exactly what ran. Please include:

1. **Phone**: model, chip, GPU (from the emulator's readiness report),
   Android version, kernel (`Settings › About phone › Software information`).
2. **Package**: zip name and its SHA-256 (compare with
   `logs/release-sha256.txt`).
3. **App**: emulator name and version, and the GPU driver it says it picked.
4. **Game**: title, title ID and update version.
5. **Result**: does not start / starts but no picture / hangs / crashes /
   plays. For "plays": roughly how long, and what looks wrong.
6. **Files**: the app's readiness report and the session log. In Valhall
   Native they are in `Android/data/dev.nxnative.android.mali/files/`
   (`readiness-<title id>.txt`, `logs/<title id>-<date>.log`,
   `reports/latest.txt`).

Maintainers with ADB access can collect all of this with
`scripts/phase4_collect.sh <label> [serial]`.

Triage sorts each report into driver, application (emulator or game
profile), device (thermal, memory), kernel/firmware, or test setup, as in
[Phase 4.6](phase-4-testing.md). Driver faults go to the driver's upstream
project; ValkyrieVK does not patch drivers.

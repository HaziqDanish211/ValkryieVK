# kbase-g1-probe

A standalone Android arm64 acceptance probe for the Mali kbase (Job Manager)
interface that ValkyrieVK's G1 kbase backend needs. It is MIT-licensed
ValkyrieVK code. It is not Mesa code and it does not change any driver.

- `kbase_uapi.h`: minimal kbase JM ABI (UK 11.x)
- `gpuprops.[ch]`: GET_GPUPROPS blob parser and GPU-ID → Panfrost model lookup
- `kbase_g1_probe.c`: the probe (checks G1-01..19, G2-01..02, G3-01..05; `--all`; `--import` covers dma-buf import G1-17..19)
- `test_gpuprops.c`: host unit tests
- `fake_kbase.c`: host-only LD_PRELOAD fake kbase node used to test the probe

Build and test: `scripts/build-kbase-g1-probe.sh`. Run on the device:
`scripts/run-kbase-g1-probe.sh [-s serial] [--events]`. Details and
evidence: [`docs/g1-kbase-probe.md`](../../docs/g1-kbase-probe.md).

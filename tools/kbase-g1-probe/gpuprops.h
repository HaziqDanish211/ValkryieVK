/* SPDX-License-Identifier: MIT */
#ifndef VALKYRIE_GPUPROPS_H
#define VALKYRIE_GPUPROPS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum kbase_gpuprop {
   KBASE_GPUPROP_PRODUCT_ID = 1,
   KBASE_GPUPROP_VERSION_STATUS = 2,
   KBASE_GPUPROP_MINOR_REVISION = 3,
   KBASE_GPUPROP_MAJOR_REVISION = 4,
   KBASE_GPUPROP_GPU_FREQ_KHZ_MAX = 6,
   KBASE_GPUPROP_L2_LOG2_CACHE_SIZE = 14,
   KBASE_GPUPROP_L2_NUM_L2_SLICES = 15,
   KBASE_GPUPROP_MAX_THREADS = 18,
   KBASE_GPUPROP_RAW_SHADER_PRESENT = 25,
   KBASE_GPUPROP_RAW_TILER_PRESENT = 26,
   KBASE_GPUPROP_RAW_L2_PRESENT = 27,
   KBASE_GPUPROP_RAW_CORE_FEATURES = 30,
   KBASE_GPUPROP_RAW_MEM_FEATURES = 31,
   KBASE_GPUPROP_RAW_MMU_FEATURES = 32,
   KBASE_GPUPROP_RAW_AS_PRESENT = 33,
   KBASE_GPUPROP_RAW_JS_PRESENT = 34,
   KBASE_GPUPROP_RAW_TILER_FEATURES = 51,
   KBASE_GPUPROP_RAW_GPU_ID = 55,
   KBASE_GPUPROP_RAW_THREAD_FEATURES = 59,
   KBASE_GPUPROP_RAW_COHERENCY_MODE = 60,
   KBASE_GPUPROP_NUM_EXEC_ENGINES = 82,
   KBASE_GPUPROP_RAW_THREAD_TLS_ALLOC = 83,
   KBASE_GPUPROP_TLS_ALLOC = 84,
   KBASE_GPUPROP_RAW_GPU_FEATURES = 85,
   KBASE_GPUPROP_MAX_ID = 128,
};

struct kbase_gpuprops {
   uint64_t value[KBASE_GPUPROP_MAX_ID];
   bool present[KBASE_GPUPROP_MAX_ID];
   unsigned count;
   unsigned unknown_ids;
};

enum gpuprops_parse_result {
   GPUPROPS_OK = 0,
   GPUPROPS_TRUNCATED,
   GPUPROPS_DUPLICATE,
   GPUPROPS_EMPTY,
};

enum gpuprops_parse_result gpuprops_parse(const uint8_t *buf, size_t size,
                                          struct kbase_gpuprops *props);
const char *gpuprops_parse_result_str(enum gpuprops_parse_result r);
bool gpuprops_get(const struct kbase_gpuprops *props, unsigned id, uint64_t *out);

struct mali_gpu_id {
   unsigned arch_major;
   unsigned arch_minor;
   unsigned arch_rev;
   unsigned product_major;
   unsigned version_major;
   unsigned version_minor;
   unsigned version_status;
   uint32_t prod_id;
};

void mali_gpu_id_decode(uint32_t raw, struct mali_gpu_id *id);

struct mali_model {
   uint32_t prod_id;
   const char *name;
   bool job_manager;
};

const struct mali_model *mali_model_lookup(uint32_t prod_id);
uint32_t mali_prod_id(unsigned arch_major, unsigned arch_minor, unsigned product_major);

#endif

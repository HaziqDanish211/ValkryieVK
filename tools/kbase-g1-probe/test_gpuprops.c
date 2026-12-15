/* SPDX-License-Identifier: MIT */
#include "gpuprops.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define EXPECT(cond)                                                        \
   do {                                                                     \
      if (!(cond)) {                                                        \
         fprintf(stderr, "%s:%d: expectation failed: %s\n", __FILE__,      \
                 __LINE__, #cond);                                          \
         failures++;                                                        \
      }                                                                     \
   } while (0)

static size_t
put(uint8_t *buf, size_t pos, unsigned id, unsigned size_code, uint64_t value)
{
   uint32_t key = (id << 2) | size_code;
   for (int i = 0; i < 4; i++)
      buf[pos++] = (uint8_t)(key >> (8 * i));
   for (unsigned i = 0; i < (1u << size_code); i++)
      buf[pos++] = (uint8_t)(value >> (8 * i));
   return pos;
}

static void
test_g57_blob(void)
{
   uint8_t buf[128];
   size_t n = 0;
   n = put(buf, n, KBASE_GPUPROP_PRODUCT_ID, 2, 0x9093);
   n = put(buf, n, KBASE_GPUPROP_L2_NUM_L2_SLICES, 0, 1);
   n = put(buf, n, KBASE_GPUPROP_RAW_SHADER_PRESENT, 3, 0x5);
   n = put(buf, n, KBASE_GPUPROP_RAW_GPU_ID, 3, 0x90930010);
   n = put(buf, n, KBASE_GPUPROP_RAW_JS_PRESENT, 2, 0x7);
   n = put(buf, n, 120, 1, 0xbeef);
   n = put(buf, n, 1000, 0, 1);

   struct kbase_gpuprops props;
   EXPECT(gpuprops_parse(buf, n, &props) == GPUPROPS_OK);
   EXPECT(props.count == 6);
   EXPECT(props.unknown_ids == 1);

   uint64_t v = 0;
   EXPECT(gpuprops_get(&props, KBASE_GPUPROP_RAW_GPU_ID, &v) && v == 0x90930010);
   EXPECT(gpuprops_get(&props, KBASE_GPUPROP_RAW_SHADER_PRESENT, &v) && v == 0x5);
   EXPECT(!gpuprops_get(&props, KBASE_GPUPROP_RAW_MMU_FEATURES, &v));

   struct mali_gpu_id id;
   mali_gpu_id_decode(0x90930010, &id);
   EXPECT(id.arch_major == 9 && id.arch_minor == 0 && id.arch_rev == 9);
   EXPECT(id.product_major == 3);
   EXPECT(id.version_major == 0 && id.version_minor == 1 && id.version_status == 0);
   const struct mali_model *m = mali_model_lookup(id.prod_id);
   EXPECT(m && strcmp(m->name, "G57") == 0 && m->job_manager);
}

static void
test_errors(void)
{
   uint8_t buf[64];
   struct kbase_gpuprops props;
   size_t n = put(buf, 0, KBASE_GPUPROP_RAW_GPU_ID, 3, 0x90930010);

   EXPECT(gpuprops_parse(buf, 0, &props) == GPUPROPS_EMPTY);
   EXPECT(gpuprops_parse(buf, n - 1, &props) == GPUPROPS_TRUNCATED);
   EXPECT(gpuprops_parse(buf, 3, &props) == GPUPROPS_TRUNCATED);

   size_t m = put(buf, n, KBASE_GPUPROP_RAW_GPU_ID, 3, 1);
   EXPECT(gpuprops_parse(buf, m, &props) == GPUPROPS_DUPLICATE);

   EXPECT(mali_model_lookup(mali_prod_id(10, 8, 7)) &&
          !mali_model_lookup(mali_prod_id(10, 8, 7))->job_manager);
   EXPECT(mali_model_lookup(mali_prod_id(9, 9, 9)) == NULL);
}

int
main(void)
{
   test_g57_blob();
   test_errors();
   if (failures) {
      fprintf(stderr, "test_gpuprops: %d failure(s)\n", failures);
      return 1;
   }
   printf("test_gpuprops: all tests passed\n");
   return 0;
}

/* SPDX-License-Identifier: MIT */
#include "gpuprops.h"

#include <string.h>

/*
 * Each entry: u32 little-endian key = (id << 2) | size_code, followed by the
 * value (size_code 0..3 = u8, u16, u32, u64). Entries are tightly packed.
 */
enum gpuprops_parse_result
gpuprops_parse(const uint8_t *buf, size_t size, struct kbase_gpuprops *props)
{
   memset(props, 0, sizeof(*props));
   if (size == 0)
      return GPUPROPS_EMPTY;

   size_t pos = 0;
   while (pos < size) {
      if (size - pos < 4)
         return GPUPROPS_TRUNCATED;

      uint32_t key = (uint32_t)buf[pos] | ((uint32_t)buf[pos + 1] << 8) |
                     ((uint32_t)buf[pos + 2] << 16) | ((uint32_t)buf[pos + 3] << 24);
      pos += 4;

      size_t vsize = (size_t)1 << (key & 3);
      uint32_t id = key >> 2;
      if (size - pos < vsize)
         return GPUPROPS_TRUNCATED;

      uint64_t value = 0;
      for (size_t i = 0; i < vsize; i++)
         value |= (uint64_t)buf[pos + i] << (8 * i);
      pos += vsize;

      if (id >= KBASE_GPUPROP_MAX_ID) {
         props->unknown_ids++;
         continue;
      }
      if (props->present[id])
         return GPUPROPS_DUPLICATE;
      props->present[id] = true;
      props->value[id] = value;
      props->count++;
   }

   return props->count ? GPUPROPS_OK : GPUPROPS_EMPTY;
}

const char *
gpuprops_parse_result_str(enum gpuprops_parse_result r)
{
   switch (r) {
   case GPUPROPS_OK: return "ok";
   case GPUPROPS_TRUNCATED: return "truncated";
   case GPUPROPS_DUPLICATE: return "duplicate-key";
   case GPUPROPS_EMPTY: return "empty";
   }
   return "unknown";
}

bool
gpuprops_get(const struct kbase_gpuprops *props, unsigned id, uint64_t *out)
{
   if (id >= KBASE_GPUPROP_MAX_ID || !props->present[id])
      return false;
   *out = props->value[id];
   return true;
}

uint32_t
mali_prod_id(unsigned arch_major, unsigned arch_minor, unsigned product_major)
{
   return (arch_major << 16) | (arch_minor << 8) | product_major;
}

void
mali_gpu_id_decode(uint32_t raw, struct mali_gpu_id *id)
{
   id->arch_major = (raw >> 28) & 0xf;
   id->arch_minor = (raw >> 24) & 0xf;
   id->arch_rev = (raw >> 20) & 0xf;
   id->product_major = (raw >> 16) & 0xf;
   id->version_major = (raw >> 12) & 0xf;
   id->version_minor = (raw >> 4) & 0xff;
   id->version_status = raw & 0xf;
   id->prod_id = mali_prod_id(id->arch_major, id->arch_minor, id->product_major);
}

/* Product IDs mirror Mesa 26.3.1 src/panfrost/model/pan_model.c (read-only reference). */
static const struct mali_model models[] = {
   { 0x060000, "G71", true },
   { 0x060201, "G72", true },
   { 0x070000, "G51", true },
   { 0x070003, "G31", true },
   { 0x070201, "G76", true },
   { 0x070202, "G52", true },
   { 0x070402, "G52 r1", true },
   { 0x090001, "G57", true },
   { 0x090003, "G57", true },
   { 0x090204, "G68", true },
   { 0x0a0807, "G610", false },
   { 0x0a0c04, "G310", false },
   { 0x0b0802, "G715", false },
};

const struct mali_model *
mali_model_lookup(uint32_t prod_id)
{
   for (size_t i = 0; i < sizeof(models) / sizeof(models[0]); i++) {
      if (models[i].prod_id == prod_id)
         return &models[i];
   }
   return NULL;
}

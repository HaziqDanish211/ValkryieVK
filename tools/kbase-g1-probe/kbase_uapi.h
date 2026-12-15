/* SPDX-License-Identifier: MIT */
/*
 * Minimal Mali kbase (Job Manager flavour) userspace ABI used by the
 * ValkyrieVK G1 probe. Values follow Arm's published kbase uAPI (11.x) and
 * the device observations recorded in docs/g1-kbase-probe.md. This is a
 * standalone test tool, not part of Mesa.
 */
#ifndef VALKYRIE_KBASE_UAPI_H
#define VALKYRIE_KBASE_UAPI_H

#include <stddef.h>
#include <stdint.h>
#include <sys/ioctl.h>

#define KBASE_IOCTL_TYPE 0x80

struct kbase_ioctl_version_check {
   uint16_t major;
   uint16_t minor;
};
#define KBASE_IOCTL_VERSION_CHECK_JM \
   _IOWR(KBASE_IOCTL_TYPE, 0, struct kbase_ioctl_version_check)
#define KBASE_IOCTL_VERSION_CHECK_CSF \
   _IOWR(KBASE_IOCTL_TYPE, 52, struct kbase_ioctl_version_check)
#define KBASE_JM_UK_MAJOR 11

struct kbase_ioctl_set_flags {
   uint32_t create_flags;
};
#define KBASE_IOCTL_SET_FLAGS _IOW(KBASE_IOCTL_TYPE, 1, struct kbase_ioctl_set_flags)

struct kbase_ioctl_job_submit {
   uint64_t addr;
   uint32_t nr_atoms;
   uint32_t stride;
};
#define KBASE_IOCTL_JOB_SUBMIT _IOW(KBASE_IOCTL_TYPE, 2, struct kbase_ioctl_job_submit)

struct kbase_ioctl_get_gpuprops {
   uint64_t buffer;
   uint32_t size;
   uint32_t flags;
};
#define KBASE_IOCTL_GET_GPUPROPS _IOW(KBASE_IOCTL_TYPE, 3, struct kbase_ioctl_get_gpuprops)

union kbase_ioctl_mem_alloc {
   struct {
      uint64_t va_pages;
      uint64_t commit_pages;
      uint64_t extension;
      uint64_t flags;
   } in;
   struct {
      uint64_t flags;
      uint64_t gpu_va;
   } out;
};
#define KBASE_IOCTL_MEM_ALLOC _IOWR(KBASE_IOCTL_TYPE, 5, union kbase_ioctl_mem_alloc)

union kbase_ioctl_mem_query {
   struct {
      uint64_t gpu_addr;
      uint64_t query;
   } in;
   struct {
      uint64_t value;
   } out;
};
#define KBASE_IOCTL_MEM_QUERY _IOWR(KBASE_IOCTL_TYPE, 6, union kbase_ioctl_mem_query)
#define KBASE_MEM_QUERY_COMMIT_SIZE 1ull
#define KBASE_MEM_QUERY_VA_SIZE     2ull
#define KBASE_MEM_QUERY_FLAGS       3ull

struct kbase_ioctl_mem_free {
   uint64_t gpu_addr;
};
#define KBASE_IOCTL_MEM_FREE _IOW(KBASE_IOCTL_TYPE, 7, struct kbase_ioctl_mem_free)

struct kbase_ioctl_get_context_id {
   uint32_t id;
};
#define KBASE_IOCTL_GET_CONTEXT_ID _IOR(KBASE_IOCTL_TYPE, 17, struct kbase_ioctl_get_context_id)

struct kbase_ioctl_mem_commit {
   uint64_t gpu_addr;
   uint64_t pages;
};
#define KBASE_IOCTL_MEM_COMMIT _IOW(KBASE_IOCTL_TYPE, 20, struct kbase_ioctl_mem_commit)

struct kbase_ioctl_mem_exec_init {
   uint64_t va_pages;
};
#define KBASE_IOCTL_MEM_EXEC_INIT _IOW(KBASE_IOCTL_TYPE, 38, struct kbase_ioctl_mem_exec_init)

union kbase_ioctl_get_cpu_gpu_timeinfo {
   struct {
      uint32_t request_flags;
      uint32_t paddings[7];
   } in;
   struct {
      uint64_t sec;
      uint32_t nsec;
      uint32_t padding;
      uint64_t timestamp;
      uint64_t cycle_counter;
   } out;
};
#define KBASE_IOCTL_GET_CPU_GPU_TIMEINFO \
   _IOWR(KBASE_IOCTL_TYPE, 50, union kbase_ioctl_get_cpu_gpu_timeinfo)
#define BASE_TIMEINFO_MONOTONIC_FLAG     (1u << 0)
#define BASE_TIMEINFO_TIMESTAMP_FLAG     (1u << 1)
#define BASE_TIMEINFO_CYCLE_COUNTER_FLAG (1u << 2)

#define BASE_MEM_PROT_CPU_RD  (1ull << 0)
#define BASE_MEM_PROT_CPU_WR  (1ull << 1)
#define BASE_MEM_PROT_GPU_RD  (1ull << 2)
#define BASE_MEM_PROT_GPU_WR  (1ull << 3)
#define BASE_MEM_GROW_ON_GPF  (1ull << 9)
#define BASE_MEM_SAME_VA      (1ull << 13)
#define BASE_MEM_NEED_MMAP    (1ull << 14)

/* dma-buf (UMM) import, ioctl 22. phandle points at an int fd. */
union kbase_ioctl_mem_import {
   struct {
      uint64_t flags;
      uint64_t phandle;
      uint32_t type;
      uint32_t padding;
   } in;
   struct {
      uint64_t flags;
      uint64_t gpu_va;
      uint64_t va_pages;
   } out;
};
#define KBASE_IOCTL_MEM_IMPORT _IOWR(KBASE_IOCTL_TYPE, 22, union kbase_ioctl_mem_import)
#define BASE_MEM_IMPORT_TYPE_UMM 2u

/* Atom external resource: GPU VA of an imported region | access bit. */
struct base_external_resource {
   uint64_t ext_resource;
};
#define BASE_EXT_RES_ACCESS_EXCLUSIVE 1ull
#define BASE_JD_REQ_EXTERNAL_RESOURCES (1u << 8)

#define BASE_MEM_MAP_TRACKING_HANDLE (3ull << 12)

/* Job Manager atom, UK 11.20+ layout (64-byte stride observed on r54p1). */
struct base_jd_udata {
   uint64_t blob[2];
};

struct base_dependency {
   uint8_t atom_id;
   uint8_t dependency_type;
};
#define BASE_JD_DEP_TYPE_DATA 1

struct base_jd_atom {
   uint64_t jc;
   struct base_jd_udata udata;
   uint64_t extres_list;
   uint16_t nr_extres;
   uint8_t jit_id[2];
   struct base_dependency pre_dep[2];
   uint8_t atom_number;
   uint8_t prio;
   uint8_t device_nr;
   uint8_t jobslot;
   uint32_t core_req;
   uint8_t renderpass_id;
   uint8_t padding[15];
};
_Static_assert(sizeof(struct base_jd_atom) == 64, "base_jd_atom size");
_Static_assert(offsetof(struct base_jd_atom, atom_number) == 40, "atom_number offset");
_Static_assert(offsetof(struct base_jd_atom, core_req) == 44, "core_req offset");

#define BASE_JD_REQ_DEP 0u
#define BASE_JD_REQ_FS (1u << 0)
#define BASE_JD_REQ_CS (1u << 1)
#define BASE_JD_REQ_COHERENT_GROUP (1u << 6)
#define BASE_JD_REQ_SOFT_JOB (1u << 9)
#define BASE_JD_REQ_SOFT_FENCE_TRIGGER (BASE_JD_REQ_SOFT_JOB | 0x2u)
#define BASE_JD_REQ_SOFT_FENCE_WAIT (BASE_JD_REQ_SOFT_JOB | 0x3u)
#define BASE_JD_REQ_SOFT_EVENT_WAIT (BASE_JD_REQ_SOFT_JOB | 0x5u)
#define BASE_JD_DEP_TYPE_ORDER 2

struct base_fence {
   int32_t fd;
   int32_t stream_fd;
};

struct kbase_ioctl_stream_create {
   char name[32];
};
#define KBASE_IOCTL_STREAM_CREATE _IOW(KBASE_IOCTL_TYPE, 24, struct kbase_ioctl_stream_create)

struct kbase_ioctl_soft_event_update {
   uint64_t event;
   uint32_t new_status;
   uint32_t flags;
};
#define KBASE_IOCTL_SOFT_EVENT_UPDATE \
   _IOW(KBASE_IOCTL_TYPE, 28, struct kbase_ioctl_soft_event_update)
#define BASE_JD_SOFT_EVENT_SET 1u

/* Valhall v9 JM job descriptors (Mesa 26.3.1 genxml/v9.xml, read-only). */
#define MALI_JOB_TYPE_WRITE_VALUE 2u
#define MALI_WRITE_VALUE_IMMEDIATE_32 6u
#define MALI_JOB_DESC_ALIGN 128u
#define MALI_EXCEPTION_DONE 1u

struct base_jd_event {
   uint32_t event_code;
   uint8_t atom_number;
   uint8_t padding[3];
   struct base_jd_udata udata;
};
_Static_assert(sizeof(struct base_jd_event) == 24, "base_jd_event size");
#define BASE_JD_EVENT_DONE 0x1u
#define BASE_JD_EVENT_TERMINATED 0x4u

#endif

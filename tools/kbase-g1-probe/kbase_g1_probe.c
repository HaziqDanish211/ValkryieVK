/* SPDX-License-Identifier: MIT */
/*
 * ValkyrieVK G1 kbase acceptance probe.
 *
 * Exercises the Mali kbase (JM) kernel interface that a PanVK kbase backend
 * depends on: property query before a context exists, version handshake,
 * context creation, SAME_VA memory lifecycle, timestamps and, with --events,
 * the job-completion event path used by synchronization (G3) and, with
 * --import, dma-buf import into the GPU address space.
 *
 * It does not implement or modify any Mesa driver code.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <poll.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include "gpuprops.h"
#include "kbase_uapi.h"

#define PROBE_VERSION "0.3.0"
#define PAGE 4096u

enum status { ST_PASS, ST_FAIL, ST_WARN, ST_SKIP, ST_INFO };

static unsigned n_pass, n_fail, n_warn, n_skip;

static void
report(enum status st, const char *id, const char *fmt, ...)
{
   static const char *names[] = { "PASS", "FAIL", "WARN", "SKIP", "INFO" };
   switch (st) {
   case ST_PASS: n_pass++; break;
   case ST_FAIL: n_fail++; break;
   case ST_WARN: n_warn++; break;
   case ST_SKIP: n_skip++; break;
   case ST_INFO: break;
   }
   printf("[%s] %s ", names[st], id);
   va_list ap;
   va_start(ap, fmt);
   vprintf(fmt, ap);
   va_end(ap);
   putchar('\n');
   fflush(stdout);
}

struct options {
   const char *device;
   bool events;
   unsigned atom_stride;
   unsigned uk_minor;
   unsigned event_timeout_ms;
   bool gpu_jobs;
   bool sync;
   bool import;
   const char *heap;
   unsigned job_core_req;
};

static void
usage(const char *argv0)
{
   fprintf(stderr,
           "usage: %s [--device /dev/maliN] [--events] [--atom-stride N]\n"
           "          [--uk-minor N] [--event-timeout-ms N]\n"
           "          [--gpu-jobs] [--sync] [--import] [--heap PATH] [--all]\n"
           "          [--job-core-req N]\n"
           "  --events    dependency-only atoms and completion events (G3-01/02)\n"
           "  --gpu-jobs  v9 WRITE_VALUE job and 2-job chain on the GPU (G2-01/02)\n"
           "  --sync      kbase sync_file export/import via soft jobs (G3-03..05)\n"
           "  --import    dma-buf import and GPU write through it (G1-17..19)\n"
           "  --heap      dma-buf heap for --import (default /dev/dma_heap/system)\n"
           "  --all       all of the above\n",
           argv0);
}

static int
parse_uint(const char *s, unsigned *out)
{
   char *end = NULL;
   errno = 0;
   unsigned long v = strtoul(s, &end, 0);
   if (errno || !end || *end || v > 0xffffffffu)
      return -1;
   *out = (unsigned)v;
   return 0;
}

static int
parse_options(int argc, char **argv, struct options *o)
{
   o->device = "/dev/mali0";
   o->events = false;
   o->atom_stride = sizeof(struct base_jd_atom);
   o->uk_minor = 0xffff;
   o->event_timeout_ms = 5000;
   o->gpu_jobs = false;
   o->sync = false;
   o->import = false;
   o->heap = "/dev/dma_heap/system";
   o->job_core_req = BASE_JD_REQ_CS;

   for (int i = 1; i < argc; i++) {
      const char *a = argv[i];
      const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
      if (!strcmp(a, "--device") && v) {
         o->device = v;
         i++;
      } else if (!strcmp(a, "--events")) {
         o->events = true;
      } else if (!strcmp(a, "--gpu-jobs")) {
         o->gpu_jobs = true;
      } else if (!strcmp(a, "--sync")) {
         o->sync = true;
      } else if (!strcmp(a, "--import")) {
         o->import = true;
      } else if (!strcmp(a, "--heap") && v) {
         o->heap = v;
         i++;
      } else if (!strcmp(a, "--all")) {
         o->events = o->gpu_jobs = o->sync = o->import = true;
      } else if (!strcmp(a, "--job-core-req") && v) {
         if (parse_uint(v, &o->job_core_req))
            return -1;
         i++;
      } else if (!strcmp(a, "--atom-stride") && v) {
         if (parse_uint(v, &o->atom_stride) || o->atom_stride < sizeof(struct base_jd_atom) ||
             o->atom_stride > 256)
            return -1;
         i++;
      } else if (!strcmp(a, "--uk-minor") && v) {
         if (parse_uint(v, &o->uk_minor) || o->uk_minor > 0xffff)
            return -1;
         i++;
      } else if (!strcmp(a, "--event-timeout-ms") && v) {
         if (parse_uint(v, &o->event_timeout_ms))
            return -1;
         i++;
      } else {
         return -1;
      }
   }
   return 0;
}

static uint8_t *
query_gpuprops(int fd, size_t *size_out, int *err)
{
   struct kbase_ioctl_get_gpuprops q = { 0 };
   int ret = ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &q);
   if (ret <= 0) {
      *err = ret < 0 ? errno : EINVAL;
      return NULL;
   }

   size_t size = (size_t)ret;
   uint8_t *buf = calloc(1, size);
   if (!buf) {
      *err = ENOMEM;
      return NULL;
   }
   q.buffer = (uint64_t)(uintptr_t)buf;
   q.size = (uint32_t)size;
   ret = ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &q);
   if (ret < 0) {
      *err = errno;
      free(buf);
      return NULL;
   }
   *size_out = size;
   return buf;
}

static void
print_props(const struct kbase_gpuprops *p)
{
   static const struct {
      unsigned id;
      const char *name;
   } shown[] = {
      { KBASE_GPUPROP_PRODUCT_ID, "product_id" },
      { KBASE_GPUPROP_MAJOR_REVISION, "major_revision" },
      { KBASE_GPUPROP_MINOR_REVISION, "minor_revision" },
      { KBASE_GPUPROP_GPU_FREQ_KHZ_MAX, "freq_khz_max" },
      { KBASE_GPUPROP_L2_LOG2_CACHE_SIZE, "l2_log2_cache_size" },
      { KBASE_GPUPROP_L2_NUM_L2_SLICES, "l2_slices" },
      { KBASE_GPUPROP_MAX_THREADS, "max_threads" },
      { KBASE_GPUPROP_RAW_SHADER_PRESENT, "shader_present" },
      { KBASE_GPUPROP_RAW_TILER_PRESENT, "tiler_present" },
      { KBASE_GPUPROP_RAW_L2_PRESENT, "l2_present" },
      { KBASE_GPUPROP_RAW_CORE_FEATURES, "core_features" },
      { KBASE_GPUPROP_RAW_MEM_FEATURES, "mem_features" },
      { KBASE_GPUPROP_RAW_MMU_FEATURES, "mmu_features" },
      { KBASE_GPUPROP_RAW_AS_PRESENT, "as_present" },
      { KBASE_GPUPROP_RAW_JS_PRESENT, "js_present" },
      { KBASE_GPUPROP_RAW_TILER_FEATURES, "tiler_features" },
      { KBASE_GPUPROP_RAW_THREAD_FEATURES, "thread_features" },
      { KBASE_GPUPROP_RAW_COHERENCY_MODE, "coherency_mode" },
      { KBASE_GPUPROP_NUM_EXEC_ENGINES, "num_exec_engines" },
      { KBASE_GPUPROP_RAW_THREAD_TLS_ALLOC, "thread_tls_alloc" },
      { KBASE_GPUPROP_RAW_GPU_FEATURES, "gpu_features" },
   };
   for (size_t i = 0; i < sizeof(shown) / sizeof(shown[0]); i++) {
      uint64_t v;
      if (gpuprops_get(p, shown[i].id, &v))
         report(ST_INFO, "prop", "%s=0x%" PRIx64, shown[i].name, v);
   }
}

static bool
check_props(const struct kbase_gpuprops *p)
{
   uint64_t raw_id = 0, shader = 0, mmu = 0, js = 0, as = 0;
   bool ok = true;

   if (!gpuprops_get(p, KBASE_GPUPROP_RAW_GPU_ID, &raw_id)) {
      report(ST_FAIL, "G1-04", "gpu-id: RAW_GPU_ID property missing");
      return false;
   }

   struct mali_gpu_id id;
   mali_gpu_id_decode((uint32_t)raw_id, &id);
   const struct mali_model *model = mali_model_lookup(id.prod_id);
   report(ST_INFO, "gpu", "raw_gpu_id=0x%08" PRIx64 " arch=%u.%u.%u product_major=%u "
          "r%up%u status=%u prod_id=0x%06x model=%s",
          raw_id, id.arch_major, id.arch_minor, id.arch_rev, id.product_major,
          id.version_major, id.version_minor, id.version_status, id.prod_id,
          model ? model->name : "unknown");

   if (!model) {
      report(ST_FAIL, "G1-04", "gpu-id: product 0x%06x not in Panfrost model table", id.prod_id);
      ok = false;
   } else if (!model->job_manager || id.arch_major != 9) {
      report(ST_FAIL, "G1-04", "gpu-id: %s (arch v%u) is not a v9 Job Manager target",
             model->name, id.arch_major);
      ok = false;
   } else {
      report(ST_PASS, "G1-04", "gpu-id: %s, Valhall v9 Job Manager", model->name);
   }

   bool have_shader = gpuprops_get(p, KBASE_GPUPROP_RAW_SHADER_PRESENT, &shader);
   bool have_mmu = gpuprops_get(p, KBASE_GPUPROP_RAW_MMU_FEATURES, &mmu);
   bool have_js = gpuprops_get(p, KBASE_GPUPROP_RAW_JS_PRESENT, &js);
   bool have_as = gpuprops_get(p, KBASE_GPUPROP_RAW_AS_PRESENT, &as);
   if (!have_shader || !have_mmu || !have_js || !have_as) {
      report(ST_FAIL, "G1-05", "core-props: missing shader=%d mmu=%d js=%d as=%d",
             !have_shader, !have_mmu, !have_js, !have_as);
      return false;
   }

   unsigned cores = (unsigned)__builtin_popcountll(shader);
   unsigned va_bits = (unsigned)(mmu & 0xff);
   unsigned pa_bits = (unsigned)((mmu >> 8) & 0xff);
   if (cores == 0 || js == 0 || as == 0 || va_bits < 32 || va_bits > 64) {
      report(ST_FAIL, "G1-05", "core-props: implausible cores=%u js=0x%" PRIx64
             " as=0x%" PRIx64 " va_bits=%u", cores, js, as, va_bits);
      return false;
   }
   report(ST_PASS, "G1-05", "core-props: cores=%u js_present=0x%" PRIx64 " as_present=0x%" PRIx64
          " va_bits=%u pa_bits=%u", cores, js, as, va_bits, pa_bits);
   return ok;
}

struct kbase_alloc {
   void *cpu;
   uint64_t gpu_va;
   size_t size;
   bool same_va;
};

static int
alloc_same_va(int fd, uint64_t va_pages, uint64_t commit_pages, uint64_t extra_flags,
              uint64_t extension, struct kbase_alloc *out, uint64_t *out_flags)
{
   union kbase_ioctl_mem_alloc a = { 0 };
   a.in.va_pages = va_pages;
   a.in.commit_pages = commit_pages;
   a.in.extension = extension;
   a.in.flags = BASE_MEM_PROT_CPU_RD | BASE_MEM_PROT_CPU_WR | BASE_MEM_PROT_GPU_RD |
                BASE_MEM_PROT_GPU_WR | extra_flags;
   if (ioctl(fd, KBASE_IOCTL_MEM_ALLOC, &a) < 0)
      return -errno;

   *out_flags = a.out.flags;
   size_t size = (size_t)va_pages * PAGE;
   void *cpu = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (off_t)a.out.gpu_va);
   if (cpu == MAP_FAILED) {
      int e = errno;
      if (!(a.out.flags & BASE_MEM_SAME_VA)) {
         struct kbase_ioctl_mem_free f = { .gpu_addr = a.out.gpu_va };
         ioctl(fd, KBASE_IOCTL_MEM_FREE, &f);
      }
      return -e;
   }

   out->cpu = cpu;
   out->size = size;
   out->same_va = (a.out.flags & BASE_MEM_SAME_VA) != 0;
   out->gpu_va = out->same_va ? (uint64_t)(uintptr_t)cpu : a.out.gpu_va;
   return 0;
}

static int mem_query(int fd, uint64_t gpu_va, uint64_t what, uint64_t *value);

/*
 * SAME_VA regions are owned by their CPU mapping: on r56p0 MEM_FREE on a
 * mapped SAME_VA region returns EINVAL and munmap releases it. Other regions
 * are released with MEM_FREE after the CPU mapping is dropped.
 */
static int
free_alloc(int fd, struct kbase_alloc *a)
{
   int ret = 0;
   if (munmap(a->cpu, a->size) < 0)
      ret = -errno;
   a->cpu = NULL;
   if (ret)
      return ret;
   if (a->same_va) {
      uint64_t v;
      if (mem_query(fd, a->gpu_va, KBASE_MEM_QUERY_VA_SIZE, &v) == 0)
         return -EBUSY;
      return 0;
   }
   struct kbase_ioctl_mem_free f = { .gpu_addr = a->gpu_va };
   if (ioctl(fd, KBASE_IOCTL_MEM_FREE, &f) < 0)
      ret = -errno;
   return ret;
}

static int
mem_query(int fd, uint64_t gpu_va, uint64_t what, uint64_t *value)
{
   union kbase_ioctl_mem_query q = { 0 };
   q.in.gpu_addr = gpu_va;
   q.in.query = what;
   if (ioctl(fd, KBASE_IOCTL_MEM_QUERY, &q) < 0)
      return -errno;
   *value = q.out.value;
   return 0;
}

static void
check_memory(int fd)
{
   struct kbase_alloc a;
   uint64_t flags = 0;
   const uint64_t pages = 4;
   int ret = alloc_same_va(fd, pages, pages, BASE_MEM_SAME_VA, 0, &a, &flags);
   if (ret) {
      report(ST_FAIL, "G1-10", "mem-alloc: SAME_VA %" PRIu64 " pages: %s", pages, strerror(-ret));
      return;
   }

   uint32_t *words = a.cpu;
   size_t n = a.size / sizeof(uint32_t);
   for (size_t i = 0; i < n; i++)
      words[i] = 0x564b0000u ^ (uint32_t)i;
   bool pattern_ok = true;
   for (size_t i = 0; i < n; i++)
      pattern_ok &= words[i] == (0x564b0000u ^ (uint32_t)i);
   report(pattern_ok ? ST_PASS : ST_FAIL, "G1-10",
          "mem-alloc: SAME_VA cpu=gpu=0x%" PRIx64 " size=%zu flags=0x%" PRIx64 " cpu-pattern=%s",
          a.gpu_va, a.size, flags, pattern_ok ? "ok" : "mismatch");
   if (!(flags & BASE_MEM_SAME_VA))
      report(ST_WARN, "G1-10", "mem-alloc: kernel did not report SAME_VA");

   uint64_t va = 0, commit = 0, qflags = 0;
   int r1 = mem_query(fd, a.gpu_va, KBASE_MEM_QUERY_VA_SIZE, &va);
   int r2 = mem_query(fd, a.gpu_va, KBASE_MEM_QUERY_COMMIT_SIZE, &commit);
   int r3 = mem_query(fd, a.gpu_va, KBASE_MEM_QUERY_FLAGS, &qflags);
   if (r1 || r2 || r3) {
      report(ST_FAIL, "G1-11", "mem-query: va=%s commit=%s flags=%s",
             r1 ? strerror(-r1) : "ok", r2 ? strerror(-r2) : "ok", r3 ? strerror(-r3) : "ok");
   } else {
      bool ok = va == pages && commit == pages;
      report(ok ? ST_PASS : ST_FAIL, "G1-11",
             "mem-query: va_pages=%" PRIu64 " commit_pages=%" PRIu64 " flags=0x%" PRIx64
             " (expected %" PRIu64 "/%" PRIu64 ")", va, commit, qflags, pages, pages);
   }

   struct kbase_ioctl_mem_free mf = { .gpu_addr = a.gpu_va };
   int mfr = ioctl(fd, KBASE_IOCTL_MEM_FREE, &mf) < 0 ? -errno : 0;
   report(ST_INFO, "G1-12", "MEM_FREE on mapped SAME_VA region: %s",
          mfr ? strerror(-mfr) : "accepted");
   ret = free_alloc(fd, &a);
   report(ret ? ST_FAIL : ST_PASS, "G1-12", "mem-free: %s",
          ret == -EBUSY ? "region still queryable after munmap (leak)"
          : ret         ? strerror(-ret)
                        : "munmap released region (MEM_QUERY now fails)");

   struct kbase_alloc g;
   ret = alloc_same_va(fd, 16, 1, BASE_MEM_SAME_VA | BASE_MEM_GROW_ON_GPF, 1, &g, &flags);
   if (ret) {
      report(ST_WARN, "G1-13", "mem-commit: growable alloc failed: %s", strerror(-ret));
      return;
   }
   struct kbase_ioctl_mem_commit c = { .gpu_addr = g.gpu_va, .pages = 8 };
   int cr = ioctl(fd, KBASE_IOCTL_MEM_COMMIT, &c) < 0 ? -errno : 0;
   uint64_t after = 0;
   int qr = cr ? cr : mem_query(fd, g.gpu_va, KBASE_MEM_QUERY_COMMIT_SIZE, &after);
   if (cr || qr || after != 8)
      report(ST_WARN, "G1-13", "mem-commit: grow 1->8 pages: commit=%s query=%s commit_pages=%" PRIu64,
             cr ? strerror(-cr) : "ok", qr ? strerror(-qr) : "ok", after);
   else
      report(ST_PASS, "G1-13", "mem-commit: growable region committed 1->8 pages");
   ret = free_alloc(fd, &g);
   if (ret)
      report(ST_WARN, "G1-13", "mem-commit: free failed: %s", strerror(-ret));
}

static void
check_timeinfo(int fd)
{
   union kbase_ioctl_get_cpu_gpu_timeinfo t;
   memset(&t, 0, sizeof(t));
   t.in.request_flags = BASE_TIMEINFO_MONOTONIC_FLAG | BASE_TIMEINFO_TIMESTAMP_FLAG |
                        BASE_TIMEINFO_CYCLE_COUNTER_FLAG;
   if (ioctl(fd, KBASE_IOCTL_GET_CPU_GPU_TIMEINFO, &t) < 0) {
      report(ST_FAIL, "G1-15", "timeinfo: %s", strerror(errno));
      return;
   }
   uint64_t ts1 = t.out.timestamp;
   struct timespec ts = { 0, 2000000 };
   nanosleep(&ts, NULL);
   memset(&t, 0, sizeof(t));
   t.in.request_flags = BASE_TIMEINFO_MONOTONIC_FLAG | BASE_TIMEINFO_TIMESTAMP_FLAG;
   if (ioctl(fd, KBASE_IOCTL_GET_CPU_GPU_TIMEINFO, &t) < 0) {
      report(ST_FAIL, "G1-15", "timeinfo: second query: %s", strerror(errno));
      return;
   }
   bool ok = t.out.timestamp > ts1;
   report(ok ? ST_PASS : ST_FAIL, "G1-15",
          "timeinfo: gpu_timestamp %" PRIu64 " -> %" PRIu64 " cpu_monotonic=%" PRIu64 ".%09u",
          ts1, (uint64_t)t.out.timestamp, (uint64_t)t.out.sec, t.out.nsec);
}

static int
wait_event(int fd, unsigned timeout_ms, struct base_jd_event *ev)
{
   struct pollfd pfd = { .fd = fd, .events = POLLIN };
   int pr = poll(&pfd, 1, (int)timeout_ms);
   if (pr < 0)
      return -errno;
   if (pr == 0 || !(pfd.revents & POLLIN))
      return -ETIMEDOUT;
   memset(ev, 0, sizeof(*ev));
   ssize_t n = read(fd, ev, sizeof(*ev));
   if (n < 0)
      return -errno;
   if ((size_t)n != sizeof(*ev))
      return -EIO;
   return 0;
}

static void
fill_dep_atom(uint8_t *slot, uint8_t number, uint8_t dep_on)
{
   struct base_jd_atom atom;
   memset(&atom, 0, sizeof(atom));
   atom.atom_number = number;
   atom.core_req = BASE_JD_REQ_DEP;
   atom.udata.blob[0] = 0x56414c4b59524945ull;
   atom.udata.blob[1] = number;
   if (dep_on) {
      atom.pre_dep[0].atom_id = dep_on;
      atom.pre_dep[0].dependency_type = BASE_JD_DEP_TYPE_DATA;
   }
   memcpy(slot, &atom, sizeof(atom));
}

static bool
event_ok(const struct base_jd_event *ev, uint8_t number)
{
   return ev->event_code == BASE_JD_EVENT_DONE && ev->atom_number == number &&
          ev->udata.blob[0] == 0x56414c4b59524945ull && ev->udata.blob[1] == number;
}

static void
check_events(int fd, const struct options *o)
{
   struct kbase_alloc a;
   uint64_t flags = 0;
   int ret = alloc_same_va(fd, 1, 1, BASE_MEM_SAME_VA, 0, &a, &flags);
   if (ret) {
      report(ST_FAIL, "G3-01", "event-submit: atom buffer alloc: %s", strerror(-ret));
      return;
   }
   uint8_t *atoms = a.cpu;
   memset(atoms, 0, a.size);

   fill_dep_atom(atoms, 1, 0);
   struct kbase_ioctl_job_submit s = {
      .addr = (uint64_t)(uintptr_t)atoms, .nr_atoms = 1, .stride = o->atom_stride,
   };
   struct timespec t0, t1;
   clock_gettime(CLOCK_MONOTONIC, &t0);
   if (ioctl(fd, KBASE_IOCTL_JOB_SUBMIT, &s) < 0) {
      report(ST_FAIL, "G3-01", "event-submit: JOB_SUBMIT stride=%u: %s", o->atom_stride,
             strerror(errno));
      goto out;
   }
   struct base_jd_event ev;
   ret = wait_event(fd, o->event_timeout_ms, &ev);
   clock_gettime(CLOCK_MONOTONIC, &t1);
   long us = (t1.tv_sec - t0.tv_sec) * 1000000L + (t1.tv_nsec - t0.tv_nsec) / 1000L;
   if (ret)
      report(ST_FAIL, "G3-01", "event-submit: no completion event: %s", strerror(-ret));
   else
      report(event_ok(&ev, 1) ? ST_PASS : ST_FAIL, "G3-01",
             "event-submit: code=0x%x atom=%u udata=%s latency_us=%ld", ev.event_code,
             ev.atom_number, ev.udata.blob[0] == 0x56414c4b59524945ull ? "echoed" : "lost", us);
   if (ret)
      goto out;

   memset(atoms, 0, a.size);
   fill_dep_atom(atoms, 2, 0);
   fill_dep_atom(atoms + o->atom_stride, 3, 2);
   s.nr_atoms = 2;
   if (ioctl(fd, KBASE_IOCTL_JOB_SUBMIT, &s) < 0) {
      report(ST_FAIL, "G3-02", "event-order: JOB_SUBMIT 2 atoms: %s", strerror(errno));
      goto out;
   }
   struct base_jd_event e1, e2;
   int r1 = wait_event(fd, o->event_timeout_ms, &e1);
   int r2 = r1 ? r1 : wait_event(fd, o->event_timeout_ms, &e2);
   if (r1 || r2)
      report(ST_FAIL, "G3-02", "event-order: missing event: %s", strerror(-(r1 ? r1 : r2)));
   else
      report(event_ok(&e1, 2) && event_ok(&e2, 3) ? ST_PASS : ST_FAIL, "G3-02",
             "event-order: first atom=%u code=0x%x, dependent atom=%u code=0x%x",
             e1.atom_number, e1.event_code, e2.atom_number, e2.event_code);

out:
   ret = free_alloc(fd, &a);
   if (ret)
      report(ST_WARN, "G3-01", "event-submit: atom buffer free: %s", strerror(-ret));
}

struct ev_set {
   struct base_jd_event ev[16];
   unsigned n;
};

static int
collect_events(int fd, unsigned want, unsigned timeout_ms, struct ev_set *set)
{
   set->n = 0;
   while (set->n < want && set->n < 16) {
      int r = wait_event(fd, timeout_ms, &set->ev[set->n]);
      if (r)
         return r;
      set->n++;
   }
   return 0;
}

static int
ev_index(const struct ev_set *set, uint8_t atom)
{
   for (unsigned i = 0; i < set->n; i++)
      if (set->ev[i].atom_number == atom)
         return (int)i;
   return -1;
}

static bool
ev_done(const struct ev_set *set, uint8_t atom)
{
   int i = ev_index(set, atom);
   return i >= 0 && set->ev[i].event_code == BASE_JD_EVENT_DONE;
}

static void
put_atom(uint8_t *slot, uint8_t number, uint32_t core_req, uint64_t jc, uint8_t dep_on,
         uint8_t dep_type)
{
   struct base_jd_atom atom;
   memset(&atom, 0, sizeof(atom));
   atom.jc = jc;
   atom.atom_number = number;
   atom.core_req = core_req;
   atom.udata.blob[0] = 0x56414c4b59524945ull;
   atom.udata.blob[1] = number;
   if (dep_on) {
      atom.pre_dep[0].atom_id = dep_on;
      atom.pre_dep[0].dependency_type = dep_type;
   }
   memcpy(slot, &atom, sizeof(atom));
}

static int
submit_atoms(int fd, const uint8_t *atoms, unsigned count, unsigned stride)
{
   struct kbase_ioctl_job_submit s = {
      .addr = (uint64_t)(uintptr_t)atoms, .nr_atoms = count, .stride = stride,
   };
   return ioctl(fd, KBASE_IOCTL_JOB_SUBMIT, &s) < 0 ? -errno : 0;
}

/* v9 Job Header (genxml v9.xml): word4 = type << 1 | index << 16,
 * word5 = dependency 1 | dependency 2 << 16, words 6-7 = next. */
static void
write_value_job(uint32_t *job, unsigned index, unsigned dep1, uint64_t next, uint64_t target,
                uint32_t value)
{
   memset(job, 0, 64);
   job[4] = (MALI_JOB_TYPE_WRITE_VALUE << 1) | (index << 16);
   job[5] = dep1 & 0xffff;
   job[6] = (uint32_t)next;
   job[7] = (uint32_t)(next >> 32);
   job[8] = (uint32_t)target;
   job[9] = (uint32_t)(target >> 32);
   job[10] = MALI_WRITE_VALUE_IMMEDIATE_32;
   job[12] = value;
}

static void
check_gpu_jobs(int fd, const struct options *o)
{
   struct kbase_alloc buf;
   uint64_t flags = 0;
   int ret = alloc_same_va(fd, 4, 4, BASE_MEM_SAME_VA, 0, &buf, &flags);
   if (ret) {
      report(ST_FAIL, "G2-01", "write-value: buffer alloc: %s", strerror(-ret));
      return;
   }
   uint8_t *base = buf.cpu;
   memset(base, 0, buf.size);
   uint8_t *jobs = base;
   volatile uint32_t *target = (volatile uint32_t *)(base + PAGE);
   uint8_t *atoms = base + 2 * PAGE;
   uint64_t gva = buf.gpu_va;

   target[0] = 0xdeadbeefu;
   write_value_job((uint32_t *)jobs, 1, 0, 0, gva + PAGE, 0x2a2a2a2au);
   __atomic_thread_fence(__ATOMIC_SEQ_CST);
   put_atom(atoms, 20, o->job_core_req, gva, 0, 0);
   ret = submit_atoms(fd, atoms, 1, o->atom_stride);
   if (ret) {
      report(ST_FAIL, "G2-01", "write-value: JOB_SUBMIT core_req=0x%x: %s", o->job_core_req,
             strerror(-ret));
      goto out;
   }
   struct ev_set set;
   ret = collect_events(fd, 1, o->event_timeout_ms, &set);
   uint32_t exc = ((volatile uint32_t *)jobs)[0];
   uint32_t got = target[0];
   if (ret) {
      report(ST_FAIL, "G2-01", "write-value: no event: %s (target=0x%08x exception=0x%x)",
             strerror(-ret), got, exc);
      goto out;
   }
   bool landed = got == 0x2a2a2a2au;
   bool done = set.ev[0].event_code == BASE_JD_EVENT_DONE;
   report(landed && done ? ST_PASS : landed ? ST_WARN : ST_FAIL, "G2-01",
          "write-value: core_req=0x%x event=0x%x job_exception=0x%x target=0x%08x", o->job_core_req,
          set.ev[0].event_code, exc, got);
   if (!landed || !done)
      goto out;

   memset(jobs, 0, 2 * MALI_JOB_DESC_ALIGN);
   target[1] = target[2] = 0;
   write_value_job((uint32_t *)jobs, 1, 0, gva + MALI_JOB_DESC_ALIGN, gva + PAGE + 4, 0x11111111u);
   write_value_job((uint32_t *)(jobs + MALI_JOB_DESC_ALIGN), 2, 1, 0, gva + PAGE + 8, 0x22222222u);
   __atomic_thread_fence(__ATOMIC_SEQ_CST);
   put_atom(atoms, 21, o->job_core_req, gva, 0, 0);
   ret = submit_atoms(fd, atoms, 1, o->atom_stride);
   if (!ret)
      ret = collect_events(fd, 1, o->event_timeout_ms, &set);
   uint32_t e1 = ((volatile uint32_t *)jobs)[0];
   uint32_t e2 = ((volatile uint32_t *)(jobs + MALI_JOB_DESC_ALIGN))[0];
   if (ret) {
      report(ST_FAIL, "G2-02", "job-chain: %s", strerror(-ret));
   } else {
      bool ok = set.ev[0].event_code == BASE_JD_EVENT_DONE && target[1] == 0x11111111u &&
                target[2] == 0x22222222u;
      report(ok ? ST_PASS : ST_FAIL, "G2-02",
             "job-chain: 2 jobs (job 2 depends on job 1) event=0x%x exceptions=0x%x/0x%x "
             "targets=0x%08x/0x%08x", set.ev[0].event_code, e1, e2, target[1], target[2]);
   }

out:
   ret = free_alloc(fd, &buf);
   if (ret)
      report(ST_WARN, "G2-01", "write-value: buffer free: %s", strerror(-ret));
}

static bool
fence_signaled(int sfd, int timeout_ms)
{
   struct pollfd p = { .fd = sfd, .events = POLLIN };
   return poll(&p, 1, timeout_ms) == 1 && (p.revents & POLLIN);
}

static int
soft_event_set(int fd, uint64_t addr)
{
   struct kbase_ioctl_soft_event_update u = { .event = addr, .new_status = BASE_JD_SOFT_EVENT_SET };
   return ioctl(fd, KBASE_IOCTL_SOFT_EVENT_UPDATE, &u) < 0 ? -errno : 0;
}

static void
check_sync(int fd, const struct options *o)
{
   struct kbase_ioctl_stream_create sc;
   memset(&sc, 0, sizeof(sc));
   snprintf(sc.name, sizeof(sc.name), "valkyrie_probe_%d", (int)getpid());
   int stream = ioctl(fd, KBASE_IOCTL_STREAM_CREATE, &sc);
   if (stream < 0) {
      report(ST_FAIL, "G3-03", "stream-create: %s", strerror(errno));
      return;
   }
   report(ST_PASS, "G3-03", "stream-create: timeline fd=%d", stream);

   struct kbase_alloc buf;
   uint64_t flags = 0;
   int fence_fd = -1, ret = alloc_same_va(fd, 2, 2, BASE_MEM_SAME_VA, 0, &buf, &flags);
   if (ret) {
      report(ST_FAIL, "G3-04", "fence-export: buffer alloc: %s", strerror(-ret));
      close(stream);
      return;
   }
   uint8_t *base = buf.cpu;
   memset(base, 0, buf.size);
   uint64_t gva = buf.gpu_va;
   volatile uint8_t *evbytes = base;
   struct base_fence *fences = (struct base_fence *)(base + 64);
   uint8_t *atoms = base + PAGE;
   struct ev_set set;

   fences[0].fd = -1;
   fences[0].stream_fd = stream;
   put_atom(atoms, 30, BASE_JD_REQ_SOFT_EVENT_WAIT, gva + 0, 0, 0);
   put_atom(atoms + o->atom_stride, 31, BASE_JD_REQ_SOFT_FENCE_TRIGGER, gva + 64, 30,
            BASE_JD_DEP_TYPE_DATA);
   ret = submit_atoms(fd, atoms, 2, o->atom_stride);
   if (ret) {
      report(ST_FAIL, "G3-04", "fence-export: JOB_SUBMIT: %s", strerror(-ret));
      goto out;
   }
   fence_fd = fences[0].fd;
   bool early = fence_fd >= 0 && fence_signaled(fence_fd, 50);
   if ((ret = soft_event_set(fd, gva + 0))) {
      report(ST_FAIL, "G3-04", "fence-export: SOFT_EVENT_UPDATE: %s", strerror(-ret));
      goto out;
   }
   ret = collect_events(fd, 2, o->event_timeout_ms, &set);
   bool late = fence_fd >= 0 && fence_signaled(fence_fd, (int)o->event_timeout_ms);
   bool ok = !ret && fence_fd >= 0 && !early && late && ev_done(&set, 30) && ev_done(&set, 31);
   report(ok ? ST_PASS : ST_FAIL, "G3-04",
          "fence-export: sync_file fd=%d unsignaled-before-gate=%s signaled-after=%s "
          "events=%s (evbyte=%u)", fence_fd, early ? "no" : "yes", late ? "yes" : "no",
          ret ? strerror(-ret) : "2 DONE", evbytes[0]);
   if (!ok)
      goto out;
   close(fence_fd);
   fence_fd = -1;

   memset(atoms, 0, PAGE);
   fences[1].fd = -1;
   fences[1].stream_fd = stream;
   put_atom(atoms, 32, BASE_JD_REQ_SOFT_EVENT_WAIT, gva + 1, 0, 0);
   put_atom(atoms + o->atom_stride, 33, BASE_JD_REQ_SOFT_FENCE_TRIGGER, gva + 64 + 8, 32,
            BASE_JD_DEP_TYPE_DATA);
   if ((ret = submit_atoms(fd, atoms, 2, o->atom_stride)) || fences[1].fd < 0) {
      report(ST_FAIL, "G3-05", "fence-import: producer submit: %s",
             ret ? strerror(-ret) : "no fd");
      goto out;
   }
   fence_fd = fences[1].fd;
   fences[2].fd = fence_fd;
   fences[2].stream_fd = -1;
   memset(atoms, 0, 2 * o->atom_stride);
   put_atom(atoms, 34, BASE_JD_REQ_SOFT_FENCE_WAIT, gva + 64 + 16, 0, 0);
   put_atom(atoms + o->atom_stride, 35, BASE_JD_REQ_DEP, 0, 34, BASE_JD_DEP_TYPE_DATA);
   if ((ret = submit_atoms(fd, atoms, 2, o->atom_stride))) {
      report(ST_FAIL, "G3-05", "fence-import: consumer submit: %s", strerror(-ret));
      goto out;
   }
   struct base_jd_event stray;
   int pre = wait_event(fd, 100, &stray);
   if (pre == 0) {
      report(ST_FAIL, "G3-05", "fence-import: atom %u completed before the fence signaled",
             stray.atom_number);
      goto out;
   }
   if ((ret = soft_event_set(fd, gva + 1))) {
      report(ST_FAIL, "G3-05", "fence-import: SOFT_EVENT_UPDATE: %s", strerror(-ret));
      goto out;
   }
   ret = collect_events(fd, 4, o->event_timeout_ms, &set);
   ok = !ret && ev_done(&set, 32) && ev_done(&set, 33) && ev_done(&set, 34) &&
        ev_done(&set, 35) && ev_index(&set, 33) < ev_index(&set, 34) &&
        ev_index(&set, 34) < ev_index(&set, 35);
   report(ok ? ST_PASS : ST_FAIL, "G3-05",
          "fence-import: FENCE_WAIT on imported sync_file held 2 atoms until signal; events=%s "
          "order=%d,%d,%d,%d", ret ? strerror(-ret) : "4", ev_index(&set, 32),
          ev_index(&set, 33), ev_index(&set, 34), ev_index(&set, 35));

out:
   if (fence_fd >= 0)
      close(fence_fd);
   close(stream);
   ret = free_alloc(fd, &buf);
   if (ret)
      report(ST_WARN, "G3-04", "fence buffer free: %s", strerror(-ret));
}

static int
handshake(int fd, unsigned uk_minor, struct kbase_ioctl_version_check *v)
{
   v->major = KBASE_JM_UK_MAJOR;
   v->minor = (uint16_t)uk_minor;
   if (ioctl(fd, KBASE_IOCTL_VERSION_CHECK_JM, v) < 0)
      return -errno;
   return 0;
}

/* G1-17..19: dma-buf (UMM) import, the path WSI/AHB buffers take. */
#define IMPORT_PAGES 4u
#define IMPORT_FILL 0xdeadbeefu
#define IMPORT_VALUE 0x56414c4bu
#define IMPORT_OFFSET 0x100u

struct dmabuf {
   int fd;
   uint32_t *cpu;
   size_t size;
};

struct kbase_import {
   uint64_t gpu_va;
   uint64_t flags;
   uint64_t va_pages;
   void *map;
   bool cpu_access;
   const char *freed_by;
};

static int
dmabuf_sync(int fd, uint64_t flags)
{
   struct dma_buf_sync s = { .flags = flags };
   while (ioctl(fd, DMA_BUF_IOCTL_SYNC, &s) < 0) {
      if (errno != EINTR && errno != EAGAIN)
         return -errno;
   }
   return 0;
}

static int
dmabuf_alloc(const char *heap_path, size_t size, struct dmabuf *out)
{
   int heap = open(heap_path, O_RDONLY | O_CLOEXEC);
   if (heap < 0)
      return -errno;
   struct dma_heap_allocation_data d = {
      .len = size, .fd_flags = O_RDWR | O_CLOEXEC,
   };
   int ret = ioctl(heap, DMA_HEAP_IOCTL_ALLOC, &d) < 0 ? -errno : 0;
   close(heap);
   if (ret)
      return ret;
   void *cpu = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, (int)d.fd, 0);
   if (cpu == MAP_FAILED) {
      ret = -errno;
      close((int)d.fd);
      return ret;
   }
   out->fd = (int)d.fd;
   out->cpu = cpu;
   out->size = size;
   return 0;
}

static void
dmabuf_release(struct dmabuf *b)
{
   if (b->cpu)
      munmap(b->cpu, b->size);
   if (b->fd >= 0)
      close(b->fd);
   b->cpu = NULL;
   b->fd = -1;
}

static int
dmabuf_fill(struct dmabuf *b, uint32_t value)
{
   int ret = dmabuf_sync(b->fd, DMA_BUF_SYNC_START | DMA_BUF_SYNC_WRITE);
   if (ret)
      return ret;
   for (size_t i = 0; i < b->size / 4; i++)
      b->cpu[i] = value;
   return dmabuf_sync(b->fd, DMA_BUF_SYNC_END | DMA_BUF_SYNC_WRITE);
}

/*
 * Import with CPU access first so the kbase mapping can be compared with the
 * dma-buf mapping; fall back to a GPU-only import if the kernel refuses CPU
 * flags on UMM memory. SAME_VA and NEED_MMAP imports return an mmap cookie
 * (SM-A076B r56p0 answers NEED_MMAP with cookie 0x41000); the address mmap
 * returns on the kbase fd is the GPU VA.
 */
static int
kbase_import_dmabuf(int fd, int dmabuf_fd, struct kbase_import *out)
{
   static const uint64_t gpu = BASE_MEM_PROT_GPU_RD | BASE_MEM_PROT_GPU_WR;
   static const uint64_t cpu = BASE_MEM_PROT_CPU_RD | BASE_MEM_PROT_CPU_WR;
   int handle = dmabuf_fd;
   union kbase_ioctl_mem_import im;
   int ret = 0;

   memset(out, 0, sizeof(*out));
   for (int attempt = 0; attempt < 2; attempt++) {
      memset(&im, 0, sizeof(im));
      im.in.flags = gpu | BASE_MEM_SAME_VA | (attempt == 0 ? cpu : 0);
      im.in.phandle = (uint64_t)(uintptr_t)&handle;
      im.in.type = BASE_MEM_IMPORT_TYPE_UMM;
      if (ioctl(fd, KBASE_IOCTL_MEM_IMPORT, &im) == 0) {
         out->cpu_access = attempt == 0;
         ret = 0;
         break;
      }
      ret = -errno;
   }
   if (ret)
      return ret;

   out->flags = im.out.flags;
   out->va_pages = im.out.va_pages;
   if (!(im.out.flags & (BASE_MEM_SAME_VA | BASE_MEM_NEED_MMAP))) {
      out->gpu_va = im.out.gpu_va;
      return 0;
   }
   int prot = out->cpu_access ? PROT_READ | PROT_WRITE : PROT_NONE;
   void *map = mmap(NULL, (size_t)im.out.va_pages * PAGE, prot, MAP_SHARED, fd,
                    (off_t)im.out.gpu_va);
   if (map == MAP_FAILED) {
      ret = -errno;
      struct kbase_ioctl_mem_free f = { .gpu_addr = im.out.gpu_va };
      ioctl(fd, KBASE_IOCTL_MEM_FREE, &f);
      return ret;
   }
   out->map = map;
   out->gpu_va = (uint64_t)(uintptr_t)map;
   return 0;
}

/*
 * Drops the CPU mapping first; if the region survives that, MEM_FREE it.
 * im->freed_by records which step released the region.
 */
static int
kbase_import_release(int fd, struct kbase_import *im)
{
   uint64_t v;
   if (im->map && munmap(im->map, (size_t)im->va_pages * PAGE) < 0)
      return -errno;
   bool mapped = im->map != NULL;
   im->map = NULL;
   if (mapped && mem_query(fd, im->gpu_va, KBASE_MEM_QUERY_VA_SIZE, &v) != 0) {
      im->freed_by = "munmap";
      return 0;
   }
   struct kbase_ioctl_mem_free f = { .gpu_addr = im->gpu_va };
   if (ioctl(fd, KBASE_IOCTL_MEM_FREE, &f) < 0)
      return -errno;
   if (mem_query(fd, im->gpu_va, KBASE_MEM_QUERY_VA_SIZE, &v) == 0)
      return -EBUSY;
   im->freed_by = "MEM_FREE";
   return 0;
}

/*
 * Submit one WRITE_VALUE job that stores IMPORT_VALUE at gpu_va + IMPORT_OFFSET,
 * optionally declaring the import as an exclusive external resource. Returns
 * the completion event code in *code (0 when no event arrived).
 */
static int
write_into_import(int fd, const struct options *o, uint64_t import_va, bool extres,
                  uint8_t atom_number, uint32_t *code, uint32_t *job_exc)
{
   struct kbase_alloc buf;
   uint64_t flags = 0;
   int ret = alloc_same_va(fd, 2, 2, BASE_MEM_SAME_VA, 0, &buf, &flags);
   if (ret)
      return ret;
   uint8_t *base = buf.cpu;
   memset(base, 0, buf.size);
   uint8_t *atoms = base + PAGE;
   struct base_external_resource *res = (struct base_external_resource *)(base + 512);

   write_value_job((uint32_t *)base, 1, 0, 0, import_va + IMPORT_OFFSET, IMPORT_VALUE);
   res[0].ext_resource = import_va | BASE_EXT_RES_ACCESS_EXCLUSIVE;
   uint32_t req = o->job_core_req | (extres ? BASE_JD_REQ_EXTERNAL_RESOURCES : 0);
   put_atom(atoms, atom_number, req, buf.gpu_va, 0, 0);
   if (extres) {
      struct base_jd_atom *a = (struct base_jd_atom *)atoms;
      a->extres_list = buf.gpu_va + 512;
      a->nr_extres = 1;
   }
   __atomic_thread_fence(__ATOMIC_SEQ_CST);

   *code = 0;
   ret = submit_atoms(fd, atoms, 1, o->atom_stride);
   if (!ret) {
      struct ev_set set;
      ret = collect_events(fd, 1, o->event_timeout_ms, &set);
      if (!ret)
         *code = set.ev[0].event_code;
   }
   *job_exc = ((volatile uint32_t *)base)[0];
   int fret = free_alloc(fd, &buf);
   return ret ? ret : fret;
}

/* Reads back through the exporter's own mapping, as a consumer would. */
static int
dmabuf_check(struct dmabuf *b, uint32_t *at_offset, unsigned *untouched_bad)
{
   int ret = dmabuf_sync(b->fd, DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ);
   if (ret)
      return ret;
   *at_offset = b->cpu[IMPORT_OFFSET / 4];
   *untouched_bad = 0;
   for (size_t i = 0; i < b->size / 4; i++)
      if (i != IMPORT_OFFSET / 4 && b->cpu[i] != IMPORT_FILL)
         (*untouched_bad)++;
   return dmabuf_sync(b->fd, DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ);
}

static int open_context(const struct options *o, void **tracking);

static sigjmp_buf view_jmp;

static void
view_fault(int sig)
{
   siglongjmp(view_jmp, sig);
}

/*
 * Reads the first and last word of the kbase CPU mapping of an import.
 * On SM-A076B (r56p0) touching that mapping raises SIGBUS, so the access is
 * guarded and the fault is reported instead of killing the probe.
 */
static int
read_kbase_view(volatile uint32_t *k, uint32_t *first, uint32_t *last)
{
   struct sigaction sa, old_bus, old_segv;
   memset(&sa, 0, sizeof(sa));
   sa.sa_handler = view_fault;
   sigemptyset(&sa.sa_mask);
   sigaction(SIGBUS, &sa, &old_bus);
   sigaction(SIGSEGV, &sa, &old_segv);
   int sig = sigsetjmp(view_jmp, 1);
   if (sig == 0) {
      *first = k[0];
      *last = k[IMPORT_PAGES * PAGE / 4 - 1];
   }
   sigaction(SIGBUS, &old_bus, NULL);
   sigaction(SIGSEGV, &old_segv, NULL);
   return sig;
}

static void
check_import_no_extres(const struct options *o)
{
   void *tracking = NULL;
   int fd = open_context(o, &tracking);
   if (fd < 0) {
      report(ST_WARN, "G1-19", "import-no-extres: fresh context: %s", strerror(-fd));
      return;
   }
   struct dmabuf b = { .fd = -1 };
   struct kbase_import im;
   uint32_t code = 0, exc = 0, got = 0;
   unsigned bad = 0;
   int ret = dmabuf_alloc(o->heap, IMPORT_PAGES * PAGE, &b);
   if (!ret)
      ret = dmabuf_fill(&b, IMPORT_FILL);
   if (ret) {
      report(ST_WARN, "G1-19", "import-no-extres: dma-buf: %s", strerror(-ret));
      goto out;
   }
   if ((ret = kbase_import_dmabuf(fd, b.fd, &im))) {
      report(ST_WARN, "G1-19", "import-no-extres: MEM_IMPORT: %s", strerror(-ret));
      goto out;
   }
   ret = write_into_import(fd, o, im.gpu_va, false, 51, &code, &exc);
   int cret = dmabuf_check(&b, &got, &bad);
   /* Either outcome is a valid kernel behaviour; the backend must know which. */
   report(ST_INFO, "G1-19",
          "import-no-extres: submit=%s event=0x%x job_exception=0x%x value=0x%08x -> %s",
          ret ? strerror(-ret) : "ok", code, exc, cret ? 0 : got,
          !ret && !cret && code == BASE_JD_EVENT_DONE && got == IMPORT_VALUE
             ? "import is GPU-mapped at import time; extres optional"
             : "import needs BASE_JD_REQ_EXTERNAL_RESOURCES on every atom");
   kbase_import_release(fd, &im);
out:
   dmabuf_release(&b);
   munmap(tracking, PAGE);
   close(fd);
}

static void
check_import(int fd, const struct options *o)
{
   struct dmabuf b = { .fd = -1 };
   struct kbase_import im = { 0 };
   bool imported = false;
   int ret = dmabuf_alloc(o->heap, IMPORT_PAGES * PAGE, &b);
   if (ret) {
      report(ST_FAIL, "G1-17", "import: dma-buf alloc from %s: %s", o->heap, strerror(-ret));
      return;
   }
   if ((ret = dmabuf_fill(&b, IMPORT_FILL))) {
      report(ST_FAIL, "G1-17", "import: DMA_BUF_IOCTL_SYNC: %s", strerror(-ret));
      goto out;
   }
   if ((ret = kbase_import_dmabuf(fd, b.fd, &im))) {
      report(ST_FAIL, "G1-17", "import: MEM_IMPORT UMM: %s", strerror(-ret));
      goto out;
   }
   imported = true;
   uint64_t va_size = 0;
   int qret = mem_query(fd, im.gpu_va, KBASE_MEM_QUERY_VA_SIZE, &va_size);
   const char *view = "not CPU-mapped";
   bool view_ok = true;
   if (im.map && im.cpu_access) {
      uint32_t first = 0, last = 0;
      int sig = read_kbase_view(im.map, &first, &last);
      if (sig) {
         view = sig == SIGBUS ? "kbase CPU mapping faults (SIGBUS): CPU access must use the "
                                "dma-buf mmap"
                              : "kbase CPU mapping faults (SIGSEGV): CPU access must use the "
                                "dma-buf mmap";
      } else {
         view_ok = first == IMPORT_FILL && last == IMPORT_FILL;
         view = view_ok ? "kbase mapping shows dma-buf contents" : "kbase mapping differs";
      }
   }
   bool ok = !qret && va_size == IMPORT_PAGES && im.va_pages == IMPORT_PAGES && view_ok;
   report(ok ? ST_PASS : ST_FAIL, "G1-17",
          "import: UMM %u pages gpu_va=0x%" PRIx64 " out_flags=0x%" PRIx64
          " (same_va=%d need_mmap=%d cpu_access=%d) query=%s; %s",
          IMPORT_PAGES, im.gpu_va, im.flags, !!(im.flags & BASE_MEM_SAME_VA),
          !!(im.flags & BASE_MEM_NEED_MMAP), im.cpu_access,
          qret ? strerror(-qret) : "ok", view);
   if (!ok)
      goto out;

   uint32_t code = 0, exc = 0, got = 0;
   unsigned bad = 0;
   ret = write_into_import(fd, o, im.gpu_va, true, 50, &code, &exc);
   int cret = ret ? 0 : dmabuf_check(&b, &got, &bad);
   ok = !ret && !cret && code == BASE_JD_EVENT_DONE && got == IMPORT_VALUE && bad == 0;
   report(ok ? ST_PASS : ST_FAIL, "G1-18",
          "import-gpu-write: extres atom submit=%s event=0x%x job_exception=0x%x "
          "dma-buf[0x%x]=0x%08x untouched_changed=%u sync=%s",
          ret ? strerror(-ret) : "ok", code, exc, IMPORT_OFFSET, got, bad,
          cret ? strerror(-cret) : "ok");

out:
   if (imported) {
      ret = kbase_import_release(fd, &im);
      if (ret)
         report(ST_FAIL, "G1-17", "import: release: %s", strerror(-ret));
      else
         report(ST_INFO, "G1-17", "import: region released by %s (MEM_QUERY now fails)",
                im.freed_by);
   }
   dmabuf_release(&b);
   if (imported)
      check_import_no_extres(o);
}

static int
open_context(const struct options *o, void **tracking)
{
   int fd = open(o->device, O_RDWR | O_CLOEXEC);
   if (fd < 0)
      return -errno;
   struct kbase_ioctl_version_check v;
   struct kbase_ioctl_set_flags f = { 0 };
   int r = handshake(fd, o->uk_minor, &v);
   if (!r && ioctl(fd, KBASE_IOCTL_SET_FLAGS, &f) < 0)
      r = -errno;
   if (!r) {
      *tracking = mmap(NULL, PAGE, PROT_NONE, MAP_SHARED, fd, BASE_MEM_MAP_TRACKING_HANDLE);
      if (*tracking == MAP_FAILED)
         r = -errno;
   }
   if (r) {
      close(fd);
      return r;
   }
   return fd;
}

static void
check_reopen(const struct options *o)
{
   for (int i = 0; i < 3; i++) {
      int fd = open(o->device, O_RDWR | O_CLOEXEC);
      if (fd < 0) {
         report(ST_FAIL, "G1-16", "lifecycle: reopen %d: %s", i, strerror(errno));
         return;
      }
      struct kbase_ioctl_version_check v;
      struct kbase_ioctl_set_flags f = { 0 };
      int r = handshake(fd, o->uk_minor, &v);
      if (!r && ioctl(fd, KBASE_IOCTL_SET_FLAGS, &f) < 0)
         r = -errno;
      close(fd);
      if (r) {
         report(ST_FAIL, "G1-16", "lifecycle: context %d: %s", i, strerror(-r));
         return;
      }
   }
   report(ST_PASS, "G1-16", "lifecycle: 3 open/handshake/context/close cycles");
}

int
main(int argc, char **argv)
{
   struct options o;
   if (parse_options(argc, argv, &o)) {
      usage(argv[0]);
      return 2;
   }

   printf("kbase-g1-probe %s device=%s events=%d gpu_jobs=%d sync=%d import=%d atom_stride=%u "
          "job_core_req=0x%x\n",
          PROBE_VERSION, o.device, o.events, o.gpu_jobs, o.sync, o.import, o.atom_stride,
          o.job_core_req);

   int fd = open(o.device, O_RDWR | O_CLOEXEC);
   if (fd < 0) {
      report(ST_FAIL, "G1-01", "open: %s: %s", o.device, strerror(errno));
      goto done;
   }
   report(ST_PASS, "G1-01", "open: %s", o.device);

   size_t pre_size = 0;
   int err = 0;
   uint8_t *pre = query_gpuprops(fd, &pre_size, &err);
   if (!pre) {
      report(ST_FAIL, "G1-02", "gpuprops-precontext: %s", strerror(err));
   } else {
      report(ST_PASS, "G1-02", "gpuprops-precontext: %zu bytes before VERSION_CHECK", pre_size);
      struct kbase_gpuprops props;
      enum gpuprops_parse_result pr = gpuprops_parse(pre, pre_size, &props);
      if (pr != GPUPROPS_OK) {
         report(ST_FAIL, "G1-03", "gpuprops-parse: %s", gpuprops_parse_result_str(pr));
      } else {
         report(ST_PASS, "G1-03", "gpuprops-parse: %u properties (%u ids above table)",
                props.count, props.unknown_ids);
         print_props(&props);
         check_props(&props);
      }
   }

   struct kbase_ioctl_version_check v;
   int r = handshake(fd, o.uk_minor, &v);
   if (r) {
      report(ST_FAIL, "G1-06", "version-check-jm: %s", strerror(-r));
      int cfd = open(o.device, O_RDWR | O_CLOEXEC);
      if (cfd >= 0) {
         struct kbase_ioctl_version_check cv = { 1, 0xffff };
         if (ioctl(cfd, KBASE_IOCTL_VERSION_CHECK_CSF, &cv) == 0)
            report(ST_INFO, "G1-06", "kernel answers CSF VERSION_CHECK %u.%u (not a JM driver)",
                   cv.major, cv.minor);
         close(cfd);
      }
      goto close_fd;
   }
   if (v.major != KBASE_JM_UK_MAJOR) {
      report(ST_FAIL, "G1-06", "version-check-jm: kernel UK %u.%u, need major %u", v.major,
             v.minor, KBASE_JM_UK_MAJOR);
      goto close_fd;
   }
   report(ST_PASS, "G1-06", "version-check-jm: UK %u.%u", v.major, v.minor);
   if (v.minor < 20)
      report(ST_WARN, "G1-06", "version-check-jm: UK minor %u predates the 64-byte atom layout",
             v.minor);

   struct kbase_ioctl_set_flags sf = { 0 };
   if (ioctl(fd, KBASE_IOCTL_SET_FLAGS, &sf) < 0) {
      report(ST_FAIL, "G1-07", "set-flags: %s", strerror(errno));
      goto close_fd;
   }
   void *tracking = mmap(NULL, PAGE, PROT_NONE, MAP_SHARED, fd, BASE_MEM_MAP_TRACKING_HANDLE);
   if (tracking == MAP_FAILED) {
      report(ST_FAIL, "G1-07", "context: tracking page mmap: %s", strerror(errno));
      goto close_fd;
   }
   report(ST_PASS, "G1-07", "context: SET_FLAGS + tracking page");

   struct kbase_ioctl_get_context_id cid = { 0 };
   if (ioctl(fd, KBASE_IOCTL_GET_CONTEXT_ID, &cid) == 0)
      report(ST_INFO, "G1-09", "context id=%u", cid.id);

   if (pre) {
      size_t post_size = 0;
      uint8_t *post = query_gpuprops(fd, &post_size, &err);
      bool same = post && post_size == pre_size && !memcmp(pre, post, pre_size);
      report(same ? ST_PASS : ST_FAIL, "G1-08", "gpuprops-stable: post-context blob %s",
             !post ? strerror(err) : same ? "identical" : "differs");
      free(post);
   } else {
      report(ST_SKIP, "G1-08", "gpuprops-stable: no pre-context blob");
   }

   check_memory(fd);

   struct kbase_ioctl_mem_exec_init ei = { .va_pages = 1u << 16 };
   if (ioctl(fd, KBASE_IOCTL_MEM_EXEC_INIT, &ei) < 0)
      report(ST_WARN, "G1-14", "exec-init: %s", strerror(errno));
   else
      report(ST_PASS, "G1-14", "exec-init: EXEC_VA zone of %" PRIu64 " pages", (uint64_t)ei.va_pages);

   check_timeinfo(fd);

   if (o.events)
      check_events(fd, &o);
   else
      report(ST_SKIP, "G3-01", "event-submit: pass --events to run");
   if (o.gpu_jobs)
      check_gpu_jobs(fd, &o);
   else
      report(ST_SKIP, "G2-01", "write-value: pass --gpu-jobs to run");
   if (o.sync)
      check_sync(fd, &o);
   else
      report(ST_SKIP, "G3-03", "sync-file: pass --sync to run");
   if (o.import)
      check_import(fd, &o);
   else
      report(ST_SKIP, "G1-17", "import: pass --import to run");

   munmap(tracking, PAGE);
close_fd:
   free(pre);
   close(fd);
   if (n_fail == 0)
      check_reopen(&o);
done:
   printf("RESULT pass=%u fail=%u warn=%u skip=%u verdict=%s\n", n_pass, n_fail, n_warn, n_skip,
          n_fail ? "FAIL" : "PASS");
   return n_fail ? 1 : 0;
}

/* SPDX-License-Identifier: MIT */
/*
 * Host-only LD_PRELOAD shim emulating a Mali-G57 JM kbase node at
 * /fake/mali0 so the probe's success and failure paths can be exercised
 * without hardware. FAKE_KBASE_MODE: "g57" (default), "csf", "noprops",
 * "badorder" (events out of dependency order). /fake/dma_heap is a dma-buf
 * heap whose buffers are memfds; imports behave like SM-A076B r56p0
 * (NEED_MMAP cookie, released by munmap).
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <poll.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "gpuprops.h"
#include "kbase_uapi.h"

#define FAKE_PATH "/fake/mali0"
#define FAKE_HEAP "/fake/dma_heap"
#define MAX_DMABUFS 16
#define MAX_REGIONS 32
#define MAX_EVENTS 16

struct region {
   bool used, mapped;
   uint64_t cookie, va_pages, commit_pages, flags;
   uintptr_t addr;
   int import_fd;
};

/* Kept outside fk: dma-bufs outlive any one kbase context. */
static int heap_fd = -1;
static int dmabufs[MAX_DMABUFS];
static unsigned n_dmabufs;

static bool
is_dmabuf(int fd)
{
   for (unsigned i = 0; i < n_dmabufs; i++)
      if (dmabufs[i] == fd)
         return true;
   return false;
}

static struct {
   int fd;
   bool versioned, setup;
   struct region regions[MAX_REGIONS];
   struct base_jd_event events[MAX_EVENTS];
   unsigned n_events;
   uint64_t ts;
} fk = { .fd = -1 };

static const char *
mode(void)
{
   const char *m = getenv("FAKE_KBASE_MODE");
   return m ? m : "g57";
}

static size_t
put(uint8_t *b, size_t pos, unsigned id, unsigned sc, uint64_t v)
{
   uint32_t key = (id << 2) | sc;
   memcpy(b + pos, &key, 4);
   memcpy(b + pos + 4, &v, 1u << sc);
   return pos + 4 + (1u << sc);
}

static size_t
props_blob(uint8_t *b)
{
   size_t n = 0;
   n = put(b, n, KBASE_GPUPROP_PRODUCT_ID, 2, 0x9093);
   n = put(b, n, KBASE_GPUPROP_GPU_FREQ_KHZ_MAX, 2, 1100000);
   n = put(b, n, KBASE_GPUPROP_L2_NUM_L2_SLICES, 0, 1);
   n = put(b, n, KBASE_GPUPROP_RAW_SHADER_PRESENT, 3, 0x5);
   n = put(b, n, KBASE_GPUPROP_RAW_MMU_FEATURES, 2, 0x2830);
   n = put(b, n, KBASE_GPUPROP_RAW_AS_PRESENT, 2, 0xff);
   n = put(b, n, KBASE_GPUPROP_RAW_JS_PRESENT, 2, 0x7);
   n = put(b, n, KBASE_GPUPROP_RAW_GPU_ID, 3, 0x90930010);
   return n;
}

int
open(const char *path, int flags, ...)
{
   mode_t m = 0;
   if (flags & O_CREAT) {
      va_list ap;
      va_start(ap, flags);
      m = (mode_t)va_arg(ap, int);
      va_end(ap);
   }
   if (!strcmp(path, FAKE_PATH)) {
      int fd = memfd_create("fake-mali", MFD_CLOEXEC);
      if (fd >= 0) {
         if (fk.fd >= 0)
            memset(&fk, 0, sizeof(fk));
         fk.fd = fd;
         fk.versioned = fk.setup = false;
         fk.n_events = 0;
         memset(fk.regions, 0, sizeof(fk.regions));
      }
      return fd;
   }
   if (!strcmp(path, FAKE_HEAP)) {
      heap_fd = memfd_create("fake-heap", MFD_CLOEXEC);
      return heap_fd;
   }
   return (int)syscall(SYS_openat, AT_FDCWD, path, flags, m);
}

int open64(const char *path, int flags, ...) __attribute__((alias("open")));

static struct region *
find_addr(uint64_t addr)
{
   for (int i = 0; i < MAX_REGIONS; i++)
      if (fk.regions[i].used && fk.regions[i].mapped && fk.regions[i].addr == addr)
         return &fk.regions[i];
   return NULL;
}

static int
fail(int e)
{
   errno = e;
   return -1;
}

struct pending {
   bool live;
   struct base_jd_atom a;
};

static struct pending pend[64];
static bool atom_done[256];

static bool
fd_readable(int fd)
{
   struct pollfd p = { .fd = fd, .events = POLLIN };
   static int (*real)(struct pollfd *, nfds_t, int);
   if (!real)
      real = (int (*)(struct pollfd *, nfds_t, int))dlsym(RTLD_NEXT, "poll");
   return real(&p, 1, 0) == 1 && (p.revents & POLLIN);
}

static void
run_chain(uint64_t jc)
{
   while (jc) {
      uint32_t *job = (uint32_t *)(uintptr_t)jc;
      unsigned type = (job[4] >> 1) & 0x7f;
      if (type == MALI_JOB_TYPE_WRITE_VALUE && job[10] == MALI_WRITE_VALUE_IMMEDIATE_32) {
         uint64_t target = job[8] | ((uint64_t)job[9] << 32);
         *(uint32_t *)(uintptr_t)target = job[12];
      }
      job[0] = MALI_EXCEPTION_DONE;
      jc = job[6] | ((uint64_t)job[7] << 32);
   }
}

static void
complete(struct pending *p)
{
   p->live = false;
   atom_done[p->a.atom_number] = true;
   if (fk.n_events < MAX_EVENTS) {
      struct base_jd_event *e = &fk.events[fk.n_events++];
      memset(e, 0, sizeof(*e));
      e->event_code = BASE_JD_EVENT_DONE;
      e->atom_number = p->a.atom_number;
      e->udata = p->a.udata;
   }
}

static void
process(void)
{
   bool progress = true;
   while (progress) {
      progress = false;
      for (int i = 0; i < 64; i++) {
         struct pending *p = &pend[i];
         if (!p->live)
            continue;
         uint8_t dep = p->a.pre_dep[0].atom_id;
         if (dep && !atom_done[dep])
            continue;
         uint32_t req = p->a.core_req;
         if (req == BASE_JD_REQ_SOFT_EVENT_WAIT && !*(volatile uint8_t *)(uintptr_t)p->a.jc)
            continue;
         if (req == BASE_JD_REQ_SOFT_FENCE_WAIT &&
             !fd_readable(((struct base_fence *)(uintptr_t)p->a.jc)->fd))
            continue;
         if (req == BASE_JD_REQ_SOFT_FENCE_TRIGGER) {
            uint64_t one = 1;
            if (write(((struct base_fence *)(uintptr_t)p->a.jc)->fd, &one, 8) != 8)
               continue;
         }
         if (!(req & BASE_JD_REQ_SOFT_JOB) && req != BASE_JD_REQ_DEP)
            run_chain(p->a.jc);
         complete(p);
         progress = true;
      }
   }
}

static int
do_submit(const struct kbase_ioctl_job_submit *s)
{
   if (s->stride != sizeof(struct base_jd_atom) || s->nr_atoms == 0 || s->nr_atoms > 8)
      return fail(EINVAL);
   unsigned before = fk.n_events;
   for (uint32_t i = 0; i < s->nr_atoms; i++) {
      struct base_jd_atom a;
      memcpy(&a, (const void *)(uintptr_t)(s->addr + (uint64_t)i * s->stride), sizeof(a));
      if (a.atom_number == 0)
         return fail(EINVAL);
      if (a.core_req == BASE_JD_REQ_SOFT_FENCE_TRIGGER) {
         struct base_fence *f = (struct base_fence *)(uintptr_t)a.jc;
         if (f->stream_fd < 0)
            return fail(EINVAL);
         f->fd = eventfd(0, EFD_CLOEXEC);
      }
      int slot = -1;
      for (int j = 0; j < 64 && slot < 0; j++)
         if (!pend[j].live)
            slot = j;
      if (slot < 0)
         return fail(EBUSY);
      atom_done[a.atom_number] = false;
      pend[slot].live = true;
      pend[slot].a = a;
   }
   process();
   if (!strcmp(mode(), "badorder") && fk.n_events - before == 2) {
      struct base_jd_event t = fk.events[fk.n_events - 1];
      fk.events[fk.n_events - 1] = fk.events[fk.n_events - 2];
      fk.events[fk.n_events - 2] = t;
   }
   return 0;
}

int
ioctl(int fd, unsigned long req, ...)
{
   va_list ap;
   va_start(ap, req);
   void *arg = va_arg(ap, void *);
   va_end(ap);

   if (fd >= 0 && fd == heap_fd && req == DMA_HEAP_IOCTL_ALLOC) {
      struct dma_heap_allocation_data *d = arg;
      if (n_dmabufs == MAX_DMABUFS)
         return fail(ENOMEM);
      int b = memfd_create("fake-dmabuf", MFD_CLOEXEC);
      if (b < 0 || ftruncate(b, (off_t)d->len) < 0)
         return fail(ENOMEM);
      dmabufs[n_dmabufs++] = b;
      d->fd = (uint32_t)b;
      return 0;
   }
   if (fd >= 0 && req == DMA_BUF_IOCTL_SYNC && is_dmabuf(fd))
      return 0;
   if (fd != fk.fd || fd < 0)
      return (int)syscall(SYS_ioctl, fd, req, arg);

   bool csf = !strcmp(mode(), "csf");
   if (req == KBASE_IOCTL_GET_GPUPROPS) {
      if (!strcmp(mode(), "noprops"))
         return fail(EPERM);
      struct kbase_ioctl_get_gpuprops *q = arg;
      uint8_t blob[256];
      size_t n = props_blob(blob);
      if (q->flags)
         return fail(EINVAL);
      if (q->size == 0)
         return (int)n;
      if (q->size < n)
         return fail(EINVAL);
      memcpy((void *)(uintptr_t)q->buffer, blob, n);
      return (int)n;
   }
   if (req == KBASE_IOCTL_VERSION_CHECK_JM) {
      if (csf)
         return fail(EPERM);
      struct kbase_ioctl_version_check *v = arg;
      if (v->major != 11)
         return fail(EINVAL);
      if (v->minor > 46)
         v->minor = 46;
      fk.versioned = true;
      return 0;
   }
   if (req == KBASE_IOCTL_VERSION_CHECK_CSF) {
      struct kbase_ioctl_version_check *v = arg;
      if (!csf)
         return fail(EPERM);
      v->major = 1;
      v->minor = 22;
      return 0;
   }
   if (req == KBASE_IOCTL_SET_FLAGS) {
      if (!fk.versioned)
         return fail(EPERM);
      fk.setup = true;
      return 0;
   }
   if (!fk.setup)
      return fail(EPERM);

   switch (req) {
   case KBASE_IOCTL_GET_CONTEXT_ID:
      ((struct kbase_ioctl_get_context_id *)arg)->id = 7;
      return 0;
   case KBASE_IOCTL_MEM_ALLOC: {
      union kbase_ioctl_mem_alloc *a = arg;
      if (!a->in.va_pages || a->in.commit_pages > a->in.va_pages)
         return fail(EINVAL);
      if ((a->in.flags & BASE_MEM_GROW_ON_GPF) && !a->in.extension)
         return fail(EINVAL);
      for (int i = 0; i < MAX_REGIONS; i++) {
         struct region *r = &fk.regions[i];
         if (r->used)
            continue;
         memset(r, 0, sizeof(*r));
         r->used = true;
         r->cookie = (64ull + (uint64_t)i) << 12;
         r->va_pages = a->in.va_pages;
         r->commit_pages = a->in.commit_pages;
         r->flags = a->in.flags | BASE_MEM_SAME_VA;
         a->out.flags = r->flags;
         a->out.gpu_va = r->cookie;
         return 0;
      }
      return fail(ENOMEM);
   }
   case KBASE_IOCTL_MEM_IMPORT: {
      union kbase_ioctl_mem_import *im = arg;
      int bfd = *(int *)(uintptr_t)im->in.phandle;
      off_t size = lseek(bfd, 0, SEEK_END);
      if (im->in.type != BASE_MEM_IMPORT_TYPE_UMM || !is_dmabuf(bfd) || size <= 0)
         return fail(EINVAL);
      for (int i = 0; i < MAX_REGIONS; i++) {
         struct region *r = &fk.regions[i];
         if (r->used)
            continue;
         memset(r, 0, sizeof(*r));
         r->used = true;
         r->cookie = (64ull + (uint64_t)i) << 12;
         r->va_pages = r->commit_pages = (uint64_t)size / 4096u;
         r->flags = (im->in.flags & ~BASE_MEM_SAME_VA) | BASE_MEM_NEED_MMAP | (1ull << 12);
         r->import_fd = bfd;
         im->out.flags = r->flags;
         im->out.gpu_va = r->cookie;
         im->out.va_pages = r->va_pages;
         return 0;
      }
      return fail(ENOMEM);
   }
   case KBASE_IOCTL_MEM_QUERY: {
      union kbase_ioctl_mem_query *q = arg;
      struct region *r = find_addr(q->in.gpu_addr);
      if (!r)
         return fail(EINVAL);
      uint64_t what = q->in.query;
      q->out.value = what == KBASE_MEM_QUERY_VA_SIZE       ? r->va_pages
                     : what == KBASE_MEM_QUERY_COMMIT_SIZE ? r->commit_pages
                                                           : r->flags;
      return 0;
   }
   case KBASE_IOCTL_MEM_COMMIT: {
      struct kbase_ioctl_mem_commit *c = arg;
      struct region *r = find_addr(c->gpu_addr);
      if (!r || !(r->flags & BASE_MEM_GROW_ON_GPF) || c->pages > r->va_pages)
         return fail(EINVAL);
      r->commit_pages = c->pages;
      return 0;
   }
   case KBASE_IOCTL_MEM_FREE:
      /* Matches SM-A076B r56p0: SAME_VA regions are released by munmap. */
      return fail(EINVAL);
   case KBASE_IOCTL_MEM_EXEC_INIT:
      return 0;
   case KBASE_IOCTL_GET_CPU_GPU_TIMEINFO: {
      union kbase_ioctl_get_cpu_gpu_timeinfo *t = arg;
      fk.ts += 1000;
      memset(&t->out, 0, sizeof(t->out));
      t->out.timestamp = fk.ts;
      t->out.sec = 1;
      return 0;
   }
   case KBASE_IOCTL_JOB_SUBMIT:
      return do_submit(arg);
   case KBASE_IOCTL_STREAM_CREATE:
      return eventfd(0, EFD_CLOEXEC);
   case KBASE_IOCTL_SOFT_EVENT_UPDATE: {
      struct kbase_ioctl_soft_event_update *u = arg;
      if (u->flags)
         return fail(EINVAL);
      *(volatile uint8_t *)(uintptr_t)u->event = (uint8_t)u->new_status;
      process();
      return 0;
   }
   }
   return fail(ENOTTY);
}

void *
mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off)
{
   static void *(*real)(void *, size_t, int, int, int, off_t);
   if (!real)
      real = (void *(*)(void *, size_t, int, int, int, off_t))dlsym(RTLD_NEXT, "mmap");
   if (fd < 0 || fd != fk.fd)
      return real(addr, len, prot, flags, fd, off);

   if ((uint64_t)off == BASE_MEM_MAP_TRACKING_HANDLE) {
      if (!fk.setup) {
         errno = EINVAL;
         return MAP_FAILED;
      }
      return real(NULL, len, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   }
   for (int i = 0; i < MAX_REGIONS; i++) {
      struct region *r = &fk.regions[i];
      if (r->used && !r->mapped && r->cookie == (uint64_t)off) {
         if (len != r->va_pages * 4096u) {
            errno = EINVAL;
            return MAP_FAILED;
         }
         void *p = r->import_fd > 0
                      ? real(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, r->import_fd, 0)
                      : real(NULL, len, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
         if (p != MAP_FAILED) {
            r->mapped = true;
            r->addr = (uintptr_t)p;
         }
         return p;
      }
   }
   errno = EINVAL;
   return MAP_FAILED;
}

int
munmap(void *addr, size_t len)
{
   static int (*real)(void *, size_t);
   if (!real)
      real = (int (*)(void *, size_t))dlsym(RTLD_NEXT, "munmap");
   struct region *r = find_addr((uint64_t)(uintptr_t)addr);
   if (r)
      r->used = false;
   return real(addr, len);
}

#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
int
poll(struct pollfd *fds, nfds_t n, int timeout)
{
   if (n == 1 && fds[0].fd == fk.fd && fk.fd >= 0) {
      fds[0].revents = fk.n_events ? POLLIN : 0;
      return fk.n_events ? 1 : 0;
   }
   static int (*real)(struct pollfd *, nfds_t, int);
   if (!real)
      real = (int (*)(struct pollfd *, nfds_t, int))dlsym(RTLD_NEXT, "poll");
   return real(fds, n, timeout);
}

ssize_t
read(int fd, void *buf, size_t count)
{
   if (fd == fk.fd && fd >= 0) {
      if (!fk.n_events)
         return fail(EAGAIN);
      if (count < sizeof(struct base_jd_event))
         return fail(EINVAL);
      memcpy(buf, &fk.events[0], sizeof(struct base_jd_event));
      memmove(&fk.events[0], &fk.events[1], (--fk.n_events) * sizeof(fk.events[0]));
      return sizeof(struct base_jd_event);
   }
   return syscall(SYS_read, fd, buf, count);
}

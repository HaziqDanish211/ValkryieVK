/* Copyright © 2021 Igalia S.L.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */



#ifndef _PANFROST_TRACEPOINTS_PERFETTO_H
#define _PANFROST_TRACEPOINTS_PERFETTO_H

#include "util/perf/u_perfetto.h"
#ifdef ANDROID_LIBPERFETTO
#include <perfetto/trace/clock_snapshot.pbzero.h>
#include <perfetto/trace/gpu/gpu_render_stage_event.pbzero.h>
#include <perfetto/trace/gpu/vulkan_api_event.pbzero.h>
#endif


UNUSED static const char *tracepoint_names[] = {
   "panfrost_start_vertex_tiler",
   "panfrost_end_vertex_tiler",
   "panfrost_start_fragment",
   "panfrost_end_fragment",
   "panfrost_start_batch",
   "panfrost_end_batch",
   "panfrost_start_barrier",
   "panfrost_end_barrier",
   "panfrost_start_cache_flush",
   "panfrost_end_cache_flush",
   "panfrost_start_compute",
   "panfrost_end_compute",
   "panfrost_start_compute_indirect",
   "panfrost_end_compute_indirect",
};

typedef void (*trace_payload_as_extra_func)(perfetto::protos::pbzero::GpuRenderStageEvent *, const void*, const void*);

static void UNUSED
trace_payload_as_extra_panfrost_start_vertex_tiler(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_vertex_tiler *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_vertex_tiler(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_vertex_tiler *payload,
                                     const void *indirect_data)
{
   UNUSED char buf[128];

   {
      auto data = event->add_extra_data();
      data->set_name("draw_count", 10);

      
      const int slen = sprintf(buf, "%u", payload->draw_count);

      data->set_value(buf, slen);
   }

}
static void UNUSED
trace_payload_as_extra_panfrost_start_fragment(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_fragment *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_fragment(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_fragment *payload,
                                     const void *indirect_data)
{
   UNUSED char buf[128];

   event->set_submission_id(payload->submission_id);
   {
      auto data = event->add_extra_data();
      data->set_name("cbuf0_format", 12);

      
      const char *str = util_format_description(payload->cbuf0_format)->short_name;
      if (str != NULL)
          data->set_value(str);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("zs_format", 9);

      
      const char *str = util_format_description(payload->zs_format)->short_name;
      if (str != NULL)
          data->set_value(str);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("width", 5);

      
      const int slen = sprintf(buf, "%u", payload->width);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("height", 6);

      
      const int slen = sprintf(buf, "%u", payload->height);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("mrts", 4);

      
      const int slen = sprintf(buf, "%u", payload->mrts);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("samples", 7);

      
      const int slen = sprintf(buf, "%u", payload->samples);

      data->set_value(buf, slen);
   }

}
static void UNUSED
trace_payload_as_extra_panfrost_start_batch(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_batch *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_batch(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_batch *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_start_barrier(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_barrier *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_barrier(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_barrier *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_start_cache_flush(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_cache_flush *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_cache_flush(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_cache_flush *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_start_compute(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_compute *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_compute(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_compute *payload,
                                     const void *indirect_data)
{
   UNUSED char buf[128];

   {
      auto data = event->add_extra_data();
      data->set_name("local_size_x", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_x);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("local_size_y", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_y);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("local_size_z", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_z);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_x", 12);

      
      const int slen = sprintf(buf, "%u", payload->num_groups_x);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_y", 12);

      
      const int slen = sprintf(buf, "%u", payload->num_groups_y);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_z", 12);

      
      const int slen = sprintf(buf, "%u", payload->num_groups_z);

      data->set_value(buf, slen);
   }

}
static void UNUSED
trace_payload_as_extra_panfrost_start_compute_indirect(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_start_compute_indirect *payload,
                                     const void *indirect_data)
{
}
static void UNUSED
trace_payload_as_extra_panfrost_end_compute_indirect(perfetto::protos::pbzero::GpuRenderStageEvent *event,
                                     const struct trace_panfrost_end_compute_indirect *payload,
                                     const void *indirect_data)
{
   UNUSED char buf[128];

   {
      auto data = event->add_extra_data();
      data->set_name("local_size_x", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_x);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("local_size_y", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_y);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("local_size_z", 12);

      
      const int slen = sprintf(buf, "%u", payload->local_size_z);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_x", 12);

      const uint32_t* __num_groups_x = (const uint32_t*)((uint8_t *)indirect_data + 0);
      
      const int slen = sprintf(buf, "%u", *__num_groups_x);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_y", 12);

      const uint32_t* __num_groups_y = (const uint32_t*)((uint8_t *)indirect_data + sizeof(uint32_t));
      
      const int slen = sprintf(buf, "%u", *__num_groups_y);

      data->set_value(buf, slen);
   }
   {
      auto data = event->add_extra_data();
      data->set_name("num_groups_z", 12);

      const uint32_t* __num_groups_z = (const uint32_t*)((uint8_t *)indirect_data + sizeof(uint32_t) + sizeof(uint32_t));
      
      const int slen = sprintf(buf, "%u", *__num_groups_z);

      data->set_value(buf, slen);
   }

}

#endif /* _PANFROST_TRACEPOINTS_PERFETTO_H */

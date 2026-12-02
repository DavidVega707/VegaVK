#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "mali_kbase_ioctl.h"

struct gpuprop_kv {
   uint32_t key;
   uint32_t size_bytes;
   uint64_t val;
};

static const char *
gpuprop_name(uint32_t key)
{
   switch (key) {
   case KBASE_GPUPROP_PRODUCT_ID: return "PRODUCT_ID";
   case KBASE_GPUPROP_VERSION_STATUS: return "VERSION_STATUS";
   case KBASE_GPUPROP_MINOR_REVISION: return "MINOR_REVISION";
   case KBASE_GPUPROP_MAJOR_REVISION: return "MAJOR_REVISION";
   case KBASE_GPUPROP_GPU_FREQ_KHZ_MAX: return "GPU_FREQ_KHZ_MAX";
   case KBASE_GPUPROP_LOG2_PROGRAM_COUNTER_SIZE: return "LOG2_PROGRAM_COUNTER_SIZE";
   case KBASE_GPUPROP_TEXTURE_FEATURES_0: return "TEXTURE_FEATURES_0";
   case KBASE_GPUPROP_TEXTURE_FEATURES_1: return "TEXTURE_FEATURES_1";
   case KBASE_GPUPROP_TEXTURE_FEATURES_2: return "TEXTURE_FEATURES_2";
   case KBASE_GPUPROP_GPU_AVAILABLE_MEMORY_SIZE: return "GPU_AVAILABLE_MEMORY_SIZE";
   case KBASE_GPUPROP_L2_LOG2_LINE_SIZE: return "L2_LOG2_LINE_SIZE";
   case KBASE_GPUPROP_L2_LOG2_CACHE_SIZE: return "L2_LOG2_CACHE_SIZE";
   case KBASE_GPUPROP_L2_NUM_L2_SLICES: return "L2_NUM_L2_SLICES";
   case KBASE_GPUPROP_TILER_BIN_SIZE_BYTES: return "TILER_BIN_SIZE_BYTES";
   case KBASE_GPUPROP_TILER_MAX_ACTIVE_LEVELS: return "TILER_MAX_ACTIVE_LEVELS";
   case KBASE_GPUPROP_MAX_THREADS: return "MAX_THREADS";
   case KBASE_GPUPROP_MAX_WORKGROUP_SIZE: return "MAX_WORKGROUP_SIZE";
   case KBASE_GPUPROP_MAX_BARRIER_SIZE: return "MAX_BARRIER_SIZE";
   case KBASE_GPUPROP_MAX_REGISTERS: return "MAX_REGISTERS";
   case KBASE_GPUPROP_MAX_TASK_QUEUE: return "MAX_TASK_QUEUE";
   case KBASE_GPUPROP_MAX_THREAD_GROUP_SPLIT: return "MAX_THREAD_GROUP_SPLIT";
   case KBASE_GPUPROP_IMPL_TECH: return "IMPL_TECH";
   case KBASE_GPUPROP_RAW_SHADER_PRESENT: return "RAW_SHADER_PRESENT";
   case KBASE_GPUPROP_RAW_TILER_PRESENT: return "RAW_TILER_PRESENT";
   case KBASE_GPUPROP_RAW_L2_PRESENT: return "RAW_L2_PRESENT";
   case KBASE_GPUPROP_RAW_STACK_PRESENT: return "RAW_STACK_PRESENT";
   case KBASE_GPUPROP_RAW_L2_FEATURES: return "RAW_L2_FEATURES";
   case KBASE_GPUPROP_RAW_CORE_FEATURES: return "RAW_CORE_FEATURES";
   case KBASE_GPUPROP_RAW_MEM_FEATURES: return "RAW_MEM_FEATURES";
   case KBASE_GPUPROP_RAW_MMU_FEATURES: return "RAW_MMU_FEATURES";
   case KBASE_GPUPROP_RAW_AS_PRESENT: return "RAW_AS_PRESENT";
   case KBASE_GPUPROP_RAW_JS_PRESENT: return "RAW_JS_PRESENT";
   case KBASE_GPUPROP_RAW_JS_FEATURES_0: return "RAW_JS_FEATURES_0";
   case KBASE_GPUPROP_RAW_TILER_FEATURES: return "RAW_TILER_FEATURES";
   case KBASE_GPUPROP_RAW_TEXTURE_FEATURES_0: return "RAW_TEXTURE_FEATURES_0";
   case KBASE_GPUPROP_RAW_TEXTURE_FEATURES_1: return "RAW_TEXTURE_FEATURES_1";
   case KBASE_GPUPROP_RAW_TEXTURE_FEATURES_2: return "RAW_TEXTURE_FEATURES_2";
   case KBASE_GPUPROP_RAW_GPU_ID: return "RAW_GPU_ID";
   case KBASE_GPUPROP_RAW_THREAD_MAX_THREADS: return "RAW_THREAD_MAX_THREADS";
   case KBASE_GPUPROP_RAW_THREAD_MAX_WORKGROUP_SIZE: return "RAW_THREAD_MAX_WORKGROUP_SIZE";
   case KBASE_GPUPROP_RAW_THREAD_MAX_BARRIER_SIZE: return "RAW_THREAD_MAX_BARRIER_SIZE";
   case KBASE_GPUPROP_RAW_THREAD_FEATURES: return "RAW_THREAD_FEATURES";
   case KBASE_GPUPROP_RAW_COHERENCY_MODE: return "RAW_COHERENCY_MODE";
   case KBASE_GPUPROP_COHERENCY_NUM_GROUPS: return "COHERENCY_NUM_GROUPS";
   case KBASE_GPUPROP_COHERENCY_NUM_CORE_GROUPS: return "COHERENCY_NUM_CORE_GROUPS";
   case KBASE_GPUPROP_COHERENCY_COHERENCY: return "COHERENCY_COHERENCY";
   case KBASE_GPUPROP_COHERENCY_GROUP_0: return "COHERENCY_GROUP_0";
   case KBASE_GPUPROP_TEXTURE_FEATURES_3: return "TEXTURE_FEATURES_3";
   case KBASE_GPUPROP_RAW_TEXTURE_FEATURES_3: return "RAW_TEXTURE_FEATURES_3";
   case KBASE_GPUPROP_NUM_EXEC_ENGINES: return "NUM_EXEC_ENGINES";
   case KBASE_GPUPROP_RAW_THREAD_TLS_ALLOC: return "RAW_THREAD_TLS_ALLOC";
   case KBASE_GPUPROP_TLS_ALLOC: return "TLS_ALLOC";
   case KBASE_GPUPROP_RAW_GPU_FEATURES: return "RAW_GPU_FEATURES";
   default: return "UNKNOWN";
   }
}

static uint64_t
find_prop(const struct gpuprop_kv *kvs, size_t count, uint32_t key, uint64_t def)
{
   for (size_t i = 0; i < count; i++) {
      if (kvs[i].key == key)
         return kvs[i].val;
   }
   return def;
}

int
main(void)
{
   long page_size = sysconf(_SC_PAGESIZE);
   int fd = open("/dev/mali0", O_RDWR | O_CLOEXEC);
   if (fd < 0) {
      fprintf(stderr, "open(/dev/mali0) failed: %s\n", strerror(errno));
      return 1;
   }

   struct kbase_ioctl_version_check ver = { 0 };
   int is_csf = 1;
   if (ioctl(fd, KBASE_IOCTL_VERSION_CHECK_CSF, &ver) < 0) {
      int csf_err = errno;
      ver.major = 0;
      ver.minor = 0;
      if (ioctl(fd, KBASE_IOCTL_VERSION_CHECK_JM, &ver) < 0) {
         fprintf(stderr, "VERSION_CHECK failed (csf=%s, jm=%s)\n",
                 strerror(csf_err), strerror(errno));
         close(fd);
         return 1;
      }
      is_csf = 0;
   }

   struct kbase_ioctl_set_flags flags = {
      .create_flags = BASE_CONTEXT_CREATE_FLAG_NONE,
   };
   if (ioctl(fd, KBASE_IOCTL_SET_FLAGS, &flags) < 0) {
      fprintf(stderr, "SET_FLAGS failed: %s\n", strerror(errno));
      close(fd);
      return 1;
   }

   void *tracking_page = mmap(NULL, (size_t)page_size, PROT_NONE, MAP_SHARED,
                              fd, (off_t)(3ull * (uint64_t)page_size));
   int tracking_ok = (tracking_page != MAP_FAILED);

   struct kbase_ioctl_get_gpuprops gp_req = { 0 };
   int prop_sz = ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &gp_req);
   if (prop_sz <= 0) {
      fprintf(stderr, "GET_GPUPROPS probe failed: ret=%d errno=%s\n",
              prop_sz, strerror(errno));
      close(fd);
      return 1;
   }

   uint8_t *buf = calloc(1, (size_t)prop_sz);
   gp_req.buffer = (uintptr_t)buf;
   gp_req.size = (uint32_t)prop_sz;
   if (ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &gp_req) < 0) {
      fprintf(stderr, "GET_GPUPROPS fill failed: %s\n", strerror(errno));
      free(buf);
      close(fd);
      return 1;
   }

   struct gpuprop_kv kvs[256];
   size_t kv_count = 0;
   size_t off = 0;
   while (off + 4 <= (size_t)prop_sz && kv_count < 256) {
      uint32_t hdr = 0;
      memcpy(&hdr, buf + off, 4);
      off += 4;
      uint32_t key = hdr >> 2;
      uint32_t size_bytes = 1u << (hdr & 0x3u);
      if (off + size_bytes > (size_t)prop_sz)
         break;
      uint64_t val = 0;
      memcpy(&val, buf + off, size_bytes);
      off += size_bytes;
      kvs[kv_count++] = (struct gpuprop_kv){ key, size_bytes, val };
   }

   /* Probe CSF global interface */
   int glb_ok = 0;
   union kbase_ioctl_cs_get_glb_iface glb = { 0 };
   struct basep_cs_group_control *groups = NULL;
   struct basep_cs_stream_control *streams = NULL;
   if (is_csf && ioctl(fd, KBASE_IOCTL_CS_GET_GLB_IFACE, &glb) == 0) {
      uint32_t gn = glb.out.group_num;
      uint32_t sn = glb.out.total_stream_num;
      if (gn > 0 && sn > 0) {
         groups = calloc(gn, sizeof(*groups));
         streams = calloc(sn, sizeof(*streams));
         glb.in.max_group_num = gn;
         glb.in.max_total_stream_num = sn;
         glb.in.groups_ptr = (uintptr_t)groups;
         glb.in.streams_ptr = (uintptr_t)streams;
         if (ioctl(fd, KBASE_IOCTL_CS_GET_GLB_IFACE, &glb) == 0)
            glb_ok = 1;
      }
   }

   /* Probe MEM_ALLOC_EX vs MEM_ALLOC */
   uint64_t alloc_flags = BASE_MEM_PROT_CPU_RD | BASE_MEM_PROT_CPU_WR |
                          BASE_MEM_PROT_GPU_RD | BASE_MEM_SAME_VA;
   union kbase_ioctl_mem_alloc_ex aex = {
      .in = { .va_pages = 1, .commit_pages = 1, .flags = alloc_flags },
   };
   int mem_alloc_ex_ok = 0, mem_alloc_ex_errno = 0;
   if (ioctl(fd, KBASE_IOCTL_MEM_ALLOC_EX, &aex) == 0) {
      mem_alloc_ex_ok = 1;
      if (aex.out.flags & BASE_MEM_SAME_VA) {
         void *p = mmap(NULL, (size_t)page_size, PROT_READ | PROT_WRITE,
                        MAP_SHARED, fd, (off_t)aex.out.gpu_va);
         if (p != MAP_FAILED)
            munmap(p, (size_t)page_size);
      } else {
         struct kbase_ioctl_mem_free fr = { .gpu_addr = aex.out.gpu_va };
         ioctl(fd, KBASE_IOCTL_MEM_FREE, &fr);
      }
   } else {
      mem_alloc_ex_errno = errno;
   }

   union kbase_ioctl_mem_alloc aleg = {
      .in = { .va_pages = 1, .commit_pages = 1, .flags = alloc_flags },
   };
   int mem_alloc_ok = 0, mem_alloc_errno = 0;
   if (ioctl(fd, KBASE_IOCTL_MEM_ALLOC, &aleg) == 0) {
      mem_alloc_ok = 1;
      if (aleg.out.flags & BASE_MEM_SAME_VA) {
         void *p = mmap(NULL, (size_t)page_size, PROT_READ | PROT_WRITE,
                        MAP_SHARED, fd, (off_t)aleg.out.gpu_va);
         if (p != MAP_FAILED)
            munmap(p, (size_t)page_size);
      } else {
         struct kbase_ioctl_mem_free fr = { .gpu_addr = aleg.out.gpu_va };
         ioctl(fd, KBASE_IOCTL_MEM_FREE, &fr);
      }
   } else {
      mem_alloc_errno = errno;
   }

   uint64_t raw_gpu_id = find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_GPU_ID, 0);
   uint64_t product_id = find_prop(kvs, kv_count, KBASE_GPUPROP_PRODUCT_ID, 0);
   uint64_t major_rev = find_prop(kvs, kv_count, KBASE_GPUPROP_MAJOR_REVISION, 0);
   uint64_t minor_rev = find_prop(kvs, kv_count, KBASE_GPUPROP_MINOR_REVISION, 0);
   uint64_t ver_status = find_prop(kvs, kv_count, KBASE_GPUPROP_VERSION_STATUS, 0);
   uint32_t arch_major = raw_gpu_id ? (uint32_t)((raw_gpu_id >> 28) & 0xf)
                                    : (uint32_t)((product_id >> 12) & 0xf);

   printf("{\n");
   printf("  \"device\": \"/dev/mali0\",\n");
   printf("  \"page_size\": %ld,\n", page_size);
   printf("  \"flavour\": \"%s\",\n", is_csf ? "CSF" : "JM");
   printf("  \"uapi_version\": \"%u.%u\",\n", ver.major, ver.minor);
   printf("  \"tracking_page_mmap_ok\": %s,\n", tracking_ok ? "true" : "false");
   printf("  \"mem_alloc_ex\": { \"ok\": %s, \"errno\": %d },\n",
          mem_alloc_ex_ok ? "true" : "false", mem_alloc_ex_errno);
   printf("  \"mem_alloc_legacy\": { \"ok\": %s, \"errno\": %d },\n",
          mem_alloc_ok ? "true" : "false", mem_alloc_errno);
   printf("  \"gpu\": {\n");
   printf("    \"raw_gpu_id\": \"0x%08" PRIx64 "\",\n", raw_gpu_id);
   printf("    \"product_id\": \"0x%04" PRIx64 "\",\n", product_id);
   printf("    \"arch_major\": %u,\n", arch_major);
   printf("    \"major_revision\": %" PRIu64 ",\n", major_rev);
   printf("    \"minor_revision\": %" PRIu64 ",\n", minor_rev);
   printf("    \"version_status\": %" PRIu64 ",\n", ver_status);
   printf("    \"shader_present\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_SHADER_PRESENT, 0));
   printf("    \"shader_cores\": %d,\n",
          __builtin_popcountll(find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_SHADER_PRESENT, 0)));
   printf("    \"tiler_present\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_TILER_PRESENT, 0));
   printf("    \"l2_present\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_L2_PRESENT, 0));
   printf("    \"l2_features\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_L2_FEATURES, 0));
   printf("    \"core_features\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_CORE_FEATURES, 0));
   printf("    \"mem_features\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_MEM_FEATURES, 0));
   printf("    \"mmu_features\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_MMU_FEATURES, 0));
   printf("    \"coherency_mode\": %" PRIu64 ",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_COHERENCY_MODE, 0));
   printf("    \"gpu_features\": \"0x%" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_GPU_FEATURES, 0));
   printf("    \"texture_features\": [\n");
   printf("      \"0x%08" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_TEXTURE_FEATURES_0, 0));
   printf("      \"0x%08" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_TEXTURE_FEATURES_1, 0));
   printf("      \"0x%08" PRIx64 "\",\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_TEXTURE_FEATURES_2, 0));
   printf("      \"0x%08" PRIx64 "\"\n",
          find_prop(kvs, kv_count, KBASE_GPUPROP_RAW_TEXTURE_FEATURES_3, 0));
   printf("    ]\n");
   printf("  },\n");

   printf("  \"csf_glb_iface\": {\n");
   printf("    \"ok\": %s,\n", glb_ok ? "true" : "false");
   if (glb_ok) {
      printf("    \"glb_version\": \"0x%08x\",\n", glb.out.glb_version);
      printf("    \"features\": \"0x%08x\",\n", glb.out.features);
      printf("    \"group_num\": %u,\n", glb.out.group_num);
      printf("    \"total_stream_num\": %u,\n", glb.out.total_stream_num);
      printf("    \"prfcnt_size\": %u,\n", glb.out.prfcnt_size);
      printf("    \"instr_features\": \"0x%08x\",\n", glb.out.instr_features);
      printf("    \"group0_stream_num\": %u,\n", groups[0].stream_num);
      printf("    \"group0_suspend_size\": %u,\n", groups[0].suspend_size);
      printf("    \"stream0_features\": \"0x%08x\"\n", streams[0].features);
   } else {
      printf("    \"errno\": %d\n", errno);
   }
   printf("  },\n");

   printf("  \"raw_gpuprops\": [\n");
   for (size_t i = 0; i < kv_count; i++) {
      printf("    { \"key\": %u, \"name\": \"%s\", \"bytes\": %u, \"val\": %" PRIu64 ", \"hex\": \"0x%" PRIx64 "\" }%s\n",
             kvs[i].key, gpuprop_name(kvs[i].key), kvs[i].size_bytes,
             kvs[i].val, kvs[i].val, (i + 1 < kv_count) ? "," : "");
   }
   printf("  ]\n");
   printf("}\n");

   free(groups);
   free(streams);
   free(buf);
   if (tracking_ok)
      munmap(tracking_page, (size_t)page_size);
   close(fd);
   return 0;
}

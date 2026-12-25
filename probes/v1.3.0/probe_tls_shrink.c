#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#include "tls_sparse_build/probe_shaders.h"

static inline uint32_t h32(uint32_t x) {
   x ^= x >> 16;
   x *= 0x7feb352du;
   x ^= x >> 15;
   x *= 0x846ca68bu;
   x ^= x >> 16;
   return x;
}

static uint32_t ref_tls_comp(uint32_t gid, uint32_t seed, uint32_t iters,
                             uint32_t N, uint32_t seed_mul,
                             uint32_t m0, uint32_t m1, uint32_t a1) {
   uint32_t arr[1280];
   uint32_t s = h32(gid ^ (seed * seed_mul));
   for (uint32_t i = 0; i < N; i++) {
      s = h32(s ^ (i * 0x9e3779b9u));
      arr[i] = s;
   }
   uint32_t acc = 0;
   for (uint32_t k = 0; k < iters; k++) {
      uint32_t idx0 = h32(s + k * m0) % N;
      uint32_t idx1 = h32(s ^ (k * m1 + a1)) % N;
      uint32_t v = arr[idx0] ^ (arr[idx1] + k);
      arr[idx1] = v;
      acc = h32(acc ^ v);
      s = v;
   }
   return acc ^ arr[(s ^ seed) % N];
}

static void read_mem_stats(long *vm_size_kb, long *vm_rss_kb, long *mali_maps) {
   *vm_size_kb = -1;
   *vm_rss_kb = -1;
   *mali_maps = -1;
   FILE *f = fopen("/proc/self/status", "r");
   if (f) {
      char line[256];
      while (fgets(line, sizeof(line), f)) {
         if (!strncmp(line, "VmSize:", 7)) *vm_size_kb = strtol(line + 7, NULL, 10);
         else if (!strncmp(line, "VmRSS:", 6)) *vm_rss_kb = strtol(line + 6, NULL, 10);
      }
      fclose(f);
   }
   f = fopen("/proc/self/maps", "r");
   if (f) {
      char line[512];
      long cnt = 0;
      while (fgets(line, sizeof(line), f)) {
         if (strstr(line, "/dev/mali0")) cnt++;
      }
      *mali_maps = cnt;
      fclose(f);
   }
}

#define DECL_VK(fn) static PFN_##fn p_##fn
static PFN_vkGetInstanceProcAddr gipa;
static PFN_vkGetDeviceProcAddr gdpa;
DECL_VK(vkCreateInstance); DECL_VK(vkDestroyInstance); DECL_VK(vkEnumeratePhysicalDevices);
DECL_VK(vkGetPhysicalDeviceMemoryProperties); DECL_VK(vkGetPhysicalDeviceQueueFamilyProperties);
DECL_VK(vkCreateDevice); DECL_VK(vkDestroyDevice); DECL_VK(vkGetDeviceQueue);
DECL_VK(vkCreateBuffer); DECL_VK(vkDestroyBuffer); DECL_VK(vkGetBufferMemoryRequirements);
DECL_VK(vkBindBufferMemory); DECL_VK(vkAllocateMemory); DECL_VK(vkFreeMemory);
DECL_VK(vkMapMemory); DECL_VK(vkUnmapMemory); DECL_VK(vkInvalidateMappedMemoryRanges);
DECL_VK(vkCreateShaderModule); DECL_VK(vkDestroyShaderModule);
DECL_VK(vkCreateDescriptorSetLayout); DECL_VK(vkDestroyDescriptorSetLayout);
DECL_VK(vkCreatePipelineLayout); DECL_VK(vkDestroyPipelineLayout);
DECL_VK(vkCreateDescriptorPool); DECL_VK(vkDestroyDescriptorPool);
DECL_VK(vkAllocateDescriptorSets); DECL_VK(vkUpdateDescriptorSets);
DECL_VK(vkCreateComputePipelines); DECL_VK(vkDestroyPipeline);
DECL_VK(vkCreateCommandPool); DECL_VK(vkDestroyCommandPool);
DECL_VK(vkAllocateCommandBuffers); DECL_VK(vkFreeCommandBuffers);
DECL_VK(vkResetCommandBuffer); DECL_VK(vkBeginCommandBuffer); DECL_VK(vkEndCommandBuffer);
DECL_VK(vkCmdBindPipeline); DECL_VK(vkCmdBindDescriptorSets); DECL_VK(vkCmdPushConstants);
DECL_VK(vkCmdDispatch); DECL_VK(vkCmdPipelineBarrier);
DECL_VK(vkCreateFence); DECL_VK(vkDestroyFence); DECL_VK(vkResetFences); DECL_VK(vkWaitForFences);
DECL_VK(vkQueueSubmit); DECL_VK(vkQueueWaitIdle);

#define CK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { fprintf(stderr, "VK ERR %d at %s:%d: %s\n", _r, __FILE__, __LINE__, #x); exit(2); } } while (0)

static VkPhysicalDeviceMemoryProperties mp;
static uint32_t find_mem(uint32_t bits, VkMemoryPropertyFlags want) {
   for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
      if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want)
         return i;
   fprintf(stderr, "no mem type\n"); exit(3);
}

struct Buf { VkBuffer b; VkDeviceMemory m; void *map; VkDeviceSize sz; uint32_t mt; };
static struct Buf make_buf(VkDevice dev, VkDeviceSize sz) {
   struct Buf r = { .sz = sz };
   VkBufferCreateInfo bci = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz,
      .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, .sharingMode = VK_SHARING_MODE_EXCLUSIVE
   };
   CK(p_vkCreateBuffer(dev, &bci, NULL, &r.b));
   VkMemoryRequirements mr; p_vkGetBufferMemoryRequirements(dev, r.b, &mr);
   r.mt = find_mem(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
   VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = r.mt };
   CK(p_vkAllocateMemory(dev, &mai, NULL, &r.m));
   CK(p_vkBindBufferMemory(dev, r.b, r.m, 0));
   CK(p_vkMapMemory(dev, r.m, 0, sz, 0, &r.map));
   return r;
}

static void free_buf(VkDevice dev, struct Buf *b) {
   p_vkUnmapMemory(dev, b->m); p_vkDestroyBuffer(dev, b->b, NULL); p_vkFreeMemory(dev, b->m, NULL);
}

static void inv_buf(VkDevice dev, struct Buf *b) {
   if (!(mp.memoryTypes[b->mt].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
      VkMappedMemoryRange mr = { .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, .memory = b->m, .offset = 0, .size = VK_WHOLE_SIZE };
      p_vkInvalidateMappedMemoryRanges(dev, 1, &mr);
   }
}

static void record_comp(VkCommandBuffer cb, VkPipeline pipe, VkPipelineLayout pl,
                        VkDescriptorSet ds, uint32_t seed, uint32_t count,
                        uint32_t iters, uint32_t wg, VkCommandBufferUsageFlags flags) {
   VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = flags };
   CK(p_vkBeginCommandBuffer(cb, &bi));
   uint32_t pc[3] = { seed, count, iters };
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc);
   p_vkCmdDispatch(cb, wg, 1, 1);
   VkMemoryBarrier mb = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
   };
   p_vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                          VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
   CK(p_vkEndCommandBuffer(cb));
}

static int verify_all(const char *tag, const uint32_t *gpu, uint32_t count,
                      uint32_t seed, uint32_t iters, int large) {
   uint32_t bad = 0, fi = 0, fg = 0, fe = 0;
   for (uint32_t i = 0; i < count; i++) {
      uint32_t exp = large
         ? ref_tls_comp(i, seed, iters, 1280u, 0x27d4eb2du, 19u, 53u, 29u)
         : ref_tls_comp(i, seed, iters, 96u, 1u, 13u, 37u, 17u);
      if (gpu[i] != exp) {
         if (!bad) { fi = i; fg = gpu[i]; fe = exp; }
         bad++;
      }
   }
   if (bad)
      printf("FAIL %s: bad=%u/%u first[%u] got=0x%08x exp=0x%08x\n", tag, bad, count, fi, fg, fe);
   else
      printf("PASS %s: ALL %u/%u threads bit-exact\n", tag, count, count);
   return bad ? 1 : 0;
}

int main(int argc, char **argv) {
   const char *so = argc > 1 ? argv[1] : "/data/local/tmp/libvulkan_panfrost_v128_capa2c.so";
   const char *env_sp = getenv("PANVK_TLS_SPARSE");
   const char *env_sh = getenv("PANVK_TLS_SHRINK_MS");
   printf("=== probe_tls_shrink PANVK_TLS_SPARSE=%s PANVK_TLS_SHRINK_MS=%s ===\n",
          env_sp ? env_sp : "(unset)", env_sh ? env_sh : "(unset)");

   void *lib = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!lib) { fprintf(stderr, "dlopen failed: %s\n", dlerror()); return 1; }
   gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vk_icdGetInstanceProcAddr");
   if (!gipa) gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
   p_vkCreateInstance = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
   VkApplicationInfo ai = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1 };
   VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai };
   VkInstance inst; CK(p_vkCreateInstance(&ici, NULL, &inst));
   #define LI(fn) p_##fn = (PFN_##fn)gipa(inst, #fn)
   LI(vkDestroyInstance); LI(vkEnumeratePhysicalDevices);
   LI(vkGetPhysicalDeviceMemoryProperties); LI(vkGetPhysicalDeviceQueueFamilyProperties);
   LI(vkCreateDevice);
   gdpa = (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");

   uint32_t npd = 1; VkPhysicalDevice pd; CK(p_vkEnumeratePhysicalDevices(inst, &npd, &pd));
   p_vkGetPhysicalDeviceMemoryProperties(pd, &mp);
   uint32_t nqf = 0; p_vkGetPhysicalDeviceQueueFamilyProperties(pd, &nqf, NULL);
   VkQueueFamilyProperties qfps[8]; p_vkGetPhysicalDeviceQueueFamilyProperties(pd, &nqf, qfps);
   uint32_t qfam = 0;
   for (uint32_t i = 0; i < nqf; i++)
      if ((qfps[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { qfam = i; break; }

   float prio = 1.0f;
   VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = qfam, .queueCount = 1, .pQueuePriorities = &prio };
   VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci };
   VkDevice dev; CK(p_vkCreateDevice(pd, &dci, NULL, &dev));
   #define LD(fn) p_##fn = (PFN_##fn)gdpa(dev, #fn)
   LD(vkDestroyDevice); LD(vkGetDeviceQueue); LD(vkCreateBuffer); LD(vkDestroyBuffer);
   LD(vkGetBufferMemoryRequirements); LD(vkBindBufferMemory); LD(vkAllocateMemory); LD(vkFreeMemory);
   LD(vkMapMemory); LD(vkUnmapMemory); LD(vkInvalidateMappedMemoryRanges);
   LD(vkCreateShaderModule); LD(vkDestroyShaderModule);
   LD(vkCreateDescriptorSetLayout); LD(vkDestroyDescriptorSetLayout);
   LD(vkCreatePipelineLayout); LD(vkDestroyPipelineLayout);
   LD(vkCreateDescriptorPool); LD(vkDestroyDescriptorPool);
   LD(vkAllocateDescriptorSets); LD(vkUpdateDescriptorSets);
   LD(vkCreateComputePipelines); LD(vkDestroyPipeline);
   LD(vkCreateCommandPool); LD(vkDestroyCommandPool);
   LD(vkAllocateCommandBuffers); LD(vkFreeCommandBuffers);
   LD(vkResetCommandBuffer); LD(vkBeginCommandBuffer); LD(vkEndCommandBuffer);
   LD(vkCmdBindPipeline); LD(vkCmdBindDescriptorSets); LD(vkCmdPushConstants);
   LD(vkCmdDispatch); LD(vkCmdPipelineBarrier);
   LD(vkCreateFence); LD(vkDestroyFence); LD(vkResetFences); LD(vkWaitForFences);
   LD(vkQueueSubmit); LD(vkQueueWaitIdle);
   VkQueue queue; p_vkGetDeviceQueue(dev, qfam, 0, &queue);

   VkDescriptorSetLayoutBinding bind = { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT };
   VkDescriptorSetLayoutCreateInfo dslci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bind };
   VkDescriptorSetLayout dsl; CK(p_vkCreateDescriptorSetLayout(dev, &dslci, NULL, &dsl));
   VkPushConstantRange pcr = { .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT, .offset = 0, .size = 12 };
   VkPipelineLayoutCreateInfo plci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr };
   VkPipelineLayout pl; CK(p_vkCreatePipelineLayout(dev, &plci, NULL, &pl));

   VkShaderModuleCreateInfo sm_s_ci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spv_tls_small_size, .pCode = spv_tls_small };
   VkShaderModuleCreateInfo sm_l_ci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spv_tls_large_size, .pCode = spv_tls_large };
   VkShaderModule sm_s, sm_l; CK(p_vkCreateShaderModule(dev, &sm_s_ci, NULL, &sm_s)); CK(p_vkCreateShaderModule(dev, &sm_l_ci, NULL, &sm_l));
   VkComputePipelineCreateInfo cp_s_ci = { .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm_s, .pName = "main" }, .layout = pl };
   VkComputePipelineCreateInfo cp_l_ci = { .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm_l, .pName = "main" }, .layout = pl };
   VkPipeline pipe_s, pipe_l; CK(p_vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_s_ci, NULL, &pipe_s));
   CK(p_vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_l_ci, NULL, &pipe_l));

   /* Full 4096x64 = 262,144 threads! */
   const uint32_t WG = 4096u, COUNT = WG * 64u, ITERS = 8u;
   VkDeviceSize bsz = (VkDeviceSize)COUNT * 4u;
   struct Buf b_l = make_buf(dev, bsz), b_s = make_buf(dev, bsz);

   VkDescriptorPoolSize dps = { .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 2 };
   VkDescriptorPoolCreateInfo dpci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 2, .poolSizeCount = 1, .pPoolSizes = &dps };
   VkDescriptorPool dp; CK(p_vkCreateDescriptorPool(dev, &dpci, NULL, &dp));
   VkDescriptorSetLayout dsls[2] = { dsl, dsl }; VkDescriptorSet ds[2];
   VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 2, .pSetLayouts = dsls };
   CK(p_vkAllocateDescriptorSets(dev, &dsai, ds));
   struct Buf *bp[2] = { &b_l, &b_s };
   for (int i = 0; i < 2; i++) {
      VkDescriptorBufferInfo dbi = { .buffer = bp[i]->b, .offset = 0, .range = bsz };
      VkWriteDescriptorSet w = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds[i], .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi };
      p_vkUpdateDescriptorSets(dev, 1, &w, 0, NULL);
   }

   VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .queueFamilyIndex = qfam, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT };
   VkCommandPool pool; CK(p_vkCreateCommandPool(dev, &cpci, NULL, &pool));
   VkCommandBuffer cbs[2];
   VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 2 };
   CK(p_vkAllocateCommandBuffers(dev, &cbai, cbs));
   VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
   VkFence fence; CK(p_vkCreateFence(dev, &fci, NULL, &fence));

   int fails = 0;
   long vm0 = 0, rss0 = 0, maps0 = 0, vm1 = 0, rss1 = 0, maps1 = 0;

   for (int cyc = 0; cyc < 5; cyc++) {
      uint32_t seed_l = 0xa0000000u + (uint32_t)cyc * 0x111u;
      uint32_t seed_s = 0xb0000000u + (uint32_t)cyc * 0x222u;
      memset(b_l.map, 0, bsz); memset(b_s.map, 0, bsz);

      /* 1. Grow device TLS to 8192 B/thread; keep cbs[0] alive (reusable). */
      record_comp(cbs[0], pipe_l, pl, ds[0], seed_l, COUNT, ITERS, WG, 0);
      CK(p_vkResetFences(dev, 1, &fence));
      VkSubmitInfo si1 = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cbs[0] };
      CK(p_vkQueueSubmit(queue, 1, &si1, fence));
      CK(p_vkWaitForFences(dev, 1, &fence, VK_TRUE, 30000000000ull));

      /* 2. Sleep past PANVK_TLS_SHRINK_MS=300 so next tls_small triggers shrink! */
      usleep(500000);

      /* 3. Record cbs[1] (tls_small -> 512 B/thread) while cbs[0] STILL holds ref to old 8192 B BO! */
      record_comp(cbs[1], pipe_s, pl, ds[1], seed_s, COUNT, ITERS, WG, 0);

      /* 4. Submit BOTH cbs[0] (old 8192 B alias) and cbs[1] (new 512 B alias) in ONE submit! */
      memset(b_l.map, 0, bsz); memset(b_s.map, 0, bsz);
      CK(p_vkResetFences(dev, 1, &fence));
      VkSubmitInfo si2 = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 2, .pCommandBuffers = cbs };
      CK(p_vkQueueSubmit(queue, 1, &si2, fence));
      CK(p_vkWaitForFences(dev, 1, &fence, VK_TRUE, 30000000000ull));
      inv_buf(dev, &b_l); inv_buf(dev, &b_s);

      char tl[64], ts[64];
      snprintf(tl, sizeof(tl), "cyc%d.large_kept_alive", cyc);
      snprintf(ts, sizeof(ts), "cyc%d.small_after_shrink", cyc);
      fails += verify_all(tl, b_l.map, COUNT, seed_l, ITERS, 1);
      fails += verify_all(ts, b_s.map, COUNT, seed_s, ITERS, 0);

      /* 5. Reset cbs[0] -> drops last ref on old 8192 B alias BO (munmap before put)! */
      CK(p_vkResetCommandBuffer(cbs[0], 0));

      /* 6. Re-submit cbs[1] alone to confirm new 512 B BO survived old BO teardown! */
      memset(b_s.map, 0, bsz);
      CK(p_vkResetFences(dev, 1, &fence));
      VkSubmitInfo si3 = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cbs[1] };
      CK(p_vkQueueSubmit(queue, 1, &si3, fence));
      CK(p_vkWaitForFences(dev, 1, &fence, VK_TRUE, 30000000000ull));
      inv_buf(dev, &b_s);
      snprintf(ts, sizeof(ts), "cyc%d.small_after_old_freed", cyc);
      fails += verify_all(ts, b_s.map, COUNT, seed_s, ITERS, 0);
      CK(p_vkResetCommandBuffer(cbs[1], 0));

      long vm, rss, maps;
      read_mem_stats(&vm, &rss, &maps);
      if (cyc == 0) { vm0 = vm; rss0 = rss; maps0 = maps; }
      vm1 = vm; rss1 = rss; maps1 = maps;
      printf("MEM cyc=%d: VmSize=%ld KiB VmRSS=%ld KiB mali_maps=%ld\n", cyc, vm, rss, maps);
   }

   printf("MEM_DELTA (cyc4 - cyc0): VmSize=%+ld KiB VmRSS=%+ld KiB mali_maps=%+ld\n",
          vm1 - vm0, rss1 - rss0, maps1 - maps0);

   CK(p_vkQueueWaitIdle(queue));
   p_vkDestroyFence(dev, fence, NULL);
   p_vkDestroyCommandPool(dev, pool, NULL);
   p_vkDestroyDescriptorPool(dev, dp, NULL);
   free_buf(dev, &b_l); free_buf(dev, &b_s);
   p_vkDestroyPipeline(dev, pipe_s, NULL); p_vkDestroyPipeline(dev, pipe_l, NULL);
   p_vkDestroyShaderModule(dev, sm_s, NULL); p_vkDestroyShaderModule(dev, sm_l, NULL);
   p_vkDestroyPipelineLayout(dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(dev, dsl, NULL);
   p_vkDestroyDevice(dev, NULL);
   p_vkDestroyInstance(inst, NULL);
   printf("SUMMARY probe_tls_shrink: fails=%d\n", fails);
   return fails ? 1 : 0;
}

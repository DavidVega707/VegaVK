#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#include "mali_kbase_ioctl.h"
#include "tls_sparse_build/probe_shaders.h"

/* ---------- kbase gpuprops query ---------- */
static void dump_kbase_props(void) {
   int fd = open("/dev/mali0", O_RDWR | O_CLOEXEC);
   if (fd < 0) {
      printf("KBASE: open(/dev/mali0) failed: %s\n", strerror(errno));
      return;
   }
   struct kbase_ioctl_version_check vc = {.major = 1, .minor = 30};
   ioctl(fd, KBASE_IOCTL_VERSION_CHECK_CSF, &vc);
   struct kbase_ioctl_set_flags sf = {.create_flags = 0};
   ioctl(fd, KBASE_IOCTL_SET_FLAGS, &sf);

   struct kbase_ioctl_get_gpuprops req = {0};
   int sz = ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &req);
   if (sz <= 0) {
      printf("KBASE: GET_GPUPROPS size failed: ret=%d err=%s\n", sz, strerror(errno));
      close(fd);
      return;
   }
   uint8_t *buf = calloc(1, (size_t)sz);
   req.buffer = (uintptr_t)buf;
   req.size = (uint32_t)sz;
   if (ioctl(fd, KBASE_IOCTL_GET_GPUPROPS, &req) < 0) {
      printf("KBASE: GET_GPUPROPS read failed: %s\n", strerror(errno));
      free(buf);
      close(fd);
      return;
   }

   uint64_t shader_present = 0, max_threads = 0, tls_alloc = 0, raw_tls_alloc = 0;
   size_t off = 0;
   while (off + 4 <= (size_t)sz) {
      uint32_t tag = 0;
      memcpy(&tag, buf + off, 4);
      off += 4;
      uint32_t key = tag >> 2;
      uint32_t bsz = 1u << (tag & 3u);
      if (off + bsz > (size_t)sz) break;
      uint64_t val = 0;
      memcpy(&val, buf + off, bsz);
      off += bsz;
      if (key == 25) shader_present = val;       /* RAW_SHADER_PRESENT */
      else if (key == 18) max_threads = val;     /* MAX_THREADS */
      else if (key == 84) tls_alloc = val;       /* KBASE_GPUPROP_TLS_ALLOC */
      else if (key == 83) raw_tls_alloc = val;   /* RAW_THREAD_TLS_ALLOC */
   }
   unsigned pop = (unsigned)__builtin_popcountll(shader_present);
   unsigned last = shader_present ? (unsigned)(64 - __builtin_clzll(shader_present)) : 0;
   printf("KBASE_PROPS: page_size=%ld shader_present=0x%" PRIx64
          " popcount=%u last_bit=%u max_threads_per_core=%" PRIu64
          " KBASE_GPUPROP_TLS_ALLOC(84)=%" PRIu64
          " RAW_THREAD_TLS_ALLOC(83)=%" PRIu64 "\n",
          sysconf(_SC_PAGESIZE), shader_present, pop, last,
          max_threads, tls_alloc, raw_tls_alloc);
   free(buf);
   close(fd);
}

/* ---------- CPU reference ---------- */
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

static uint32_t ref_tls_wls(uint32_t gid, uint32_t seed, uint32_t iters) {
   uint32_t wg = gid / 64u;
   uint32_t lid = gid % 64u;
   uint32_t smem[2048];
   for (uint32_t i = 0; i < 2048u; i++)
      smem[i] = h32(seed ^ (wg * 2053u + i));
   const uint32_t N = 96u;
   uint32_t arr[96];
   uint32_t s = h32(gid ^ seed ^ 0x55aa55aau);
   for (uint32_t i = 0; i < N; i++) {
      s = h32(s ^ (i * 0x9e3779b9u));
      arr[i] = s ^ smem[(i * 17u + lid) & 2047u];
   }
   uint32_t acc = 0;
   for (uint32_t k = 0; k < iters; k++) {
      uint32_t idx0 = h32(s + k * 13u) % N;
      uint32_t idx1 = h32(s ^ (k * 37u + 17u)) % N;
      uint32_t sidx = h32(s + k * 7u + lid) & 2047u;
      uint32_t v = arr[idx0] ^ smem[sidx] ^ k;
      arr[idx1] = v;
      acc = h32(acc ^ v);
      s = v;
   }
   return acc ^ arr[(s ^ seed) % N] ^ smem[(lid * 31u) & 2047u];
}

static uint32_t ref_tls_gfx_vs(uint32_t vid, uint32_t seed) {
   const uint32_t N = 96u;
   uint32_t arr[96];
   uint32_t s = h32(vid ^ seed ^ 0x13579bdfu);
   for (uint32_t i = 0; i < N; i++) {
      s = h32(s ^ (i * 0x9e3779b9u));
      arr[i] = s;
   }
   uint32_t acc = 0;
   for (uint32_t k = 0; k < 8u; k++) {
      uint32_t idx = h32(s + k * 11u) % N;
      uint32_t v = arr[idx] + k;
      arr[(idx + 7u) % N] = v;
      acc = h32(acc ^ v);
      s = v;
   }
   return acc ^ arr[vid % N];
}

static uint32_t ref_tls_gfx_px(uint32_t pid, uint32_t seed, uint32_t v_tag) {
   const uint32_t N = 96u;
   uint32_t arr[96];
   uint32_t s = h32(pid ^ seed ^ 0x2468ace0u);
   for (uint32_t i = 0; i < N; i++) {
      s = h32(s ^ (i * 0x9e3779b9u));
      arr[i] = s;
   }
   uint32_t acc = 0;
   for (uint32_t k = 0; k < 8u; k++) {
      uint32_t idx0 = h32(s + k * 13u) % N;
      uint32_t idx1 = h32(s ^ (k * 37u + 17u)) % N;
      uint32_t v = arr[idx0] ^ (arr[idx1] + k);
      arr[idx1] = v;
      acc = h32(acc ^ v);
      s = v;
   }
   return acc ^ arr[(s ^ seed) % N] ^ (v_tag & 0xffffu);
}

/* ---------- Vulkan loader ---------- */
#define LOAD_I(fn) PFN_##fn p_##fn = (PFN_##fn)gipa(inst, #fn)
#define LOAD_D(fn) PFN_##fn p_##fn = (PFN_##fn)gdpa(dev, #fn)

static PFN_vkGetInstanceProcAddr gipa;
static PFN_vkGetDeviceProcAddr gdpa;
static VkInstance inst;
static VkPhysicalDevice pdev;
static VkPhysicalDeviceMemoryProperties mem_props;
static VkDevice dev;
static VkQueue queue;
static uint32_t qfam;

#define DECL_VK(fn) static PFN_##fn p_##fn
DECL_VK(vkCreateInstance);
DECL_VK(vkDestroyInstance);
DECL_VK(vkEnumeratePhysicalDevices);
DECL_VK(vkGetPhysicalDeviceProperties);
DECL_VK(vkGetPhysicalDeviceMemoryProperties);
DECL_VK(vkGetPhysicalDeviceQueueFamilyProperties);
DECL_VK(vkCreateDevice);
DECL_VK(vkDestroyDevice);
DECL_VK(vkGetDeviceQueue);
DECL_VK(vkCreateBuffer);
DECL_VK(vkDestroyBuffer);
DECL_VK(vkGetBufferMemoryRequirements);
DECL_VK(vkBindBufferMemory);
DECL_VK(vkCreateImage);
DECL_VK(vkDestroyImage);
DECL_VK(vkGetImageMemoryRequirements);
DECL_VK(vkBindImageMemory);
DECL_VK(vkCreateImageView);
DECL_VK(vkDestroyImageView);
DECL_VK(vkAllocateMemory);
DECL_VK(vkFreeMemory);
DECL_VK(vkMapMemory);
DECL_VK(vkUnmapMemory);
DECL_VK(vkInvalidateMappedMemoryRanges);
DECL_VK(vkCreateShaderModule);
DECL_VK(vkDestroyShaderModule);
DECL_VK(vkCreateDescriptorSetLayout);
DECL_VK(vkDestroyDescriptorSetLayout);
DECL_VK(vkCreatePipelineLayout);
DECL_VK(vkDestroyPipelineLayout);
DECL_VK(vkCreateDescriptorPool);
DECL_VK(vkDestroyDescriptorPool);
DECL_VK(vkAllocateDescriptorSets);
DECL_VK(vkUpdateDescriptorSets);
DECL_VK(vkCreateComputePipelines);
DECL_VK(vkCreateGraphicsPipelines);
DECL_VK(vkDestroyPipeline);
DECL_VK(vkCreateRenderPass);
DECL_VK(vkDestroyRenderPass);
DECL_VK(vkCreateFramebuffer);
DECL_VK(vkDestroyFramebuffer);
DECL_VK(vkCreateCommandPool);
DECL_VK(vkDestroyCommandPool);
DECL_VK(vkAllocateCommandBuffers);
DECL_VK(vkResetCommandBuffer);
DECL_VK(vkBeginCommandBuffer);
DECL_VK(vkEndCommandBuffer);
DECL_VK(vkCmdBindPipeline);
DECL_VK(vkCmdBindDescriptorSets);
DECL_VK(vkCmdPushConstants);
DECL_VK(vkCmdDispatch);
DECL_VK(vkCmdPipelineBarrier);
DECL_VK(vkCmdCopyBuffer);
DECL_VK(vkCmdCopyImageToBuffer);
DECL_VK(vkCmdBeginRenderPass);
DECL_VK(vkCmdEndRenderPass);
DECL_VK(vkCmdDraw);
DECL_VK(vkCmdExecuteCommands);
DECL_VK(vkCreateFence);
DECL_VK(vkDestroyFence);
DECL_VK(vkResetFences);
DECL_VK(vkWaitForFences);
DECL_VK(vkQueueSubmit);
DECL_VK(vkQueueWaitIdle);

#define CK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { fprintf(stderr, "VK ERR %d at %s:%d: %s\n", _r, __FILE__, __LINE__, #x); exit(2); } } while (0)

static int init_vk(const char *so_path) {
   void *lib = dlopen(so_path, RTLD_NOW | RTLD_LOCAL);
   if (!lib) { fprintf(stderr, "dlopen(%s) failed: %s\n", so_path, dlerror()); return -1; }
   gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vk_icdGetInstanceProcAddr");
   if (!gipa) gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
   if (!gipa) { fprintf(stderr, "no gipa\n"); return -1; }
   p_vkCreateInstance = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
   VkApplicationInfo ai = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1 };
   VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai };
   CK(p_vkCreateInstance(&ici, NULL, &inst));
   #define LI(fn) p_##fn = (PFN_##fn)gipa(inst, #fn)
   LI(vkDestroyInstance); LI(vkEnumeratePhysicalDevices); LI(vkGetPhysicalDeviceProperties);
   LI(vkGetPhysicalDeviceMemoryProperties); LI(vkGetPhysicalDeviceQueueFamilyProperties);
   LI(vkCreateDevice);
   gdpa = (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");

   uint32_t npd = 1;
   CK(p_vkEnumeratePhysicalDevices(inst, &npd, &pdev));
   VkPhysicalDeviceProperties props;
   p_vkGetPhysicalDeviceProperties(pdev, &props);
   printf("DEVICE: %s api=%u.%u.%u driver=0x%x\n", props.deviceName,
          VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion),
          VK_API_VERSION_PATCH(props.apiVersion), props.driverVersion);
   p_vkGetPhysicalDeviceMemoryProperties(pdev, &mem_props);
   uint32_t nqf = 0;
   p_vkGetPhysicalDeviceQueueFamilyProperties(pdev, &nqf, NULL);
   VkQueueFamilyProperties qfps[8];
   p_vkGetPhysicalDeviceQueueFamilyProperties(pdev, &nqf, qfps);
   qfam = 0;
   for (uint32_t i = 0; i < nqf; i++) {
      if ((qfps[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { qfam = i; break; }
   }
   return 0;
}

static void open_dev(void) {
   float prio = 1.0f;
   VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = qfam, .queueCount = 1, .pQueuePriorities = &prio };
   VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci };
   CK(p_vkCreateDevice(pdev, &dci, NULL, &dev));
   #define LD(fn) p_##fn = (PFN_##fn)gdpa(dev, #fn)
   LD(vkDestroyDevice); LD(vkGetDeviceQueue); LD(vkCreateBuffer); LD(vkDestroyBuffer);
   LD(vkGetBufferMemoryRequirements); LD(vkBindBufferMemory); LD(vkCreateImage); LD(vkDestroyImage);
   LD(vkGetImageMemoryRequirements); LD(vkBindImageMemory); LD(vkCreateImageView); LD(vkDestroyImageView);
   LD(vkAllocateMemory); LD(vkFreeMemory); LD(vkMapMemory); LD(vkUnmapMemory); LD(vkInvalidateMappedMemoryRanges);
   LD(vkCreateShaderModule); LD(vkDestroyShaderModule); LD(vkCreateDescriptorSetLayout); LD(vkDestroyDescriptorSetLayout);
   LD(vkCreatePipelineLayout); LD(vkDestroyPipelineLayout); LD(vkCreateDescriptorPool); LD(vkDestroyDescriptorPool);
   LD(vkAllocateDescriptorSets); LD(vkUpdateDescriptorSets); LD(vkCreateComputePipelines); LD(vkCreateGraphicsPipelines);
   LD(vkDestroyPipeline); LD(vkCreateRenderPass); LD(vkDestroyRenderPass); LD(vkCreateFramebuffer); LD(vkDestroyFramebuffer);
   LD(vkCreateCommandPool); LD(vkDestroyCommandPool); LD(vkAllocateCommandBuffers); LD(vkResetCommandBuffer);
   LD(vkBeginCommandBuffer); LD(vkEndCommandBuffer); LD(vkCmdBindPipeline); LD(vkCmdBindDescriptorSets);
   LD(vkCmdPushConstants); LD(vkCmdDispatch); LD(vkCmdPipelineBarrier); LD(vkCmdCopyBuffer);
   LD(vkCmdCopyImageToBuffer); LD(vkCmdBeginRenderPass); LD(vkCmdEndRenderPass); LD(vkCmdDraw);
   LD(vkCmdExecuteCommands); LD(vkCreateFence); LD(vkDestroyFence); LD(vkResetFences); LD(vkWaitForFences);
   LD(vkQueueSubmit); LD(vkQueueWaitIdle);
   p_vkGetDeviceQueue(dev, qfam, 0, &queue);
}

static uint32_t find_mem(uint32_t bits, VkMemoryPropertyFlags want) {
   for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++)
      if ((bits & (1u << i)) && (mem_props.memoryTypes[i].propertyFlags & want) == want)
         return i;
   fprintf(stderr, "no mem type for bits=0x%x want=0x%x\n", bits, want);
   exit(3);
}

struct Buf { VkBuffer b; VkDeviceMemory m; void *map; VkDeviceSize sz; uint32_t mt; };
static struct Buf make_buf(VkDeviceSize sz, VkBufferUsageFlags u, VkMemoryPropertyFlags mp) {
   struct Buf r = { .sz = sz };
   VkBufferCreateInfo bci = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz, .usage = u, .sharingMode = VK_SHARING_MODE_EXCLUSIVE };
   CK(p_vkCreateBuffer(dev, &bci, NULL, &r.b));
   VkMemoryRequirements mr; p_vkGetBufferMemoryRequirements(dev, r.b, &mr);
   r.mt = find_mem(mr.memoryTypeBits, mp);
   VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = r.mt };
   CK(p_vkAllocateMemory(dev, &mai, NULL, &r.m));
   CK(p_vkBindBufferMemory(dev, r.b, r.m, 0));
   CK(p_vkMapMemory(dev, r.m, 0, sz, 0, &r.map));
   return r;
}
static void free_buf(struct Buf *b) {
   p_vkUnmapMemory(dev, b->m); p_vkDestroyBuffer(dev, b->b, NULL); p_vkFreeMemory(dev, b->m, NULL);
}
static void inv_buf(struct Buf *b) {
   if (!(mem_props.memoryTypes[b->mt].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
      VkMappedMemoryRange mr = { .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, .memory = b->m, .offset = 0, .size = VK_WHOLE_SIZE };
      p_vkInvalidateMappedMemoryRanges(dev, 1, &mr);
   }
}

static VkShaderModule make_sm(const uint32_t *code, size_t sz) {
   VkShaderModuleCreateInfo sci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sz, .pCode = code };
   VkShaderModule sm; CK(p_vkCreateShaderModule(dev, &sci, NULL, &sm)); return sm;
}

static void mem_barrier(VkCommandBuffer cb) {
   VkMemoryBarrier mb = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_HOST_READ_BIT,
   };
   p_vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
}

static int check_comp(const char *tag, const uint32_t *gpu, uint32_t count,
                      uint32_t seed, uint32_t iters, int mode) {
   uint32_t bad = 0, first_i = 0, first_g = 0, first_e = 0;
   /* Check ALL threads bit-exact (no sampling shortcut) */
   for (uint32_t i = 0; i < count; i++) {
      uint32_t exp = 0;
      if (mode == 0) exp = ref_tls_comp(i, seed, iters, 96u, 1u, 13u, 37u, 17u);
      else if (mode == 1) exp = ref_tls_comp(i, seed, iters, 1280u, 0x27d4eb2du, 19u, 53u, 29u);
      else exp = ref_tls_wls(i, seed, iters);
      if (gpu[i] != exp) {
         if (!bad) { first_i = i; first_g = gpu[i]; first_e = exp; }
         bad++;
      }
   }
   if (bad)
      printf("FAIL %s: bad=%u first[%u] got=0x%08x exp=0x%08x\n", tag, bad, first_i, first_g, first_e);
   else
      printf("PASS %s: count=%u (bit-exact)\n", tag, count);
   return bad ? 1 : 0;
}

static int check_gfx(const char *tag, const uint32_t *gpu, uint32_t w, uint32_t h, uint32_t seed) {
   uint32_t v_tag = ref_tls_gfx_vs(0u, seed);
   uint32_t bad = 0, first_i = 0, first_g = 0, first_e = 0;
   for (uint32_t i = 0; i < w * h; i++) {
      uint32_t exp = ref_tls_gfx_px(i, seed, v_tag);
      if (gpu[i] != exp) {
         if (!bad) { first_i = i; first_g = gpu[i]; first_e = exp; }
         bad++;
      }
   }
   if (bad)
      printf("FAIL %s: bad=%u/%u first[%u] got=0x%08x exp=0x%08x\n", tag, bad, w*h, first_i, first_g, first_e);
   else
      printf("PASS %s: %ux%u (bit-exact)\n", tag, w, h);
   return bad ? 1 : 0;
}

struct CompPipe { VkPipeline p; VkShaderModule sm; };

static struct CompPipe make_comp(VkPipelineLayout pl, const uint32_t *code, size_t sz) {
   struct CompPipe cp = { .sm = make_sm(code, sz) };
   VkComputePipelineCreateInfo pci = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = cp.sm, .pName = "main" },
      .layout = pl,
   };
   CK(p_vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &pci, NULL, &cp.p));
   return cp;
}

static void submit_wait(VkCommandBuffer cb, VkFence f) {
   CK(p_vkResetFences(dev, 1, &f));
   VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb };
   CK(p_vkQueueSubmit(queue, 1, &si, f));
   CK(p_vkWaitForFences(dev, 1, &f, VK_TRUE, 30000000000ull));
}

int main(int argc, char **argv) {
   const char *so = argc > 1 ? argv[1] : "/data/local/tmp/libvulkan_panfrost_v128_capa2c.so";
   const char *env_sp = getenv("PANVK_TLS_SPARSE");
   printf("=== probe_tls_sparse PANVK_TLS_SPARSE=%s so=%s ===\n", env_sp ? env_sp : "(unset)", so);
   dump_kbase_props();
   if (init_vk(so)) return 1;

   const uint32_t WG = 4096u;
   const uint32_t COUNT = WG * 64u; /* 262,144 threads saturating all 7 cores */
   const uint32_t GW = 256u, GH = 256u;
   const uint32_t ITERS_S = 16u, ITERS_L = 16u;
   int fails = 0;

   /* ---- Shared setup helper (Phase 1 & 3 on dev #1, Phase 2 on fresh dev #2) ---- */
   for (int pass = 0; pass < 2; pass++) {
      open_dev();
      VkDescriptorSetLayoutBinding bind = { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT };
      VkDescriptorSetLayoutCreateInfo dslci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bind };
      VkDescriptorSetLayout dsl; CK(p_vkCreateDescriptorSetLayout(dev, &dslci, NULL, &dsl));
      VkPushConstantRange pcr = { .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT, .offset = 0, .size = 12 };
      VkPipelineLayoutCreateInfo plci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr };
      VkPipelineLayout cpl; CK(p_vkCreatePipelineLayout(dev, &plci, NULL, &cpl));

      struct CompPipe cp_small = make_comp(cpl, spv_tls_small, spv_tls_small_size);
      struct CompPipe cp_large = make_comp(cpl, spv_tls_large, spv_tls_large_size);
      struct CompPipe cp_wls   = make_comp(cpl, spv_tls_wls,   spv_tls_wls_size);

      VkMemoryPropertyFlags host_mp = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
      VkBufferUsageFlags bu = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
      VkDeviceSize bsz = (VkDeviceSize)COUNT * 4u;
      struct Buf b_l1 = make_buf(bsz, bu, host_mp);
      struct Buf b_s1 = make_buf(bsz, bu, host_mp);
      struct Buf b_cp = make_buf(bsz, bu, host_mp);
      struct Buf b_s2 = make_buf(bsz, bu, host_mp);
      struct Buf b_l2 = make_buf(bsz, bu, host_mp);
      struct Buf b_wls = make_buf(bsz, bu, host_mp);
      struct Buf b_gfx = make_buf((VkDeviceSize)GW * GH * 4u, bu, host_mp);

      VkDescriptorPoolSize dps = { .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 8 };
      VkDescriptorPoolCreateInfo dpci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 8, .poolSizeCount = 1, .pPoolSizes = &dps };
      VkDescriptorPool dp; CK(p_vkCreateDescriptorPool(dev, &dpci, NULL, &dp));
      VkDescriptorSetLayout dsls[6] = { dsl, dsl, dsl, dsl, dsl, dsl };
      VkDescriptorSet ds[6];
      VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 6, .pSetLayouts = dsls };
      CK(p_vkAllocateDescriptorSets(dev, &dsai, ds));
      struct Buf *bptrs[6] = { &b_l1, &b_s1, &b_s2, &b_l2, &b_wls, &b_cp };
      for (int i = 0; i < 6; i++) {
         VkDescriptorBufferInfo dbi = { .buffer = bptrs[i]->b, .offset = 0, .range = bsz };
         VkWriteDescriptorSet w = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds[i], .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi };
         p_vkUpdateDescriptorSets(dev, 1, &w, 0, NULL);
      }

      /* Graphics pipeline for Phase 1 */
      VkAttachmentDescription att = {
         .format = VK_FORMAT_R32_UINT, .samples = VK_SAMPLE_COUNT_1_BIT,
         .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
         .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
      };
      VkAttachmentReference aref = { .attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
      VkSubpassDescription sp = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &aref };
      VkRenderPassCreateInfo rpci = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &att, .subpassCount = 1, .pSubpasses = &sp };
      VkRenderPass rp; CK(p_vkCreateRenderPass(dev, &rpci, NULL, &rp));

      VkImageCreateInfo ici = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
         .format = VK_FORMAT_R32_UINT, .extent = { GW, GH, 1 }, .mipLevels = 1, .arrayLayers = 1,
         .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      };
      VkImage img; CK(p_vkCreateImage(dev, &ici, NULL, &img));
      VkMemoryRequirements imr; p_vkGetImageMemoryRequirements(dev, img, &imr);
      VkMemoryAllocateInfo imai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = imr.size, .memoryTypeIndex = find_mem(imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
      VkDeviceMemory imem; CK(p_vkAllocateMemory(dev, &imai, NULL, &imem));
      CK(p_vkBindImageMemory(dev, img, imem, 0));
      VkImageViewCreateInfo ivci = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = VK_FORMAT_R32_UINT, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
      VkImageView iv; CK(p_vkCreateImageView(dev, &ivci, NULL, &iv));
      VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = GW, .height = GH, .layers = 1 };
      VkFramebuffer fb; CK(p_vkCreateFramebuffer(dev, &fbci, NULL, &fb));

      VkPushConstantRange gpcr = { .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, .offset = 0, .size = 12 };
      VkPipelineLayoutCreateInfo gplci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &gpcr };
      VkPipelineLayout gpl; CK(p_vkCreatePipelineLayout(dev, &gplci, NULL, &gpl));
      VkShaderModule gvs = make_sm(spv_tls_gfx_vs, spv_tls_gfx_vs_size);
      VkShaderModule gfs = make_sm(spv_tls_gfx_fs, spv_tls_gfx_fs_size);
      VkPipelineShaderStageCreateInfo stages[2] = {
         { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = gvs, .pName = "main" },
         { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = gfs, .pName = "main" },
      };
      VkPipelineVertexInputStateCreateInfo vi = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
      VkPipelineInputAssemblyStateCreateInfo ia = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
      VkViewport vp = { 0, 0, (float)GW, (float)GH, 0, 1 };
      VkRect2D sc = { {0, 0}, {GW, GH} };
      VkPipelineViewportStateCreateInfo vps = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc };
      VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1.0f };
      VkPipelineMultisampleStateCreateInfo ms = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT };
      VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
      VkPipelineColorBlendStateCreateInfo cb_s = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba };
      VkGraphicsPipelineCreateInfo gpci = {
         .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = stages,
         .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps,
         .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb_s,
         .layout = gpl, .renderPass = rp, .subpass = 0,
      };
      VkPipeline gpipe; CK(p_vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpci, NULL, &gpipe));

      VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .queueFamilyIndex = qfam, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT };
      VkCommandPool pool; CK(p_vkCreateCommandPool(dev, &cpci, NULL, &pool));
      VkCommandBuffer cb, sec;
      VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1 };
      CK(p_vkAllocateCommandBuffers(dev, &cbai, &cb));
      cbai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
      CK(p_vkAllocateCommandBuffers(dev, &cbai, &sec));
      VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
      VkFence fence; CK(p_vkCreateFence(dev, &fci, NULL, &fence));

      if (pass == 0) {
         printf("--- Phase 1: mixed stride in 1 cmdbuf (tls_large -> tls_small -> tls_gfx -> copy -> tls_small -> tls_large) ---\n");
         memset(b_l1.map, 0, bsz); memset(b_s1.map, 0, bsz); memset(b_cp.map, 0, bsz);
         memset(b_s2.map, 0, bsz); memset(b_l2.map, 0, bsz); memset(b_gfx.map, 0, (size_t)GW*GH*4);

         VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
         CK(p_vkBeginCommandBuffer(cb, &bi));
         uint32_t pc_l1[3] = { 0x11111111u, COUNT, ITERS_L };
         uint32_t pc_s1[3] = { 0x22222222u, COUNT, ITERS_S };
         uint32_t pc_g[3]  = { 0x33333333u, GW, GH };
         uint32_t pc_s2[3] = { 0x44444444u, COUNT, ITERS_S };
         uint32_t pc_l2[3] = { 0x55555555u, COUNT, ITERS_L };

         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_large.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[0], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_l1);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);

         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_small.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[1], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_s1);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);

         VkClearValue cv = { .color = { .uint32 = { 0xdeadbeefu, 0, 0, 0 } } };
         VkRenderPassBeginInfo rbi = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = { {0, 0}, {GW, GH} }, .clearValueCount = 1, .pClearValues = &cv };
         p_vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gpipe);
         p_vkCmdPushConstants(cb, gpl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 12, pc_g);
         p_vkCmdDraw(cb, 3, 1, 0, 0);
         p_vkCmdEndRenderPass(cb);
         mem_barrier(cb);
         VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { GW, GH, 1 } };
         p_vkCmdCopyImageToBuffer(cb, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b_gfx.b, 1, &bic);

         VkBufferCopy bcp = { 0, 0, bsz };
         p_vkCmdCopyBuffer(cb, b_s1.b, b_cp.b, 1, &bcp);
         mem_barrier(cb);

         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_small.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[2], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_s2);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);

         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_large.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[3], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_l2);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);
         CK(p_vkEndCommandBuffer(cb));

         submit_wait(cb, fence);
         inv_buf(&b_l1); inv_buf(&b_s1); inv_buf(&b_cp); inv_buf(&b_s2); inv_buf(&b_l2); inv_buf(&b_gfx);
         fails += check_comp("P1.tls_large_1", b_l1.map, COUNT, pc_l1[0], pc_l1[2], 1);
         fails += check_comp("P1.tls_small_1", b_s1.map, COUNT, pc_s1[0], pc_s1[2], 0);
         fails += check_gfx("P1.tls_gfx", b_gfx.map, GW, GH, pc_g[0]);
         fails += check_comp("P1.copy_meta", b_cp.map, COUNT, pc_s1[0], pc_s1[2], 0);
         fails += check_comp("P1.tls_small_2", b_s2.map, COUNT, pc_s2[0], pc_s2[2], 0);
         fails += check_comp("P1.tls_large_2", b_l2.map, COUNT, pc_l2[0], pc_l2[2], 1);

         printf("--- Phase 3: TLS + WLS coexistence (after tls_large grew device TLS BO) ---\n");
         memset(b_wls.map, 0, bsz); memset(b_s1.map, 0, bsz);
         CK(p_vkResetCommandBuffer(cb, 0));
         CK(p_vkBeginCommandBuffer(cb, &bi));
         uint32_t pc_w[3] = { 0x66666666u, COUNT, ITERS_S };
         uint32_t pc_sw[3] = { 0x77777777u, COUNT, ITERS_S };
         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_wls.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[4], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_w);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);
         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_small.p);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[1], 0, NULL);
         p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_sw);
         p_vkCmdDispatch(cb, WG, 1, 1);
         mem_barrier(cb);
         CK(p_vkEndCommandBuffer(cb));
         submit_wait(cb, fence);
         inv_buf(&b_wls); inv_buf(&b_s1);
         fails += check_comp("P3.tls_wls", b_wls.map, COUNT, pc_w[0], pc_w[2], 2);
         fails += check_comp("P3.tls_small_after_wls", b_s1.map, COUNT, pc_sw[0], pc_sw[2], 0);
      } else {
         printf("--- Phase 2: sec_small recorded BEFORE tls_large grows device TLS BO (20 iters) ---\n");
         /* Record and END sec_small first while dev->thread_stacks is empty -> gets 512 B BO */
         uint32_t pc_sec[3] = { 0x88888888u, COUNT, ITERS_S };
         VkCommandBufferInheritanceInfo inh = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
         VkCommandBufferBeginInfo sbi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT, .pInheritanceInfo = &inh };
         CK(p_vkBeginCommandBuffer(sec, &sbi));
         p_vkCmdBindPipeline(sec, VK_PIPELINE_BIND_POINT_COMPUTE, cp_small.p);
         p_vkCmdBindDescriptorSets(sec, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[1], 0, NULL);
         p_vkCmdPushConstants(sec, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_sec);
         p_vkCmdDispatch(sec, WG, 1, 1);
         mem_barrier(sec);
         CK(p_vkEndCommandBuffer(sec));

         /* Now execute primary with sec_small + tls_large (grows device TLS to 8192 B!) for 20 iters */
         int p2_bad = 0;
         for (int it = 0; it < 20; it++) {
            memset(b_s1.map, 0, bsz); memset(b_l1.map, 0, bsz);
            uint32_t pc_l[3] = { 0x99000000u + (uint32_t)it, COUNT, ITERS_L };
            VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
            CK(p_vkResetCommandBuffer(cb, 0));
            CK(p_vkBeginCommandBuffer(cb, &bi));
            p_vkCmdExecuteCommands(cb, 1, &sec);
            p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cp_large.p);
            p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &ds[0], 0, NULL);
            p_vkCmdPushConstants(cb, cpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 12, pc_l);
            p_vkCmdDispatch(cb, WG, 1, 1);
            mem_barrier(cb);
            CK(p_vkEndCommandBuffer(cb));
            submit_wait(cb, fence);
            inv_buf(&b_s1); inv_buf(&b_l1);
            /* Full check on iters 0, 1, 19; check every 16th thread on intermediate iters */
            uint32_t *ps = b_s1.map, *pl = b_l1.map;
            uint32_t step = (it == 0 || it == 1 || it == 19) ? 1u : 16u;
            for (uint32_t i = 0; i < COUNT; i += step) {
               if (ps[i] != ref_tls_comp(i, pc_sec[0], pc_sec[2], 96u, 1u, 13u, 37u, 17u)) { p2_bad++; if (p2_bad == 1) printf("FAIL P2.sec iter=%d idx=%u\n", it, i); break; }
               if (pl[i] != ref_tls_comp(i, pc_l[0], pc_l[2], 1280u, 0x27d4eb2du, 19u, 53u, 29u)) { p2_bad++; if (p2_bad == 1) printf("FAIL P2.large iter=%d idx=%u\n", it, i); break; }
            }
         }
         if (p2_bad) { printf("FAIL P2: p2_bad=%d/20\n", p2_bad); fails++; }
         else printf("PASS P2: sec_small + tls_large 20/20 iters (bit-exact)\n");
      }

      CK(p_vkQueueWaitIdle(queue));
      p_vkDestroyFence(dev, fence, NULL);
      p_vkDestroyCommandPool(dev, pool, NULL);
      p_vkDestroyPipeline(dev, gpipe, NULL);
      p_vkDestroyShaderModule(dev, gvs, NULL);
      p_vkDestroyShaderModule(dev, gfs, NULL);
      p_vkDestroyPipelineLayout(dev, gpl, NULL);
      p_vkDestroyFramebuffer(dev, fb, NULL);
      p_vkDestroyImageView(dev, iv, NULL);
      p_vkDestroyImage(dev, img, NULL);
      p_vkFreeMemory(dev, imem, NULL);
      p_vkDestroyRenderPass(dev, rp, NULL);
      p_vkDestroyDescriptorPool(dev, dp, NULL);
      free_buf(&b_l1); free_buf(&b_s1); free_buf(&b_cp); free_buf(&b_s2); free_buf(&b_l2); free_buf(&b_wls); free_buf(&b_gfx);
      p_vkDestroyPipeline(dev, cp_small.p, NULL); p_vkDestroyShaderModule(dev, cp_small.sm, NULL);
      p_vkDestroyPipeline(dev, cp_large.p, NULL); p_vkDestroyShaderModule(dev, cp_large.sm, NULL);
      p_vkDestroyPipeline(dev, cp_wls.p, NULL);   p_vkDestroyShaderModule(dev, cp_wls.sm, NULL);
      p_vkDestroyPipelineLayout(dev, cpl, NULL);
      p_vkDestroyDescriptorSetLayout(dev, dsl, NULL);
      p_vkDestroyDevice(dev, NULL);
   }

   p_vkDestroyInstance(inst, NULL);
   printf("SUMMARY: fails=%d\n", fails);
   return fails ? 1 : 0;
}

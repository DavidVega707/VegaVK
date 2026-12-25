#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <dlfcn.h>
#include <vulkan/vulkan.h>

static PFN_vkGetInstanceProcAddr gipa;
static PFN_vkGetDeviceProcAddr gdpa;
static PFN_vkCreateInstance p_CreateInstance;
static PFN_vkDestroyInstance p_DestroyInstance;
static PFN_vkEnumeratePhysicalDevices p_EnumPhys;
static PFN_vkGetPhysicalDeviceMemoryProperties p_GetMemProps;
static PFN_vkGetPhysicalDeviceQueueFamilyProperties p_GetQF;
static PFN_vkCreateDevice p_CreateDevice;
static PFN_vkDestroyDevice p_DestroyDevice;
static PFN_vkGetDeviceQueue p_GetQueue;
static PFN_vkCreateImage p_CreateImage;
static PFN_vkDestroyImage p_DestroyImage;
static PFN_vkGetImageMemoryRequirements p_GetImgMemReq;
static PFN_vkGetImageSparseMemoryRequirements p_GetSparseReq;
static PFN_vkGetImageSubresourceLayout p_GetSubres;
static PFN_vkAllocateMemory p_AllocMem;
static PFN_vkFreeMemory p_FreeMem;
static PFN_vkMapMemory p_MapMem;
static PFN_vkUnmapMemory p_UnmapMem;
static PFN_vkBindImageMemory p_BindImgMem;
static PFN_vkQueueBindSparse p_QueueBindSparse;
static PFN_vkQueueWaitIdle p_QueueWaitIdle;
static PFN_vkCreateBuffer p_CreateBuffer;
static PFN_vkDestroyBuffer p_DestroyBuffer;
static PFN_vkGetBufferMemoryRequirements p_GetBufMemReq;
static PFN_vkBindBufferMemory p_BindBufMem;
static PFN_vkCreateCommandPool p_CreateCmdPool;
static PFN_vkDestroyCommandPool p_DestroyCmdPool;
static PFN_vkAllocateCommandBuffers p_AllocCmdBufs;
static PFN_vkBeginCommandBuffer p_BeginCmdBuf;
static PFN_vkEndCommandBuffer p_EndCmdBuf;
static PFN_vkCmdPipelineBarrier p_CmdBarrier;
static PFN_vkCmdCopyBufferToImage p_CmdCopyB2I;
static PFN_vkCmdCopyImageToBuffer p_CmdCopyI2B;
static PFN_vkQueueSubmit p_QueueSubmit;
static PFN_vkCreateFence p_CreateFence;
static PFN_vkDestroyFence p_DestroyFence;
static PFN_vkWaitForFences p_WaitFences;

static uint32_t find_mem(VkPhysicalDeviceMemoryProperties *mp, uint32_t bits, VkMemoryPropertyFlags req) {
   for (uint32_t i = 0; i < mp->memoryTypeCount; i++)
      if ((bits & (1u << i)) && (mp->memoryTypes[i].propertyFlags & req) == req)
         return i;
   return UINT32_MAX;
}

static int fails = 0;

int main(int argc, char **argv) {
   setvbuf(stdout, NULL, _IONBF, 0);
   const char *so = argc > 1 ? argv[1] : "/data/local/tmp/v128_capa2a.so";
   void *dl = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!dl) { fprintf(stderr, "dlopen failed: %s\n", dlerror()); return 2; }
   gipa = (PFN_vkGetInstanceProcAddr)dlsym(dl, "vk_icdGetInstanceProcAddr");
   if (!gipa) gipa = (PFN_vkGetInstanceProcAddr)dlsym(dl, "vkGetInstanceProcAddr");
   p_CreateInstance = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");

   VkApplicationInfo ai = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_2 };
   VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai };
   VkInstance inst;
   if (p_CreateInstance(&ici, NULL, &inst) != VK_SUCCESS) { printf("CreateInstance failed\n"); return 2; }

   #define GI(x, n) x = (typeof(x))gipa(inst, n)
   GI(p_DestroyInstance, "vkDestroyInstance");
   GI(p_EnumPhys, "vkEnumeratePhysicalDevices");
   GI(p_GetMemProps, "vkGetPhysicalDeviceMemoryProperties");
   GI(p_GetQF, "vkGetPhysicalDeviceQueueFamilyProperties");
   GI(p_CreateDevice, "vkCreateDevice");
   GI(gdpa, "vkGetDeviceProcAddr");

   uint32_t n = 1; VkPhysicalDevice phys;
   p_EnumPhys(inst, &n, &phys);
   VkPhysicalDeviceMemoryProperties mp; p_GetMemProps(phys, &mp);

   uint32_t qn = 0; p_GetQF(phys, &qn, NULL);
   VkQueueFamilyProperties qfp[8]; p_GetQF(phys, &qn, qfp);
   uint32_t qf = 0;
   for (uint32_t i = 0; i < qn; i++)
      if ((qfp[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_SPARSE_BINDING_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_SPARSE_BINDING_BIT)) { qf = i; break; }

   float prio = 1.0f;
   VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = qf, .queueCount = 1, .pQueuePriorities = &prio };
   VkPhysicalDeviceFeatures feats = { .sparseBinding = VK_TRUE, .sparseResidencyImage2D = VK_TRUE };
   VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci, .pEnabledFeatures = &feats };
   VkDevice dev;
   if (p_CreateDevice(phys, &dci, NULL, &dev) != VK_SUCCESS) { printf("CreateDevice failed\n"); return 2; }

   #define GD(x, n) x = (typeof(x))gdpa(dev, n)
   GD(p_DestroyDevice, "vkDestroyDevice");
   GD(p_GetQueue, "vkGetDeviceQueue");
   GD(p_CreateImage, "vkCreateImage");
   GD(p_DestroyImage, "vkDestroyImage");
   GD(p_GetImgMemReq, "vkGetImageMemoryRequirements");
   GD(p_GetSparseReq, "vkGetImageSparseMemoryRequirements");
   GD(p_GetSubres, "vkGetImageSubresourceLayout");
   GD(p_AllocMem, "vkAllocateMemory");
   GD(p_FreeMem, "vkFreeMemory");
   GD(p_MapMem, "vkMapMemory");
   GD(p_UnmapMem, "vkUnmapMemory");
   GD(p_BindImgMem, "vkBindImageMemory");
   GD(p_QueueBindSparse, "vkQueueBindSparse");
   GD(p_QueueWaitIdle, "vkQueueWaitIdle");
   GD(p_CreateBuffer, "vkCreateBuffer");
   GD(p_DestroyBuffer, "vkDestroyBuffer");
   GD(p_GetBufMemReq, "vkGetBufferMemoryRequirements");
   GD(p_BindBufMem, "vkBindBufferMemory");
   GD(p_CreateCmdPool, "vkCreateCommandPool");
   GD(p_DestroyCmdPool, "vkDestroyCommandPool");
   GD(p_AllocCmdBufs, "vkAllocateCommandBuffers");
   GD(p_BeginCmdBuf, "vkBeginCommandBuffer");
   GD(p_EndCmdBuf, "vkEndCommandBuffer");
   GD(p_CmdBarrier, "vkCmdPipelineBarrier");
   GD(p_CmdCopyB2I, "vkCmdCopyBufferToImage");
   GD(p_CmdCopyI2B, "vkCmdCopyImageToBuffer");
   GD(p_QueueSubmit, "vkQueueSubmit");
   GD(p_CreateFence, "vkCreateFence");
   GD(p_DestroyFence, "vkDestroyFence");
   GD(p_WaitFences, "vkWaitForFences");

   VkQueue q; p_GetQueue(dev, qf, 0, &q);

   printf("=== TEST 1: Sparse mipmapped RGBA8 256x256, 9 mips, 2 layers ===\n");
   {
      VkImageCreateInfo ci = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
         .flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT,
         .imageType = VK_IMAGE_TYPE_2D,
         .format = VK_FORMAT_R8G8B8A8_UNORM,
         .extent = { 256, 256, 1 },
         .mipLevels = 9,
         .arrayLayers = 2,
         .samples = VK_SAMPLE_COUNT_1_BIT,
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
      };
      VkImage img;
      VkResult r = p_CreateImage(dev, &ci, NULL, &img);
      printf("  CreateImage r=%d\n", r);
      VkMemoryRequirements mr; p_GetImgMemReq(dev, img, &mr);
      uint32_t sn = 1; VkSparseImageMemoryRequirements sr;
      p_GetSparseReq(dev, img, &sn, &sr);
      printf("  mr.size=%llu mr.align=%llu\n", (unsigned long long)mr.size, (unsigned long long)mr.alignment);
      printf("  mipTailFirstLod=%u mipTailSize=%llu mipTailOffset=%llu mipTailStride=%llu\n",
             sr.imageMipTailFirstLod,
             (unsigned long long)sr.imageMipTailSize,
             (unsigned long long)sr.imageMipTailOffset,
             (unsigned long long)sr.imageMipTailStride);
      printf("  gran=%ux%ux%u flags=0x%x\n",
             sr.formatProperties.imageGranularity.width,
             sr.formatProperties.imageGranularity.height,
             sr.formatProperties.imageGranularity.depth,
             sr.formatProperties.flags);
      if (mr.size % 65536 != 0) { printf("  FAIL: mr.size not 64K aligned!\n"); fails++; }
      if (sr.imageMipTailOffset % 65536 != 0) { printf("  FAIL: mipTailOffset not 64K aligned!\n"); fails++; }
      if (sr.imageMipTailSize % 65536 != 0) { printf("  FAIL: mipTailSize not 64K aligned!\n"); fails++; }
      if (sr.imageMipTailStride % 65536 != 0) { printf("  FAIL: mipTailStride not 64K aligned!\n"); fails++; }

      /* Also try binding layer 0 and layer 1 mip tails via vkQueueBindSparse! */
      uint64_t bind_sz = (sr.imageMipTailSize + 65535ULL) & ~65535ULL;
      if (bind_sz < 65536) bind_sz = 65536;
      uint32_t mt = find_mem(&mp, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
      VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = bind_sz * 2, .memoryTypeIndex = mt };
      VkDeviceMemory mem;
      r = p_AllocMem(dev, &mai, NULL, &mem);
      printf("  AllocMem(%llu) r=%d\n", (unsigned long long)mai.allocationSize, r);
      VkSparseMemoryBind binds[2] = {
         { .resourceOffset = sr.imageMipTailOffset, .size = sr.imageMipTailSize, .memory = mem, .memoryOffset = 0 },
         { .resourceOffset = sr.imageMipTailOffset + sr.imageMipTailStride, .size = sr.imageMipTailSize, .memory = mem, .memoryOffset = bind_sz },
      };
      VkSparseImageOpaqueMemoryBindInfo oinfo = { .image = img, .bindCount = 2, .pBinds = binds };
      VkBindSparseInfo bsi = { .sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO, .imageOpaqueBindCount = 1, .pImageOpaqueBinds = &oinfo };
      r = p_QueueBindSparse(q, 1, &bsi, VK_NULL_HANDLE);
      printf("  QueueBindSparse(layer0+layer1 mip tail) r=%d\n", r);
      if (r != VK_SUCCESS) { printf("  FAIL: QueueBindSparse failed (r=%d)!\n", r); fails++; }
      p_QueueWaitIdle(q);
      p_FreeMem(dev, mem, NULL);
      p_DestroyImage(dev, img, NULL);
   }

   printf("=== TEST 2: Sparse single-mip 64x64 RGBA8, 2 layers ===\n");
   {
      VkImageCreateInfo ci = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
         .flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT,
         .imageType = VK_IMAGE_TYPE_2D,
         .format = VK_FORMAT_R8G8B8A8_UNORM,
         .extent = { 64, 64, 1 },
         .mipLevels = 1,
         .arrayLayers = 2,
         .samples = VK_SAMPLE_COUNT_1_BIT,
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
      };
      VkImage img;
      p_CreateImage(dev, &ci, NULL, &img);
      VkMemoryRequirements mr; p_GetImgMemReq(dev, img, &mr);
      uint32_t sn = 1; VkSparseImageMemoryRequirements sr;
      p_GetSparseReq(dev, img, &sn, &sr);
      printf("  mr.size=%llu mipTailFirstLod=%u mipTailSize=%llu mipTailOffset=%llu mipTailStride=%llu\n",
             (unsigned long long)mr.size, sr.imageMipTailFirstLod,
             (unsigned long long)sr.imageMipTailSize,
             (unsigned long long)sr.imageMipTailOffset,
             (unsigned long long)sr.imageMipTailStride);
      if (sr.imageMipTailSize % 65536 != 0) { printf("  FAIL: mipTailSize not 64K aligned!\n"); fails++; }
      if (sr.imageMipTailStride % 65536 != 0) { printf("  FAIL: mipTailStride not 64K aligned!\n"); fails++; }
      p_DestroyImage(dev, img, NULL);
   }

   printf("=== TEST 3: Roundtrip copy B2I -> I2B on INTERLEAVED_64K small mips & non-square ===\n");
   {
      /* Use STORAGE_BIT + no AFBC modifier or sparse-binding bit? Better: compare optimal non-AFBC by creating a
       * R8G8B8A8_UNORM with STORAGE_BIT (disables AFBC? no, AFBC can do storage on v12 sometimes) or
       * SPARSE_BINDING_BIT (forces INTERLEAVED_64K!). We'll test with non-sparse AND sparse! */
      struct { uint32_t w, h, mips, layers; const char *tag; VkImageCreateFlags flags; } cases[] = {
         { 512, 512, 10, 1, "512x512_10m_opt", 0 },
         { 256, 256,  9, 2, "256x256_9m_2l_opt", 0 },
         { 256, 256,  9, 1, "256x256_9m_sparse", VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT },
         { 128,  16,  1, 1, "128x16_1m_sparse",  VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT },
         {  64,  16,  1, 2, "64x16_2l_sparse",   VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT },
         {  16,  64,  1, 2, "16x64_2l_sparse",   VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT },
         {  64,  64,  7, 2, "64x64_7m_2l_opt",   0 },
         { 512, 512, 10, 1, "512x512_10m_stor",  0 },
      };
      VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .queueFamilyIndex = qf, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT };
      VkCommandPool cp; p_CreateCmdPool(dev, &cpci, NULL, &cp);
      VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1 };
      VkCommandBuffer cb; p_AllocCmdBufs(dev, &cbai, &cb);
      VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
      VkFence fence; p_CreateFence(dev, &fci, NULL, &fence);

      for (size_t ci_i = 0; ci_i < sizeof(cases)/sizeof(cases[0]); ci_i++) {
         VkImageCreateInfo ci = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .flags = cases[ci_i].flags,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = VK_FORMAT_R8G8B8A8_UNORM,
            .extent = { cases[ci_i].w, cases[ci_i].h, 1 },
            .mipLevels = cases[ci_i].mips,
            .arrayLayers = cases[ci_i].layers,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                     (strstr(cases[ci_i].tag, "stor") ? VK_IMAGE_USAGE_STORAGE_BIT : 0),
         };
         VkImage img;
         if (p_CreateImage(dev, &ci, NULL, &img) != VK_SUCCESS) {
            printf("  [%s] CreateImage skipped\n", cases[ci_i].tag);
            continue;
         }
         VkMemoryRequirements mr; p_GetImgMemReq(dev, img, &mr);
         uint64_t alloc_sz = (mr.size + 65535ULL) & ~65535ULL;
         uint32_t mt = find_mem(&mp, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
         VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = alloc_sz, .memoryTypeIndex = mt };
         VkDeviceMemory imem;
         p_AllocMem(dev, &mai, NULL, &imem);

         if (cases[ci_i].flags & VK_IMAGE_CREATE_SPARSE_BINDING_BIT) {
            VkSparseMemoryBind b = { .resourceOffset = 0, .size = alloc_sz, .memory = imem, .memoryOffset = 0 };
            VkSparseImageOpaqueMemoryBindInfo o = { .image = img, .bindCount = 1, .pBinds = &b };
            VkBindSparseInfo bi = { .sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO, .imageOpaqueBindCount = 1, .pImageOpaqueBinds = &o };
            VkResult br = p_QueueBindSparse(q, 1, &bi, VK_NULL_HANDLE);
            if (br != VK_SUCCESS) {
               printf("  [%s] FAIL QueueBindSparse=%d (mr.size=%llu)\n", cases[ci_i].tag, br, (unsigned long long)mr.size);
               fails++;
               p_FreeMem(dev, imem, NULL);
               p_DestroyImage(dev, img, NULL);
               continue;
            }
            p_QueueWaitIdle(q);
         } else {
            p_BindImgMem(dev, img, imem, 0);
         }

         /* Compute total bytes for all mips * layers */
         uint64_t total_px = 0;
         for (uint32_t l = 0; l < cases[ci_i].layers; l++)
            for (uint32_t m = 0; m < cases[ci_i].mips; m++) {
               uint32_t mw = cases[ci_i].w >> m; if (!mw) mw = 1;
               uint32_t mh = cases[ci_i].h >> m; if (!mh) mh = 1;
               total_px += (uint64_t)mw * mh;
            }
         uint64_t buf_sz = total_px * 4;
         VkBufferCreateInfo bci = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = buf_sz, .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT };
         VkBuffer sbuf, dbuf;
         p_CreateBuffer(dev, &bci, NULL, &sbuf);
         p_CreateBuffer(dev, &bci, NULL, &dbuf);
         VkMemoryRequirements bmr; p_GetBufMemReq(dev, sbuf, &bmr);
         uint32_t bmt = find_mem(&mp, bmr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
         VkMemoryAllocateInfo bmai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = bmr.size, .memoryTypeIndex = bmt };
         VkDeviceMemory smem, dmem;
         p_AllocMem(dev, &bmai, NULL, &smem);
         p_AllocMem(dev, &bmai, NULL, &dmem);
         p_BindBufMem(dev, sbuf, smem, 0);
         p_BindBufMem(dev, dbuf, dmem, 0);

         uint32_t *sp = NULL, *dp = NULL;
         p_MapMem(dev, smem, 0, buf_sz, 0, (void**)&sp);
         p_MapMem(dev, dmem, 0, buf_sz, 0, (void**)&dp);
         memset(dp, 0xCC, buf_sz);

         VkBufferImageCopy regions[32];
         uint32_t rcnt = 0;
         uint64_t off = 0;
         for (uint32_t l = 0; l < cases[ci_i].layers; l++) {
            for (uint32_t m = 0; m < cases[ci_i].mips; m++) {
               uint32_t mw = cases[ci_i].w >> m; if (!mw) mw = 1;
               uint32_t mh = cases[ci_i].h >> m; if (!mh) mh = 1;
               for (uint32_t y = 0; y < mh; y++)
                  for (uint32_t x = 0; x < mw; x++)
                     sp[off + y * mw + x] = 0xA5000000u ^ (l << 20) ^ (m << 16) ^ ((y & 0xff) << 8) ^ (x & 0xff);
               regions[rcnt++] = (VkBufferImageCopy){
                  .bufferOffset = off * 4,
                  .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, m, l, 1 },
                  .imageExtent = { mw, mh, 1 },
               };
               off += (uint64_t)mw * mh;
            }
         }

         VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
         p_BeginCmdBuf(cb, &bi);
         VkImageMemoryBarrier bar1 = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = 0, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .image = img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, cases[ci_i].mips, 0, cases[ci_i].layers },
         };
         p_CmdBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &bar1);
         p_CmdCopyB2I(cb, sbuf, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, rcnt, regions);
         VkImageMemoryBarrier bar2 = bar1;
         bar2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; bar2.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
         bar2.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; bar2.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
         p_CmdBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &bar2);
         p_CmdCopyI2B(cb, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dbuf, rcnt, regions);
         p_EndCmdBuf(cb);
         VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb };
         p_QueueSubmit(q, 1, &si, fence);
         p_WaitFences(dev, 1, &fence, VK_TRUE, UINT64_MAX);
         /* Reset fence via recreate */
         p_DestroyFence(dev, fence, NULL);
         p_CreateFence(dev, &fci, NULL, &fence);

         uint32_t bad = 0; uint32_t first_l = 0, first_m = 0, first_x = 0, first_y = 0, f_exp = 0, f_got = 0;
         off = 0;
         for (uint32_t l = 0; l < cases[ci_i].layers; l++) {
            for (uint32_t m = 0; m < cases[ci_i].mips; m++) {
               uint32_t mw = cases[ci_i].w >> m; if (!mw) mw = 1;
               uint32_t mh = cases[ci_i].h >> m; if (!mh) mh = 1;
               for (uint32_t y = 0; y < mh; y++)
                  for (uint32_t x = 0; x < mw; x++) {
                     uint32_t e = sp[off + y * mw + x], g = dp[off + y * mw + x];
                     if (e != g) {
                        if (!bad) { first_l = l; first_m = m; first_x = x; first_y = y; f_exp = e; f_got = g; }
                        bad++;
                     }
                  }
               off += (uint64_t)mw * mh;
            }
         }
         if (bad) {
            printf("  [%s] FAIL bad=%u first=(l=%u,m=%u,%u,%u) exp=0x%08x got=0x%08x (mr.size=%llu)\n",
                   cases[ci_i].tag, bad, first_l, first_m, first_x, first_y, f_exp, f_got, (unsigned long long)mr.size);
            fails++;
         } else {
            printf("  [%s] PASS (mr.size=%llu)\n", cases[ci_i].tag, (unsigned long long)mr.size);
         }

         p_UnmapMem(dev, smem); p_UnmapMem(dev, dmem);
         p_DestroyBuffer(dev, sbuf, NULL); p_DestroyBuffer(dev, dbuf, NULL);
         p_FreeMem(dev, smem, NULL); p_FreeMem(dev, dmem, NULL);
         p_FreeMem(dev, imem, NULL); p_DestroyImage(dev, img, NULL);
      }
      p_DestroyFence(dev, fence, NULL);
      p_DestroyCmdPool(dev, cp, NULL);
   }

   p_DestroyDevice(dev, NULL);
   p_DestroyInstance(inst, NULL);
   printf("SUMMARY probe_0028: fails=%d\n", fails);
   return fails ? 1 : 0;
}

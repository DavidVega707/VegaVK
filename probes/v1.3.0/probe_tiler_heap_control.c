#define _GNU_SOURCE
#include <dlfcn.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vulkan/vulkan.h>

#include "tls_sparse_build/probe_shaders.h"

#define DECL_VK(fn) static PFN_##fn p_##fn
static PFN_vkGetInstanceProcAddr gipa;
static PFN_vkGetDeviceProcAddr gdpa;
DECL_VK(vkCreateInstance); DECL_VK(vkDestroyInstance); DECL_VK(vkEnumeratePhysicalDevices);
DECL_VK(vkGetPhysicalDeviceProperties); DECL_VK(vkGetPhysicalDeviceMemoryProperties);
DECL_VK(vkGetPhysicalDeviceQueueFamilyProperties); DECL_VK(vkCreateDevice); DECL_VK(vkDestroyDevice);
DECL_VK(vkGetDeviceQueue); DECL_VK(vkCreateBuffer); DECL_VK(vkDestroyBuffer);
DECL_VK(vkGetBufferMemoryRequirements); DECL_VK(vkBindBufferMemory);
DECL_VK(vkCreateImage); DECL_VK(vkDestroyImage); DECL_VK(vkGetImageMemoryRequirements);
DECL_VK(vkBindImageMemory); DECL_VK(vkCreateImageView); DECL_VK(vkDestroyImageView);
DECL_VK(vkAllocateMemory); DECL_VK(vkFreeMemory); DECL_VK(vkMapMemory); DECL_VK(vkUnmapMemory);
DECL_VK(vkInvalidateMappedMemoryRanges); DECL_VK(vkCreateShaderModule); DECL_VK(vkDestroyShaderModule);
DECL_VK(vkCreatePipelineLayout); DECL_VK(vkDestroyPipelineLayout);
DECL_VK(vkCreateGraphicsPipelines); DECL_VK(vkDestroyPipeline);
DECL_VK(vkCreateRenderPass); DECL_VK(vkDestroyRenderPass);
DECL_VK(vkCreateFramebuffer); DECL_VK(vkDestroyFramebuffer);
DECL_VK(vkCreateCommandPool); DECL_VK(vkDestroyCommandPool);
DECL_VK(vkAllocateCommandBuffers); DECL_VK(vkResetCommandBuffer);
DECL_VK(vkBeginCommandBuffer); DECL_VK(vkEndCommandBuffer);
DECL_VK(vkCmdBindPipeline); DECL_VK(vkCmdPushConstants);
DECL_VK(vkCmdBeginRenderPass); DECL_VK(vkCmdEndRenderPass);
DECL_VK(vkCmdDraw); DECL_VK(vkCmdCopyImageToBuffer); DECL_VK(vkCmdPipelineBarrier);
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

static uint64_t now_ns(void) {
   struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
   return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

int main(int argc, char **argv) {
   const char *so = argc > 1 ? argv[1] : "/data/local/tmp/libvulkan_panfrost_v128_capa2c.so";
   const uint32_t W = 1920u, H = 1080u;
   const uint32_t TRIS = 200000u;
   const uint32_t SUBMITS = 128u;
   const uint32_t SLOTS = 6u;
   printf("=== probe_tiler_heap_control %ux%u tris=%u submits=%u slots=%u ===\n", W, H, TRIS, SUBMITS, SLOTS);

   void *lib = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!lib) { fprintf(stderr, "dlopen failed: %s\n", dlerror()); return 1; }
   gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vk_icdGetInstanceProcAddr");
   if (!gipa) gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
   p_vkCreateInstance = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
   VkApplicationInfo ai = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1 };
   VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai };
   VkInstance inst; CK(p_vkCreateInstance(&ici, NULL, &inst));
   #define LI(fn) p_##fn = (PFN_##fn)gipa(inst, #fn)
   LI(vkDestroyInstance); LI(vkEnumeratePhysicalDevices); LI(vkGetPhysicalDeviceProperties);
   LI(vkGetPhysicalDeviceMemoryProperties); LI(vkGetPhysicalDeviceQueueFamilyProperties);
   LI(vkCreateDevice);
   gdpa = (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");

   uint32_t npd = 1; VkPhysicalDevice pd; CK(p_vkEnumeratePhysicalDevices(inst, &npd, &pd));
   p_vkGetPhysicalDeviceMemoryProperties(pd, &mp);
   uint32_t nqf = 0; p_vkGetPhysicalDeviceQueueFamilyProperties(pd, &nqf, NULL);
   VkQueueFamilyProperties qfps[8]; p_vkGetPhysicalDeviceQueueFamilyProperties(pd, &nqf, qfps);
   uint32_t qfam = 0;
   for (uint32_t i = 0; i < nqf; i++) if (qfps[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { qfam = i; break; }

   float prio = 1.0f;
   VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = qfam, .queueCount = 1, .pQueuePriorities = &prio };
   VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci };
   VkDevice dev; CK(p_vkCreateDevice(pd, &dci, NULL, &dev));
   #define LD(fn) p_##fn = (PFN_##fn)gdpa(dev, #fn)
   LD(vkDestroyDevice); LD(vkGetDeviceQueue); LD(vkCreateBuffer); LD(vkDestroyBuffer);
   LD(vkGetBufferMemoryRequirements); LD(vkBindBufferMemory); LD(vkCreateImage); LD(vkDestroyImage);
   LD(vkGetImageMemoryRequirements); LD(vkBindImageMemory); LD(vkCreateImageView); LD(vkDestroyImageView);
   LD(vkAllocateMemory); LD(vkFreeMemory); LD(vkMapMemory); LD(vkUnmapMemory); LD(vkInvalidateMappedMemoryRanges);
   LD(vkCreateShaderModule); LD(vkDestroyShaderModule); LD(vkCreatePipelineLayout); LD(vkDestroyPipelineLayout);
   LD(vkCreateGraphicsPipelines); LD(vkDestroyPipeline); LD(vkCreateRenderPass); LD(vkDestroyRenderPass);
   LD(vkCreateFramebuffer); LD(vkDestroyFramebuffer); LD(vkCreateCommandPool); LD(vkDestroyCommandPool);
   LD(vkAllocateCommandBuffers); LD(vkResetCommandBuffer); LD(vkBeginCommandBuffer); LD(vkEndCommandBuffer);
   LD(vkCmdBindPipeline); LD(vkCmdPushConstants); LD(vkCmdBeginRenderPass); LD(vkCmdEndRenderPass);
   LD(vkCmdDraw); LD(vkCmdCopyImageToBuffer); LD(vkCmdPipelineBarrier); LD(vkCreateFence); LD(vkDestroyFence);
   LD(vkResetFences); LD(vkWaitForFences); LD(vkQueueSubmit); LD(vkQueueWaitIdle);
   VkQueue queue; p_vkGetDeviceQueue(dev, qfam, 0, &queue);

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

   VkPushConstantRange pcr = { .stageFlags = VK_SHADER_STAGE_VERTEX_BIT, .offset = 0, .size = 16 };
   VkPipelineLayoutCreateInfo plci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr };
   VkPipelineLayout pl; CK(p_vkCreatePipelineLayout(dev, &plci, NULL, &pl));
   VkShaderModuleCreateInfo vsci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spv_tiler_ctrl_vs_size, .pCode = spv_tiler_ctrl_vs };
   VkShaderModuleCreateInfo fsci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spv_tiler_ctrl_fs_size, .pCode = spv_tiler_ctrl_fs };
   VkShaderModule vs, fs; CK(p_vkCreateShaderModule(dev, &vsci, NULL, &vs)); CK(p_vkCreateShaderModule(dev, &fsci, NULL, &fs));
   VkPipelineShaderStageCreateInfo stages[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkPipelineVertexInputStateCreateInfo vi = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
   VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 };
   VkRect2D sc = { {0, 0}, {W, H} };
   VkPipelineViewportStateCreateInfo vps = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc };
   VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cb_state = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = stages,
      .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps,
      .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb_state,
      .layout = pl, .renderPass = rp, .subpass = 0,
   };
   VkPipeline pipe; CK(p_vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe));

   VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .queueFamilyIndex = qfam, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT };
   VkCommandPool pool; CK(p_vkCreateCommandPool(dev, &cpci, NULL, &pool));

   VkImage imgs[6]; VkDeviceMemory imems[6]; VkImageView ivs[6]; VkFramebuffer fbs[6];
   VkBuffer bufs[6]; VkDeviceMemory bmems[6]; void *bmaps[6];
   VkCommandBuffer cbs[6]; VkFence fences[6];
   VkDeviceSize bsz = (VkDeviceSize)W * H * 4u;
   uint32_t bmt = 0;

   VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = SLOTS };
   CK(p_vkAllocateCommandBuffers(dev, &cbai, cbs));

   for (uint32_t s = 0; s < SLOTS; s++) {
      VkImageCreateInfo imci = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
         .format = VK_FORMAT_R32_UINT, .extent = { W, H, 1 }, .mipLevels = 1, .arrayLayers = 1,
         .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      };
      CK(p_vkCreateImage(dev, &imci, NULL, &imgs[s]));
      VkMemoryRequirements imr; p_vkGetImageMemoryRequirements(dev, imgs[s], &imr);
      VkMemoryAllocateInfo imai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = imr.size, .memoryTypeIndex = find_mem(imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
      CK(p_vkAllocateMemory(dev, &imai, NULL, &imems[s]));
      CK(p_vkBindImageMemory(dev, imgs[s], imems[s], 0));
      VkImageViewCreateInfo ivci = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = imgs[s], .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = VK_FORMAT_R32_UINT, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
      CK(p_vkCreateImageView(dev, &ivci, NULL, &ivs[s]));
      VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &ivs[s], .width = W, .height = H, .layers = 1 };
      CK(p_vkCreateFramebuffer(dev, &fbci, NULL, &fbs[s]));

      VkBufferCreateInfo bci = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = bsz, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT, .sharingMode = VK_SHARING_MODE_EXCLUSIVE };
      CK(p_vkCreateBuffer(dev, &bci, NULL, &bufs[s]));
      VkMemoryRequirements bmr; p_vkGetBufferMemoryRequirements(dev, bufs[s], &bmr);
      bmt = find_mem(bmr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
      VkMemoryAllocateInfo bmai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = bmr.size, .memoryTypeIndex = bmt };
      CK(p_vkAllocateMemory(dev, &bmai, NULL, &bmems[s]));
      CK(p_vkBindBufferMemory(dev, bufs[s], bmems[s], 0));
      CK(p_vkMapMemory(dev, bmems[s], 0, bsz, 0, &bmaps[s]));

      VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
      CK(p_vkCreateFence(dev, &fci, NULL, &fences[s]));
   }

   uint64_t ref_sum = 0, max_wait_ns = 0, t0 = now_ns();
   uint32_t bad_frames = 0, used[6] = {0};
   uint32_t pc[4] = { 0x12345678u, TRIS, W, H };

   for (uint32_t i = 0; i < SUBMITS; i++) {
      uint32_t s = i % SLOTS;
      if (used[s]) {
         uint64_t wt0 = now_ns();
         VkResult wr = p_vkWaitForFences(dev, 1, &fences[s], VK_TRUE, 30000000000ull);
         uint64_t wdt = now_ns() - wt0;
         if (wdt > max_wait_ns) max_wait_ns = wdt;
         if (wr != VK_SUCCESS) {
            printf("FAIL: wait timeout/error %d on submit %u\n", wr, i);
            bad_frames++;
            break;
         }
         uint32_t *px = (uint32_t *)bmaps[s];
         uint64_t sum = 0;
         uint32_t non_clear = 0;
         for (uint32_t k = 0; k < W * H; k++) {
            sum = sum * 1315423911ull + px[k];
            if (px[k] != 0x11223344u) non_clear++;
         }
         if (ref_sum == 0) {
            ref_sum = sum;
            printf("REF_CHECKSUM=0x%016" PRIx64 " (first pixel=0x%08x covered=%u/%u %.1f%%)\n",
                   ref_sum, px[0], non_clear, W * H, 100.0 * non_clear / (double)(W * H));
            if (non_clear == 0) { printf("FAIL: 0 pixels rasterized!\n"); bad_frames++; }
         }
         else if (sum != ref_sum) { printf("FAIL: checksum mismatch submit=%u got=0x%016" PRIx64 " ref=0x%016" PRIx64 "\n", i - SLOTS, sum, ref_sum); bad_frames++; }
      }

      CK(p_vkResetFences(dev, 1, &fences[s]));
      CK(p_vkResetCommandBuffer(cbs[s], 0));
      VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
      CK(p_vkBeginCommandBuffer(cbs[s], &bi));
      VkClearValue cv = { .color = { .uint32 = { 0x11223344u, 0, 0, 0 } } };
      VkRenderPassBeginInfo rbi = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fbs[s], .renderArea = { {0, 0}, {W, H} }, .clearValueCount = 1, .pClearValues = &cv };
      p_vkCmdBeginRenderPass(cbs[s], &rbi, VK_SUBPASS_CONTENTS_INLINE);
      p_vkCmdBindPipeline(cbs[s], VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
      p_vkCmdPushConstants(cbs[s], pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, pc);
      p_vkCmdDraw(cbs[s], TRIS * 3u, 1, 0, 0);
      p_vkCmdEndRenderPass(cbs[s]);
      VkMemoryBarrier mb = {
         .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
         .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
      };
      p_vkCmdPipelineBarrier(cbs[s], VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
      VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { W, H, 1 } };
      p_vkCmdCopyImageToBuffer(cbs[s], imgs[s], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, bufs[s], 1, &bic);
      CK(p_vkEndCommandBuffer(cbs[s]));

      VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cbs[s] };
      CK(p_vkQueueSubmit(queue, 1, &si, fences[s]));
      used[s] = 1;
   }

   for (uint32_t s = 0; s < SLOTS; s++) {
      if (!used[s]) continue;
      CK(p_vkWaitForFences(dev, 1, &fences[s], VK_TRUE, 30000000000ull));
      uint32_t *px = (uint32_t *)bmaps[s];
      uint64_t sum = 0;
      for (uint32_t k = 0; k < W * H; k++) sum = sum * 1315423911ull + px[k];
      if (sum != ref_sum) { printf("FAIL: drain checksum mismatch slot=%u\n", s); bad_frames++; }
   }

   double total_ms = (double)(now_ns() - t0) / 1e6;
   printf("SUMMARY: submits=%u bad_frames=%u total_ms=%.1f avg_ms=%.2f max_wait_ms=%.2f\n",
          SUBMITS, bad_frames, total_ms, total_ms / SUBMITS, (double)max_wait_ns / 1e6);

   CK(p_vkQueueWaitIdle(queue));
   for (uint32_t s = 0; s < SLOTS; s++) {
      p_vkDestroyFence(dev, fences[s], NULL);
      p_vkUnmapMemory(dev, bmems[s]); p_vkDestroyBuffer(dev, bufs[s], NULL); p_vkFreeMemory(dev, bmems[s], NULL);
      p_vkDestroyFramebuffer(dev, fbs[s], NULL); p_vkDestroyImageView(dev, ivs[s], NULL);
      p_vkDestroyImage(dev, imgs[s], NULL); p_vkFreeMemory(dev, imems[s], NULL);
   }
   p_vkDestroyCommandPool(dev, pool, NULL);
   p_vkDestroyPipeline(dev, pipe, NULL);
   p_vkDestroyShaderModule(dev, vs, NULL); p_vkDestroyShaderModule(dev, fs, NULL);
   p_vkDestroyPipelineLayout(dev, pl, NULL);
   p_vkDestroyRenderPass(dev, rp, NULL);
   p_vkDestroyDevice(dev, NULL);
   p_vkDestroyInstance(inst, NULL);
   return bad_frames ? 1 : 0;
}

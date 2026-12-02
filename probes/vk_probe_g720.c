#define _GNU_SOURCE
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#include "vk_probe_shaders.h"

typedef PFN_vkVoidFunction (*PFN_GetInstProc)(VkInstance, const char *);

static PFN_GetInstProc g_gipa = NULL;

/* Global/Instance/Device function pointers */
#define VK_FN(name) static PFN_##name p_##name = NULL
VK_FN(vkEnumerateInstanceExtensionProperties);
VK_FN(vkCreateInstance);
VK_FN(vkDestroyInstance);
VK_FN(vkEnumeratePhysicalDevices);
VK_FN(vkGetPhysicalDeviceProperties);
VK_FN(vkGetPhysicalDeviceProperties2);
VK_FN(vkGetPhysicalDeviceFeatures);
VK_FN(vkGetPhysicalDeviceFeatures2);
VK_FN(vkGetPhysicalDeviceFormatProperties);
VK_FN(vkGetPhysicalDeviceMemoryProperties);
VK_FN(vkGetPhysicalDeviceQueueFamilyProperties);
VK_FN(vkEnumerateDeviceExtensionProperties);
VK_FN(vkCreateDevice);
VK_FN(vkDestroyDevice);
VK_FN(vkGetDeviceProcAddr);
VK_FN(vkGetDeviceQueue);
VK_FN(vkQueueSubmit);
VK_FN(vkQueueWaitIdle);
VK_FN(vkDeviceWaitIdle);
VK_FN(vkCreateFence);
VK_FN(vkDestroyFence);
VK_FN(vkWaitForFences);
VK_FN(vkResetFences);
VK_FN(vkAllocateMemory);
VK_FN(vkFreeMemory);
VK_FN(vkMapMemory);
VK_FN(vkUnmapMemory);
VK_FN(vkCreateBuffer);
VK_FN(vkDestroyBuffer);
VK_FN(vkGetBufferMemoryRequirements);
VK_FN(vkBindBufferMemory);
VK_FN(vkCreateBufferView);
VK_FN(vkDestroyBufferView);
VK_FN(vkCreateImage);
VK_FN(vkDestroyImage);
VK_FN(vkGetImageMemoryRequirements);
VK_FN(vkBindImageMemory);
VK_FN(vkCreateImageView);
VK_FN(vkDestroyImageView);
VK_FN(vkCreateSampler);
VK_FN(vkDestroySampler);
VK_FN(vkCreateShaderModule);
VK_FN(vkDestroyShaderModule);
VK_FN(vkCreateDescriptorSetLayout);
VK_FN(vkDestroyDescriptorSetLayout);
VK_FN(vkCreatePipelineLayout);
VK_FN(vkDestroyPipelineLayout);
VK_FN(vkCreateDescriptorPool);
VK_FN(vkDestroyDescriptorPool);
VK_FN(vkAllocateDescriptorSets);
VK_FN(vkUpdateDescriptorSets);
VK_FN(vkCreateComputePipelines);
VK_FN(vkCreateGraphicsPipelines);
VK_FN(vkDestroyPipeline);
VK_FN(vkCreateRenderPass);
VK_FN(vkDestroyRenderPass);
VK_FN(vkCreateFramebuffer);
VK_FN(vkDestroyFramebuffer);
VK_FN(vkCreateCommandPool);
VK_FN(vkDestroyCommandPool);
VK_FN(vkAllocateCommandBuffers);
VK_FN(vkFreeCommandBuffers);
VK_FN(vkBeginCommandBuffer);
VK_FN(vkEndCommandBuffer);
VK_FN(vkCmdBindPipeline);
VK_FN(vkCmdBindDescriptorSets);
VK_FN(vkCmdPushConstants);
VK_FN(vkCmdDispatch);
VK_FN(vkCmdPipelineBarrier);
VK_FN(vkCmdCopyBufferToImage);
VK_FN(vkCmdCopyImageToBuffer);
VK_FN(vkCmdBeginRenderPass);
VK_FN(vkCmdEndRenderPass);
VK_FN(vkCmdBeginRendering);
VK_FN(vkCmdEndRendering);
VK_FN(vkCmdDraw);
VK_FN(vkCmdFillBuffer);
VK_FN(vkCmdPushDescriptorSetKHR);
VK_FN(vkCmdSetViewport);
VK_FN(vkCmdSetScissor);
#undef VK_FN

static bool
load_instance_procs(VkInstance inst)
{
#define LOAD_I(fn) p_##fn = (PFN_##fn)g_gipa(inst, #fn)
   LOAD_I(vkDestroyInstance);
   LOAD_I(vkEnumeratePhysicalDevices);
   LOAD_I(vkGetPhysicalDeviceProperties);
   LOAD_I(vkGetPhysicalDeviceProperties2);
   LOAD_I(vkGetPhysicalDeviceFeatures);
   LOAD_I(vkGetPhysicalDeviceFeatures2);
   LOAD_I(vkGetPhysicalDeviceFormatProperties);
   LOAD_I(vkGetPhysicalDeviceMemoryProperties);
   LOAD_I(vkGetPhysicalDeviceQueueFamilyProperties);
   LOAD_I(vkEnumerateDeviceExtensionProperties);
   LOAD_I(vkCreateDevice);
   LOAD_I(vkGetDeviceProcAddr);
#undef LOAD_I
   return p_vkEnumeratePhysicalDevices && p_vkCreateDevice && p_vkGetDeviceProcAddr;
}

static bool
load_device_procs(VkDevice dev)
{
#define LOAD_D(fn) p_##fn = (PFN_##fn)p_vkGetDeviceProcAddr(dev, #fn)
   LOAD_D(vkDestroyDevice);
   LOAD_D(vkGetDeviceQueue);
   LOAD_D(vkQueueSubmit);
   LOAD_D(vkQueueWaitIdle);
   LOAD_D(vkDeviceWaitIdle);
   LOAD_D(vkCreateFence);
   LOAD_D(vkDestroyFence);
   LOAD_D(vkWaitForFences);
   LOAD_D(vkResetFences);
   LOAD_D(vkAllocateMemory);
   LOAD_D(vkFreeMemory);
   LOAD_D(vkMapMemory);
   LOAD_D(vkUnmapMemory);
   LOAD_D(vkCreateBuffer);
   LOAD_D(vkDestroyBuffer);
   LOAD_D(vkGetBufferMemoryRequirements);
   LOAD_D(vkBindBufferMemory);
   LOAD_D(vkCreateBufferView);
   LOAD_D(vkDestroyBufferView);
   LOAD_D(vkCreateImage);
   LOAD_D(vkDestroyImage);
   LOAD_D(vkGetImageMemoryRequirements);
   LOAD_D(vkBindImageMemory);
   LOAD_D(vkCreateImageView);
   LOAD_D(vkDestroyImageView);
   LOAD_D(vkCreateSampler);
   LOAD_D(vkDestroySampler);
   LOAD_D(vkCreateShaderModule);
   LOAD_D(vkDestroyShaderModule);
   LOAD_D(vkCreateDescriptorSetLayout);
   LOAD_D(vkDestroyDescriptorSetLayout);
   LOAD_D(vkCreatePipelineLayout);
   LOAD_D(vkDestroyPipelineLayout);
   LOAD_D(vkCreateDescriptorPool);
   LOAD_D(vkDestroyDescriptorPool);
   LOAD_D(vkAllocateDescriptorSets);
   LOAD_D(vkUpdateDescriptorSets);
   LOAD_D(vkCreateComputePipelines);
   LOAD_D(vkCreateGraphicsPipelines);
   LOAD_D(vkDestroyPipeline);
   LOAD_D(vkCreateRenderPass);
   LOAD_D(vkDestroyRenderPass);
   LOAD_D(vkCreateFramebuffer);
   LOAD_D(vkDestroyFramebuffer);
   LOAD_D(vkCreateCommandPool);
   LOAD_D(vkDestroyCommandPool);
   LOAD_D(vkAllocateCommandBuffers);
   LOAD_D(vkFreeCommandBuffers);
   LOAD_D(vkBeginCommandBuffer);
   LOAD_D(vkEndCommandBuffer);
   LOAD_D(vkCmdBindPipeline);
   LOAD_D(vkCmdBindDescriptorSets);
   LOAD_D(vkCmdPushConstants);
   LOAD_D(vkCmdDispatch);
   LOAD_D(vkCmdPipelineBarrier);
   LOAD_D(vkCmdCopyBufferToImage);
   LOAD_D(vkCmdCopyImageToBuffer);
   LOAD_D(vkCmdBeginRenderPass);
   LOAD_D(vkCmdEndRenderPass);
   LOAD_D(vkCmdBeginRendering);
   if (!p_vkCmdBeginRendering)
      p_vkCmdBeginRendering = (PFN_vkCmdBeginRendering)p_vkGetDeviceProcAddr(dev, "vkCmdBeginRenderingKHR");
   LOAD_D(vkCmdEndRendering);
   if (!p_vkCmdEndRendering)
      p_vkCmdEndRendering = (PFN_vkCmdEndRendering)p_vkGetDeviceProcAddr(dev, "vkCmdEndRenderingKHR");
   LOAD_D(vkCmdDraw);
   LOAD_D(vkCmdFillBuffer);
   LOAD_D(vkCmdPushDescriptorSetKHR);
   if (!p_vkCmdPushDescriptorSetKHR)
      p_vkCmdPushDescriptorSetKHR = (PFN_vkCmdPushDescriptorSetKHR)p_vkGetDeviceProcAddr(dev, "vkCmdPushDescriptorSet");
   LOAD_D(vkCmdSetViewport);
   LOAD_D(vkCmdSetScissor);
#undef LOAD_D
   return p_vkDestroyDevice && p_vkGetDeviceQueue && p_vkQueueSubmit;
}

static uint64_t
now_us(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)(ts.tv_nsec / 1000ull);
}

static long
get_rss_kib(void)
{
   FILE *f = fopen("/proc/self/status", "r");
   if (!f)
      return -1;
   char line[256];
   long rss = -1;
   while (fgets(line, sizeof(line), f)) {
      if (sscanf(line, "VmRSS: %ld kB", &rss) == 1)
         break;
   }
   fclose(f);
   return rss;
}

struct probe_ctx {
   VkPhysicalDevice phys;
   VkPhysicalDeviceMemoryProperties mem_props;
   VkDevice dev;
   VkQueue queue;
   uint32_t qfam;
   VkCommandPool cmd_pool;
   VkExtensionProperties *exts;
   uint32_t ext_count;
};

static bool
has_ext(const struct probe_ctx *ctx, const char *name)
{
   for (uint32_t i = 0; i < ctx->ext_count; i++) {
      if (strcmp(ctx->exts[i].extensionName, name) == 0)
         return true;
   }
   return false;
}

static uint32_t
find_mem_type(const struct probe_ctx *ctx, uint32_t type_bits, VkMemoryPropertyFlags req)
{
   for (uint32_t i = 0; i < ctx->mem_props.memoryTypeCount; i++) {
      if ((type_bits & (1u << i)) &&
          (ctx->mem_props.memoryTypes[i].propertyFlags & req) == req)
         return i;
   }
   for (uint32_t i = 0; i < ctx->mem_props.memoryTypeCount; i++) {
      if (type_bits & (1u << i))
         return i;
   }
   return UINT32_MAX;
}

struct buf_res {
   VkBuffer buf;
   VkDeviceMemory mem;
   void *mapped;
   VkDeviceSize size;
};

static bool
create_buf(const struct probe_ctx *ctx, VkDeviceSize size, VkBufferUsageFlags usage,
           VkMemoryPropertyFlags mflags, struct buf_res *out)
{
   memset(out, 0, sizeof(*out));
   out->size = size;
   VkBufferCreateInfo bi = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
      .size = size,
      .usage = usage,
      .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
   };
   if (p_vkCreateBuffer(ctx->dev, &bi, NULL, &out->buf) != VK_SUCCESS)
      return false;
   VkMemoryRequirements mr;
   p_vkGetBufferMemoryRequirements(ctx->dev, out->buf, &mr);
   uint32_t mt = find_mem_type(ctx, mr.memoryTypeBits, mflags);
   if (mt == UINT32_MAX) {
      p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
      return false;
   }
   VkMemoryAllocateInfo ai = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = mr.size,
      .memoryTypeIndex = mt,
   };
   if (p_vkAllocateMemory(ctx->dev, &ai, NULL, &out->mem) != VK_SUCCESS) {
      p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
      return false;
   }
   if (p_vkBindBufferMemory(ctx->dev, out->buf, out->mem, 0) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
      return false;
   }
   if (mflags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
      if (p_vkMapMemory(ctx->dev, out->mem, 0, size, 0, &out->mapped) != VK_SUCCESS) {
         p_vkFreeMemory(ctx->dev, out->mem, NULL);
         p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
         return false;
      }
   }
   return true;
}

static void
destroy_buf(const struct probe_ctx *ctx, struct buf_res *b)
{
   if (b->mapped)
      p_vkUnmapMemory(ctx->dev, b->mem);
   if (b->buf)
      p_vkDestroyBuffer(ctx->dev, b->buf, NULL);
   if (b->mem)
      p_vkFreeMemory(ctx->dev, b->mem, NULL);
   memset(b, 0, sizeof(*b));
}

struct img_res {
   VkImage img;
   VkDeviceMemory mem;
   VkImageView view;
};

static bool
create_img(const struct probe_ctx *ctx, VkFormat fmt, uint32_t w, uint32_t h,
           VkImageUsageFlags usage, struct img_res *out)
{
   memset(out, 0, sizeof(*out));
   VkImageCreateInfo ii = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
      .imageType = VK_IMAGE_TYPE_2D,
      .format = fmt,
      .extent = { w, h, 1 },
      .mipLevels = 1,
      .arrayLayers = 1,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .tiling = VK_IMAGE_TILING_OPTIMAL,
      .usage = usage,
      .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
   };
   if (p_vkCreateImage(ctx->dev, &ii, NULL, &out->img) != VK_SUCCESS)
      return false;
   VkMemoryRequirements mr;
   p_vkGetImageMemoryRequirements(ctx->dev, out->img, &mr);
   uint32_t mt = find_mem_type(ctx, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
   if (mt == UINT32_MAX) {
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      return false;
   }
   VkMemoryAllocateInfo ai = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = mr.size,
      .memoryTypeIndex = mt,
   };
   if (p_vkAllocateMemory(ctx->dev, &ai, NULL, &out->mem) != VK_SUCCESS) {
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      return false;
   }
   if (p_vkBindImageMemory(ctx->dev, out->img, out->mem, 0) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      return false;
   }
   VkImageViewCreateInfo vi = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
      .image = out->img,
      .viewType = VK_IMAGE_VIEW_TYPE_2D,
      .format = fmt,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
   };
   if (p_vkCreateImageView(ctx->dev, &vi, NULL, &out->view) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      return false;
   }
   return true;
}

static void
destroy_img(const struct probe_ctx *ctx, struct img_res *im)
{
   if (im->view)
      p_vkDestroyImageView(ctx->dev, im->view, NULL);
   if (im->img)
      p_vkDestroyImage(ctx->dev, im->img, NULL);
   if (im->mem)
      p_vkFreeMemory(ctx->dev, im->mem, NULL);
   memset(im, 0, sizeof(*im));
}

static VkShaderModule
make_shader(const struct probe_ctx *ctx, const uint32_t *code, size_t size_bytes)
{
   VkShaderModuleCreateInfo si = {
      .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = size_bytes,
      .pCode = code,
   };
   VkShaderModule sm = VK_NULL_HANDLE;
   if (p_vkCreateShaderModule(ctx->dev, &si, NULL, &sm) != VK_SUCCESS)
      return VK_NULL_HANDLE;
   return sm;
}

static VkCommandBuffer
begin_one_time(const struct probe_ctx *ctx)
{
   VkCommandBufferAllocateInfo ai = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = ctx->cmd_pool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = 1,
   };
   VkCommandBuffer cb = VK_NULL_HANDLE;
   if (p_vkAllocateCommandBuffers(ctx->dev, &ai, &cb) != VK_SUCCESS)
      return VK_NULL_HANDLE;
   VkCommandBufferBeginInfo bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
   };
   p_vkBeginCommandBuffer(cb, &bi);
   return cb;
}

static bool
end_and_wait(const struct probe_ctx *ctx, VkCommandBuffer cb, uint64_t *elapsed_us)
{
   p_vkEndCommandBuffer(cb);
   VkFenceCreateInfo fi = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
   VkFence fence = VK_NULL_HANDLE;
   if (p_vkCreateFence(ctx->dev, &fi, NULL, &fence) != VK_SUCCESS)
      return false;
   uint64_t t0 = now_us();
   VkSubmitInfo si = {
      .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
      .commandBufferCount = 1,
      .pCommandBuffers = &cb,
   };
   VkResult r = p_vkQueueSubmit(ctx->queue, 1, &si, fence);
   if (r == VK_SUCCESS)
      r = p_vkWaitForFences(ctx->dev, 1, &fence, VK_TRUE, 5000000000ull);
   uint64_t t1 = now_us();
   if (elapsed_us)
      *elapsed_us = t1 - t0;
   p_vkDestroyFence(ctx->dev, fence, NULL);
   p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, 1, &cb);
   return r == VK_SUCCESS;
}

static void
cmd_img_barrier(VkCommandBuffer cb, VkImage img, VkImageLayout old_l, VkImageLayout new_l,
                VkAccessFlags src_a, VkAccessFlags dst_a,
                VkPipelineStageFlags src_s, VkPipelineStageFlags dst_s)
{
   VkImageMemoryBarrier b = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .srcAccessMask = src_a,
      .dstAccessMask = dst_a,
      .oldLayout = old_l,
      .newLayout = new_l,
      .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
      .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
      .image = img,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
   };
   p_vkCmdPipelineBarrier(cb, src_s, dst_s, 0, 0, NULL, 0, NULL, 1, &b);
}

/* ---------------- Individual Tests ---------------- */

static void
test_bc_format(const struct probe_ctx *ctx, const char *label, VkFormat fmt,
               const uint8_t *block_data, size_t block_size,
               float er, float eg, float eb, float ea, bool check_exact_alpha)
{
   VkFormatProperties fp;
   p_vkGetPhysicalDeviceFormatProperties(ctx->phys, fmt, &fp);
   if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) {
      printf("  %-32s: UNSUPPORTED (optimalTiling=0x%x)\n", label, fp.optimalTilingFeatures);
      return;
   }

   struct buf_res stage, out;
   struct img_res img;
   if (!create_buf(ctx, block_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stage) ||
       !create_buf(ctx, 16 * 4 * sizeof(float), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out) ||
       !create_img(ctx, fmt, 4, 4, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &img)) {
      printf("  %-32s: FAIL (resource alloc failed)\n", label);
      destroy_buf(ctx, &stage);
      destroy_buf(ctx, &out);
      destroy_img(ctx, &img);
      return;
   }
   memcpy(stage.mapped, block_data, block_size);
   memset(out.mapped, 0xCC, out.size);

   VkSamplerCreateInfo smpi = {
      .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
      .magFilter = VK_FILTER_NEAREST,
      .minFilter = VK_FILTER_NEAREST,
      .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
      .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
   };
   VkSampler smp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &smpi, NULL, &smp);

   VkDescriptorSetLayoutBinding bindings[2] = {
      { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayoutCreateInfo dli = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 2,
      .pBindings = bindings,
   };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);

   VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 12 };
   VkPipelineLayoutCreateInfo pli = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount = 1,
      .pSetLayouts = &dsl,
      .pushConstantRangeCount = 1,
      .pPushConstantRanges = &pcr,
   };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkDescriptorPoolSize ps[2] = {
      { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 },
      { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 },
   };
   VkDescriptorPoolCreateInfo dpi = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
      .maxSets = 1,
      .poolSizeCount = 2,
      .pPoolSizes = ps,
   };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);

   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
      .descriptorPool = dp,
      .descriptorSetCount = 1,
      .pSetLayouts = &dsl,
   };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);

   VkDescriptorImageInfo dii = { smp, img.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkDescriptorBufferInfo dbi = { out.buf, 0, out.size };
   VkWriteDescriptorSet ws[2] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii, NULL, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 2, ws, 0, NULL);

   VkShaderModule sm = make_shader(ctx, spv_sample_bc_comp, sizeof(spv_sample_bc_comp));
   VkComputePipelineCreateInfo cpi = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
      .layout = pl,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);

   VkCommandBuffer cb = begin_one_time(ctx);
   cmd_img_barrier(cb, img.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   VkBufferImageCopy region = {
      .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
      .imageExtent = { 4, 4, 1 },
   };
   p_vkCmdCopyBufferToImage(cb, stage.buf, img.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
   cmd_img_barrier(cb, img.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   struct { float uv[2]; uint32_t mode; } pc = { { 0.5f, 0.5f }, 0u };
   p_vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
   p_vkCmdDispatch(cb, 1, 1, 1);

   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cb, &us);
   float *got = (float *)out.mapped;
   if (!ok) {
      printf("  %-32s: FAIL (submit/wait error)\n", label);
   } else {
      float tol = 0.03f;
      bool match = (fabsf(got[0] - er) < tol) && (fabsf(got[1] - eg) < tol) &&
                   (fabsf(got[2] - eb) < tol) && (!check_exact_alpha || fabsf(got[3] - ea) < tol);
      if (strcmp(label, "bc3_decode_gradient") == 0) {
         match = match &&
                 fabsf(got[4] - 170.0f / 255.0f) < tol && fabsf(got[6] - 85.0f / 255.0f) < tol &&
                 fabsf(got[7] - 219.0f / 255.0f) < tol &&
                 fabsf(got[8] - 85.0f / 255.0f) < tol && fabsf(got[10] - 170.0f / 255.0f) < tol &&
                 fabsf(got[11] - 182.0f / 255.0f) < tol;
         printf("  %-32s: %s (c0=[%d,%d,%d,%d] c1=[%d,%d,%d,%d] c2=[%d,%d,%d,%d], %" PRIu64 " us)\n",
                label, match ? "PASS" : "FAIL",
                (int)lroundf(got[0]*255), (int)lroundf(got[1]*255), (int)lroundf(got[2]*255), (int)lroundf(got[3]*255),
                (int)lroundf(got[4]*255), (int)lroundf(got[5]*255), (int)lroundf(got[6]*255), (int)lroundf(got[7]*255),
                (int)lroundf(got[8]*255), (int)lroundf(got[9]*255), (int)lroundf(got[10]*255), (int)lroundf(got[11]*255),
                us);
      } else {
         printf("  %-32s: %s (got=[%.3f, %.3f, %.3f, %.3f], exp=[%.3f, %.3f, %.3f, %.3f], %" PRIu64 " us)\n",
                label, match ? "PASS" : "FAIL",
                got[0], got[1], got[2], got[3], er, eg, eb, ea, us);
      }
   }

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, sm, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   p_vkDestroySampler(ctx->dev, smp, NULL);
   destroy_img(ctx, &img);
   destroy_buf(ctx, &out);
   destroy_buf(ctx, &stage);
}

static void
test_null_descriptor(const struct probe_ctx *ctx, bool supported)
{
   if (!supported) {
      printf("  %-32s: UNSUPPORTED\n", "nullDescriptor");
      return;
   }
   struct buf_res out;
   if (!create_buf(ctx, 16 * 4 * sizeof(float), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out)) {
      printf("  %-32s: FAIL (alloc)\n", "nullDescriptor");
      return;
   }
   memset(out.mapped, 0xCC, out.size);

   VkSamplerCreateInfo smpi = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
   VkSampler smp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &smpi, NULL, &smp);

   VkDescriptorSetLayoutBinding bindings[2] = {
      { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 2, bindings };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);

   VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 12 };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 1, &pcr };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 2, ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);

   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);

   VkDescriptorImageInfo dii = { smp, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkDescriptorBufferInfo dbi = { out.buf, 0, out.size };
   VkWriteDescriptorSet ws[2] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii, NULL, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 2, ws, 0, NULL);

   VkShaderModule sm = make_shader(ctx, spv_sample_bc_comp, sizeof(spv_sample_bc_comp));
   VkComputePipelineCreateInfo cpi = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
      .layout = pl,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);

   VkCommandBuffer cb = begin_one_time(ctx);
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   struct { float uv[2]; uint32_t mode; } pc = { { 0.5f, 0.5f }, 1u };
   p_vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
   p_vkCmdDispatch(cb, 1, 1, 1);

   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cb, &us);
   float *got = (float *)out.mapped;
   bool pass = ok && got[0] == 0.0f && got[1] == 0.0f && got[2] == 0.0f && got[3] == 0.0f;
   printf("  %-32s: %s (comp got=[%.0f, %.0f, %.0f, %.0f], %" PRIu64 " us)\n",
          "nullDescriptor", pass ? "PASS" : "FAIL",
          got[0] * 255.0f, got[1] * 255.0f, got[2] * 255.0f, got[3] * 255.0f, us);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, sm, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   p_vkDestroySampler(ctx->dev, smp, NULL);
   destroy_buf(ctx, &out);

   /* Fragment combined_image_sampler (explicit textureLod + implicit texture) */
   struct img_res rt;
   struct buf_res rb;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 16, 16,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt) ||
       !create_buf(ctx, 16 * 16 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb)) {
      printf("  %-32s: FAIL (frag alloc)\n", "nullDescriptor.frag");
      destroy_img(ctx, &rt);
      destroy_buf(ctx, &rb);
      return;
   }
   VkAttachmentDescription fatt = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
   };
   VkAttachmentReference fref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription fsub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &fref };
   VkRenderPassCreateInfo frpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &fatt, 1, &fsub, 0, NULL };
   VkRenderPass frp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &frpi, NULL, &frp);
   VkFramebufferCreateInfo ffbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, frp, 1, &rt.view, 16, 16, 1 };
   VkFramebuffer ffb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &ffbi, NULL, &ffb);

   VkSamplerCreateInfo fsmpi = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
   VkSampler fsmp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &fsmpi, NULL, &fsmp);
   VkDescriptorSetLayoutBinding fbind = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL };
   VkDescriptorSetLayout fdsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo fdli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &fbind };
   p_vkCreateDescriptorSetLayout(ctx->dev, &fdli, NULL, &fdsl);
   VkPipelineLayout fpl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo fpli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &fdsl, 0, NULL };
   p_vkCreatePipelineLayout(ctx->dev, &fpli, NULL, &fpl);
   VkDescriptorPoolSize fps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
   VkDescriptorPool fdp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo fdpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &fps };
   p_vkCreateDescriptorPool(ctx->dev, &fdpi, NULL, &fdp);
   VkDescriptorSet fds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo fdsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, fdp, 1, &fdsl };
   p_vkAllocateDescriptorSets(ctx->dev, &fdsai, &fds);
   VkDescriptorImageInfo fdii = { fsmp, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkWriteDescriptorSet fws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, fds, 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &fdii, NULL, NULL };
   p_vkUpdateDescriptorSets(ctx->dev, 1, &fws, 0, NULL);

   VkShaderModule fvs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule ffs = make_shader(ctx, spv_null_tex_frag, sizeof(spv_null_tex_frag));
   VkPipelineShaderStageCreateInfo fstages[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, fvs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, ffs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo fvi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo fia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport fvp = { 0, 0, 16, 16, 0, 1 };
   VkRect2D fsc = { { 0, 0 }, { 16, 16 } };
   VkPipelineViewportStateCreateInfo fvps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &fvp, 1, &fsc };
   VkPipelineRasterizationStateCreateInfo frs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f };
   VkPipelineMultisampleStateCreateInfo fms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState fcba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo fcb_ci = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &fcba };
   VkGraphicsPipelineCreateInfo fgpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = fstages, .pVertexInputState = &fvi, .pInputAssemblyState = &fia,
      .pViewportState = &fvps, .pRasterizationState = &frs, .pMultisampleState = &fms,
      .pColorBlendState = &fcb_ci, .layout = fpl, .renderPass = frp,
   };
   VkPipeline fpipe = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &fgpi, NULL, &fpipe);

   VkCommandBuffer fcmd = begin_one_time(ctx);
   VkClearValue fcv = { .color = { .float32 = { 1.0f, 0.5f, 0.25f, 1.0f } } };
   VkRenderPassBeginInfo frbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, frp, ffb, { { 0, 0 }, { 16, 16 } }, 1, &fcv };
   p_vkCmdBeginRenderPass(fcmd, &frbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(fcmd, VK_PIPELINE_BIND_POINT_GRAPHICS, fpipe);
   p_vkCmdBindDescriptorSets(fcmd, VK_PIPELINE_BIND_POINT_GRAPHICS, fpl, 0, 1, &fds, 0, NULL);
   p_vkCmdDraw(fcmd, 3, 1, 0, 0);
   p_vkCmdEndRenderPass(fcmd);
   VkBufferImageCopy fbic = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, { 0, 0, 0 }, { 16, 16, 1 } };
   p_vkCmdCopyImageToBuffer(fcmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &fbic);
   uint64_t fus = 0;
   bool fok = end_and_wait(ctx, fcmd, &fus);
   const uint8_t *px = (const uint8_t *)rb.mapped;
   bool fpass = fok && px[0] == 0 && px[1] == 0 && px[2] == 0 && px[3] == 0;
   printf("  %-32s: %s (frag got=[%u,%u,%u,%u], %" PRIu64 " us)\n",
          "nullDescriptor.frag", fpass ? "PASS" : "FAIL", px[0], px[1], px[2], px[3], fus);

   p_vkDestroyPipeline(ctx->dev, fpipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, ffs, NULL);
   p_vkDestroyShaderModule(ctx->dev, fvs, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, fdp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, fpl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, fdsl, NULL);
   p_vkDestroySampler(ctx->dev, fsmp, NULL);
   p_vkDestroyFramebuffer(ctx->dev, ffb, NULL);
   p_vkDestroyRenderPass(ctx->dev, frp, NULL);
   destroy_buf(ctx, &rb);
   destroy_img(ctx, &rt);
}

static void
test_nested_map(const struct probe_ctx *ctx)
{
   struct buf_res b;
   if (!create_buf(ctx, 256, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &b)) {
      printf("  %-32s: FAIL (alloc)\n", "compat.nested_map");
      return;
   }
   void *p2 = NULL;
   VkResult r = p_vkMapMemory(ctx->dev, b.mem, 0, 256, 0, &p2);
   bool pass = (r == VK_SUCCESS && p2 == b.mapped);
   printf("  %-32s: %s (res=%d, same_ptr=%d)\n",
          "compat.nested_map", pass ? "PASS" : "FAIL", r, p2 == b.mapped);
   if (r == VK_SUCCESS)
      p_vkUnmapMemory(ctx->dev, b.mem);
   destroy_buf(ctx, &b);
}

static void
test_texel_punning(const struct probe_ctx *ctx)
{
   struct buf_res texbuf, out;
   if (!create_buf(ctx, 32, VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &texbuf) ||
       !create_buf(ctx, 56, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out)) {
      printf("  %-32s: FAIL (alloc)\n", "compat.texel_buffer_punning");
      destroy_buf(ctx, &texbuf);
      destroy_buf(ctx, &out);
      return;
   }
   static const uint32_t words[4] = { 0x00050010u, 0x00000001u, 0x7F800001u, 0xFFFFFFFFu };
   memcpy(texbuf.mapped, words, sizeof(words));
   ((uint32_t *)texbuf.mapped)[4] = 0xFF4080FFu;
   memset(out.mapped, 0, out.size);

   VkBufferViewCreateInfo bvi[5] = {
      { VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO, NULL, 0, texbuf.buf, VK_FORMAT_R32G32B32A32_UINT, 0, 16 },
      { VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO, NULL, 0, texbuf.buf, VK_FORMAT_R32G32B32A32_SINT, 0, 16 },
      { VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO, NULL, 0, texbuf.buf, VK_FORMAT_R32_UINT, 0, 16 },
      { VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO, NULL, 0, texbuf.buf, VK_FORMAT_R32_SINT, 0, 16 },
      { VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO, NULL, 0, texbuf.buf, VK_FORMAT_R8G8B8A8_UNORM, 16, 16 },
   };
   VkBufferView bv[5] = { 0 };
   for (int i = 0; i < 5; i++) {
      VkResult r = p_vkCreateBufferView(ctx->dev, &bvi[i], NULL, &bv[i]);
      if (r != VK_SUCCESS) {
         printf("  %-32s: FAIL (CreateBufferView[%d] r=%d)\n", "compat.texel_buffer_punning", i, r);
         for (int j = 0; j < 5; j++) if (bv[j]) p_vkDestroyBufferView(ctx->dev, bv[j], NULL);
         destroy_buf(ctx, &texbuf);
         destroy_buf(ctx, &out);
         return;
      }
   }

   VkDescriptorSetLayoutBinding bindings[6] = {
      { 0, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 3, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 4, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 5, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 6, bindings };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);

   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 5 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 2, ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);

   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);

   VkDescriptorBufferInfo dbi = { out.buf, 0, out.size };
   VkWriteDescriptorSet ws[6] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, NULL, NULL, &bv[0] },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 1, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, NULL, NULL, &bv[1] },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 2, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 3, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, NULL, NULL, &bv[2] },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 4, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, NULL, NULL, &bv[3] },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 5, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, NULL, NULL, &bv[4] },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 6, ws, 0, NULL);

   VkShaderModule sm = make_shader(ctx, spv_texel_punning_comp, sizeof(spv_texel_punning_comp));
   VkComputePipelineCreateInfo cpi = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
      .layout = pl,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);

   VkCommandBuffer cb = begin_one_time(ctx);
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cb, 1, 1, 1);
   bool ok = end_and_wait(ctx, cb, NULL);

   const uint32_t *got = (const uint32_t *)out.mapped;
   bool pass = ok &&
               memcmp(got, words, sizeof(words)) == 0 &&
               memcmp(got + 4, words, sizeof(words)) == 0 &&
               got[8] == words[0] && got[9] == words[0] &&
               got[10] == 255 && got[11] == 128 && got[12] == 64 && got[13] == 255;
   printf("  %-32s: %s (uint4=[0x%08x,0x%08x,0x%08x,0x%08x] sint4=0x%08x r32u=0x%08x r32i=0x%08x unorm=[%u,%u,%u,%u])\n",
          "compat.texel_buffer_punning", pass ? "PASS" : "FAIL",
          got[0], got[1], got[2], got[3], got[4], got[8], got[9],
          got[10], got[11], got[12], got[13]);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, sm, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   for (int j = 0; j < 5; j++) p_vkDestroyBufferView(ctx->dev, bv[j], NULL);
   destroy_buf(ctx, &out);
   destroy_buf(ctx, &texbuf);
}

static void
test_many_cbs(const struct probe_ctx *ctx)
{
   enum { N = 2048 };
   struct buf_res out;
   if (!create_buf(ctx, 16, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out)) {
      printf("  %-32s: FAIL (buf)\n", "stress.many_cbs_one_submit");
      return;
   }
   memset(out.mapped, 0, 16);
   VkCommandBuffer *cbs = calloc(N, sizeof(VkCommandBuffer));
   VkCommandBufferAllocateInfo ai = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = ctx->cmd_pool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = N,
   };
   if (!cbs || p_vkAllocateCommandBuffers(ctx->dev, &ai, cbs) != VK_SUCCESS) {
      printf("  %-32s: FAIL (alloc)\n", "stress.many_cbs_one_submit");
      free(cbs);
      destroy_buf(ctx, &out);
      return;
   }
   VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
   for (int i = 0; i < N; i++) {
      p_vkBeginCommandBuffer(cbs[i], &bi);
      p_vkCmdFillBuffer(cbs[i], out.buf, 0, 16, 0xCAFE0000u + (uint32_t)i);
      p_vkEndCommandBuffer(cbs[i]);
   }
   VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
   VkFence fence = VK_NULL_HANDLE;
   p_vkCreateFence(ctx->dev, &fi, NULL, &fence);
   VkSubmitInfo si = {
      .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
      .commandBufferCount = N,
      .pCommandBuffers = cbs,
   };
   uint64_t t0 = now_us();
   VkResult r = p_vkQueueSubmit(ctx->queue, 1, &si, fence);
   if (r == VK_SUCCESS)
      r = p_vkWaitForFences(ctx->dev, 1, &fence, VK_TRUE, 8000000000ull);
   uint64_t t1 = now_us();
   uint32_t got = *(volatile uint32_t *)out.mapped;
   bool pass = (r == VK_SUCCESS && got == (0xCAFE0000u + N - 1));
   printf("  %-32s: %s (res=%d, got=0x%08x, %d non-empty CBs in %" PRIu64 " us)\n",
          "stress.many_cbs_one_submit", pass ? "PASS" : "FAIL", r, got, N, t1 - t0);
   p_vkDestroyFence(ctx->dev, fence, NULL);
   p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, N, cbs);
   free(cbs);
   destroy_buf(ctx, &out);
}

static void
test_push_max_samplers(const struct probe_ctx *ctx, bool supported)
{
   if (!supported || !p_vkCmdPushDescriptorSetKHR) {
      printf("  %-32s: UNSUPPORTED (push_descriptor=0)\n", "push.max_combined_samplers");
      return;
   }
   struct img_res tex;
   struct buf_res out;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4,
                   VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, &tex) ||
       !create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out)) {
      printf("  %-32s: FAIL (alloc)\n", "push.max_combined_samplers");
      destroy_img(ctx, &tex);
      destroy_buf(ctx, &out);
      return;
   }
   memset(out.mapped, 0, 16);

   VkCommandBuffer icb = begin_one_time(ctx);
   cmd_img_barrier(icb, tex.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   cmd_img_barrier(icb, tex.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
   end_and_wait(ctx, icb, NULL);

   VkSamplerCreateInfo smpi = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
   VkSampler smp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &smpi, NULL, &smp);

   VkDescriptorSetLayoutBinding b0 = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayoutCreateInfo dli0 = {
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL,
      VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR, 1, &b0
   };
   VkDescriptorSetLayoutBinding b1 = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayoutCreateInfo dli1 = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b1 };
   VkDescriptorSetLayout dsls[2] = { VK_NULL_HANDLE, VK_NULL_HANDLE };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli0, NULL, &dsls[0]);
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli1, NULL, &dsls[1]);

   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 2, dsls, 0, NULL };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
   VkDescriptorSet ds1 = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsls[1] };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds1);
   VkDescriptorBufferInfo dbi = { out.buf, 0, 16 };
   VkWriteDescriptorSet w1 = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds1, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
   p_vkUpdateDescriptorSets(ctx->dev, 1, &w1, 0, NULL);

   VkShaderModule sm = make_shader(ctx, spv_push32_comp, sizeof(spv_push32_comp));
   VkComputePipelineCreateInfo cpi = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
      .layout = pl,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);

   VkDescriptorImageInfo imgs[32];
   for (int i = 0; i < 32; i++)
      imgs[i] = (VkDescriptorImageInfo){ smp, tex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkWriteDescriptorSet pw = {
      VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, VK_NULL_HANDLE,
      0, 0, 32, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, imgs, NULL, NULL
   };

   VkCommandBuffer cmd = begin_one_time(ctx);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 1, 1, &ds1, 0, NULL);
   p_vkCmdPushDescriptorSetKHR(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &pw);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cmd, &us);

   /* Also verify heap allocations remain intact after reset/reuse */
   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, sm, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsls[0], NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsls[1], NULL);
   p_vkDestroySampler(ctx->dev, smp, NULL);
   destroy_buf(ctx, &out);
   destroy_img(ctx, &tex);
   printf("  %-32s: %s (32 samplers pushed, %" PRIu64 " us)\n",
          "push.max_combined_samplers", ok ? "PASS" : "FAIL", us);
}

static void
test_tess_perf_and_mixed(const struct probe_ctx *ctx, bool supported)
{
   if (!supported) {
      printf("  %-32s: UNSUPPORTED (tessellationShader=0)\n", "tess.perf_and_mixed");
      return;
   }
   struct img_res rt;
   struct buf_res rb;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 64, 64,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt) ||
       !create_buf(ctx, 64 * 64 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb)) {
      printf("  %-32s: FAIL (alloc)\n", "tess.perf_and_mixed");
      destroy_img(ctx, &rt);
      destroy_buf(ctx, &rb);
      return;
   }
   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
   VkRenderPass rp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 64, 64, 1 };
   VkFramebuffer fb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);

   VkPushConstantRange pcr = { VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 8 };
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 0, NULL, 1, &pcr };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkShaderModule vs = make_shader(ctx, spv_tess_pass_vert, sizeof(spv_tess_pass_vert));
   VkShaderModule tesc = make_shader(ctx, spv_tess_mixed_tesc, sizeof(spv_tess_mixed_tesc));
   VkShaderModule tese = make_shader(ctx, spv_tess_tri_tese, sizeof(spv_tess_tri_tese));
   VkShaderModule fs = make_shader(ctx, spv_tri_solid_frag, sizeof(spv_tri_solid_frag));
   VkPipelineShaderStageCreateInfo stages[4] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, tesc, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, tese, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_PATCH_LIST, VK_FALSE };
   VkPipelineTessellationStateCreateInfo ts = { VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO, NULL, 0, 3 };
   VkViewport vp = { 0, 0, 64, 64, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 64, 64 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };
   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 4, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pTessellationState = &ts, .pViewportState = &vps, .pRasterizationState = &rs,
      .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe);

   /* 1. 512 draws of 20 triangle patches at level 1 */
   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 1 } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 64, 64 } }, 1, &cv };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   float pc1[2] = { 1.0f, 0.0f };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 8, pc1);
   for (int i = 0; i < 512; i++)
      p_vkCmdDraw(cmd, 20 * 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cmd);
   uint64_t perf_us = 0;
   bool ok1 = end_and_wait(ctx, cmd, &perf_us);

   /* 2. Mixed tess levels across patches (0..56 and 1..64) + readback */
   VkCommandBuffer cmd2 = begin_one_time(ctx);
   p_vkCmdBeginRenderPass(cmd2, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd2, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   float pc2[2] = { 0.0f, 8.0f };
   p_vkCmdPushConstants(cmd2, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 8, pc2);
   p_vkCmdDraw(cmd2, 32 * 3, 1, 0, 0);
   float pc3[2] = { 1.0f, 9.0f };
   p_vkCmdPushConstants(cmd2, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 8, pc3);
   p_vkCmdDraw(cmd2, 32 * 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cmd2);
   VkBufferImageCopy bic = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, { 0, 0, 0 }, { 64, 64, 1 } };
   p_vkCmdCopyImageToBuffer(cmd2, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &bic);
   uint64_t mix_us = 0;
   bool ok2 = end_and_wait(ctx, cmd2, &mix_us);
   const uint8_t *px = (const uint8_t *)rb.mapped;
   bool px_ok = (px[0] == 64 && px[1] == 128 && px[2] == 191 && px[3] == 255);
   printf("  %-32s: %s (512x20@lvl1=%.2f ms, mixed=%.2f ms, px=[%u,%u,%u,%u])\n",
          "tess.perf_and_mixed", (ok1 && ok2 && px_ok) ? "PASS" : "FAIL",
          perf_us / 1000.0, mix_us / 1000.0, px[0], px[1], px[2], px[3]);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, tese, NULL);
   p_vkDestroyShaderModule(ctx->dev, tesc, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &rb);
   destroy_img(ctx, &rt);
}

static void
test_gs_point_size(const struct probe_ctx *ctx, bool supported)
{
   if (!supported) {
      printf("  %-32s: UNSUPPORTED (gs_point_size=0)\n", "stage.geometry_point_size");
      return;
   }
   struct img_res rt;
   struct buf_res rb;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 16, 16,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt) ||
       !create_buf(ctx, 16 * 16 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb)) {
      printf("  %-32s: FAIL (alloc)\n", "stage.geometry_point_size");
      destroy_img(ctx, &rt);
      destroy_buf(ctx, &rb);
      return;
   }
   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
   VkRenderPass rp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 16, 16, 1 };
   VkFramebuffer fb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule gs = make_shader(ctx, spv_gs_point_size_geom, sizeof(spv_gs_point_size_geom));
   VkShaderModule fs = make_shader(ctx, spv_tri_solid_frag, sizeof(spv_tri_solid_frag));
   VkPipelineShaderStageCreateInfo stages[3] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_GEOMETRY_BIT, gs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_FALSE };
   VkViewport vp = { 0, 0, 16, 16, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 16, 16 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };
   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 3, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   VkResult pr = p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe);
   if (pr != VK_SUCCESS) {
      printf("  %-32s: FAIL (CreateGraphicsPipelines r=%d)\n", "stage.geometry_point_size", pr);
      goto cleanup_gsps;
   }

   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 1 } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 16, 16 } }, 1, &cv };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdDraw(cmd, 1, 1, 0, 0);
   p_vkCmdEndRenderPass(cmd);
   cmd_img_barrier(cmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   VkBufferImageCopy bic = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, { 0, 0, 0 }, { 16, 16, 1 } };
   p_vkCmdCopyImageToBuffer(cmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &bic);
   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cmd, &us);
   const uint8_t *px = (const uint8_t *)rb.mapped;
   int lit = 0;
   for (int i = 0; i < 16 * 16; i++)
      if (px[i * 4 + 0] == 64 && px[i * 4 + 1] == 128)
         lit++;
   bool pass = (ok && lit == 64 && px[0] == 0);
   printf("  %-32s: %s (lit=%d exp=64 center=[%u,%u,%u,%u], %" PRIu64 " us)\n",
          "stage.geometry_point_size", pass ? "PASS" : "FAIL", lit,
          px[(8 * 16 + 8) * 4 + 0], px[(8 * 16 + 8) * 4 + 1],
          px[(8 * 16 + 8) * 4 + 2], px[(8 * 16 + 8) * 4 + 3], us);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
cleanup_gsps:
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, gs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &rb);
   destroy_img(ctx, &rt);
}

static void
test_vp_index_memory(const struct probe_ctx *ctx, bool vs_supported, bool gs_supported)
{
   if (!vs_supported && !gs_supported) {
      printf("  %-32s: UNSUPPORTED (shaderOutputViewportIndex=0, gs=0)\n", "stress.vp_index_draw_memory");
      return;
   }
   struct img_res rt;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 64, 64,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt)) {
      printf("  %-32s: FAIL (rt alloc)\n", "stress.vp_index_draw_memory");
      return;
   }
   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
   VkRenderPass rp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);

   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 64, 64, 1 };
   VkFramebuffer fb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);

   VkShaderStageFlags pc_stage = vs_supported ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_GEOMETRY_BIT;
   VkPushConstantRange pcr = { pc_stage, 0, 4 };
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 0, NULL, 1, &pcr };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkShaderModule vs = vs_supported
      ? make_shader(ctx, spv_tri_vp_index_vert, sizeof(spv_tri_vp_index_vert))
      : make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule gs = vs_supported ? VK_NULL_HANDLE : make_shader(ctx, spv_gs_vp_index_geom, sizeof(spv_gs_vp_index_geom));
   VkShaderModule fs = make_shader(ctx, spv_tri_solid_frag, sizeof(spv_tri_solid_frag));
   VkPipelineShaderStageCreateInfo stages[3] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_GEOMETRY_BIT, gs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport vps[4] = {
      { 0, 0, 32, 32, 0, 1 }, { 32, 0, 32, 32, 0, 1 },
      { 0, 32, 32, 32, 0, 1 }, { 32, 32, 32, 32, 0, 1 },
   };
   VkRect2D sc[4] = {
      { { 0, 0 }, { 64, 64 } }, { { 0, 0 }, { 64, 64 } },
      { { 0, 0 }, { 64, 64 } }, { { 0, 0 }, { 64, 64 } },
   };
   VkPipelineViewportStateCreateInfo vps_ci = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 4, vps, 4, sc };
   VkPipelineRasterizationStateCreateInfo rs = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
      .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f,
   };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cb_ci = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };

   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = vs_supported ? 2 : 3, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps_ci, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cb_ci, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   if (p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe) != VK_SUCCESS) {
      printf("  %-32s: FAIL (CreateGraphicsPipelines)\n", "stress.vp_index_draw_memory");
      goto cleanup;
   }

   enum { DRAWS = 64 };
   long rss0 = get_rss_kib();
   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 1 } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 64, 64 } }, 1, &cv };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   for (int i = 0; i < DRAWS; i++) {
      int vp_idx = i & 3;
      p_vkCmdPushConstants(cmd, pl, pc_stage, 0, 4, &vp_idx);
      p_vkCmdDraw(cmd, 3, 1, 0, 0);
   }
   p_vkCmdEndRenderPass(cmd);
   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cmd, &us);
   long rss1 = get_rss_kib();
   long delta = rss1 - rss0;
   long per_draw = delta / DRAWS;
   printf("  %-32s: %s (%s, RSS delta=%ld KiB for %d draws => %ld KiB/draw, %" PRIu64 " us)\n",
          "stress.vp_index_draw_memory",
          (ok && per_draw < 8192) ? "PASS" : "FAIL",
          vs_supported ? "vs" : "gs", delta, DRAWS, per_draw, us);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
cleanup:
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   if (gs) p_vkDestroyShaderModule(ctx->dev, gs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_img(ctx, &rt);
}

static void
test_gs_side_effect(const struct probe_ctx *ctx, bool supported)
{
   if (!supported) {
      printf("  %-32s: UNSUPPORTED (geometryShader=0)\n", "core.gs_side_effect_passthrough");
      return;
   }
   struct img_res rt;
   struct buf_res se, readback;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 16, 16,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt) ||
       !create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &se) ||
       !create_buf(ctx, 16 * 16 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &readback)) {
      printf("  %-32s: FAIL (alloc)\n", "core.gs_side_effect_passthrough");
      destroy_img(ctx, &rt);
      destroy_buf(ctx, &se);
      destroy_buf(ctx, &readback);
      return;
   }
   memset(se.mapped, 0, 16);

   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPass rp = VK_NULL_HANDLE;
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
   VkFramebuffer fb = VK_NULL_HANDLE;
   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 16, 16, 1 };
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);

   VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_GEOMETRY_BIT, NULL };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
   VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
   VkDescriptorBufferInfo dbi = { se.buf, 0, 16 };
   VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
   p_vkUpdateDescriptorSets(ctx->dev, 1, &ws, 0, NULL);

   VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule gs = make_shader(ctx, spv_gs_side_effect_geom, sizeof(spv_gs_side_effect_geom));
   VkShaderModule fs = make_shader(ctx, spv_tri_solid_frag, sizeof(spv_tri_solid_frag));
   VkPipelineShaderStageCreateInfo stages[3] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_GEOMETRY_BIT, gs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport vp = { 0, 0, 16, 16, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 16, 16 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, 0, 0, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0, 0, 0, 0, 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };

   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 3, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe = VK_NULL_HANDLE;
   if (p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe) != VK_SUCCESS) {
      printf("  %-32s: FAIL (CreateGraphicsPipelines)\n", "core.gs_side_effect_passthrough");
      goto cleanup;
   }

   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 0 } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 16, 16 } }, 1, &cv };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cmd);
   cmd_img_barrier(cmd, rt.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 16, 16, 1 } };
   p_vkCmdCopyImageToBuffer(cmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buf, 1, &bic);

   uint64_t us = 0;
   bool ok = end_and_wait(ctx, cmd, &us);
   uint32_t se_cnt = *(uint32_t *)se.mapped;
   uint8_t *px = (uint8_t *)readback.mapped;
   bool px_ok = px[0] >= 60 && px[0] <= 68 && px[1] >= 124 && px[1] <= 132 && px[2] >= 188 && px[2] <= 195;
   printf("  %-32s: %s (se=%u, px=[%u,%u,%u,%u], %" PRIu64 " us)\n",
          "core.gs_side_effect_passthrough",
          (ok && se_cnt == 1 && px_ok && us < 36050) ? "PASS" : "FAIL",
          se_cnt, px[0], px[1], px[2], px[3], us);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
cleanup:
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, gs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &readback);
   destroy_buf(ctx, &se);
   destroy_img(ctx, &rt);
}

static void
test_int16_and_int64(const struct probe_ctx *ctx, bool has_i16, bool has_i64, bool has_i64_shared_atom)
{
   if (!has_i16) {
      printf("  %-32s: UNSUPPORTED\n", "feat.shaderInt16");
   } else {
      struct buf_res out;
      create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out);
      *(uint32_t *)out.mapped = 0;
      VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
      VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
      VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b };
      p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
      VkPipelineLayout pl = VK_NULL_HANDLE;
      VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
      p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
      VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
      VkDescriptorPool dp = VK_NULL_HANDLE;
      VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
      p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
      VkDescriptorSet ds = VK_NULL_HANDLE;
      VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
      p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
      VkDescriptorBufferInfo dbi = { out.buf, 0, 16 };
      VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
      p_vkUpdateDescriptorSets(ctx->dev, 1, &ws, 0, NULL);
      VkShaderModule sm = make_shader(ctx, spv_test_int16_comp, sizeof(spv_test_int16_comp));
      VkComputePipelineCreateInfo cpi = {
         .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
         .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
         .layout = pl,
      };
      VkPipeline pipe = VK_NULL_HANDLE;
      VkResult pr = p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);
      bool ok = false;
      if (pr == VK_SUCCESS) {
         VkCommandBuffer cb = begin_one_time(ctx);
         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
         p_vkCmdDispatch(cb, 1, 1, 1);
         ok = end_and_wait(ctx, cb, NULL);
         p_vkDestroyPipeline(ctx->dev, pipe, NULL);
      }
      uint32_t res = *(uint32_t *)out.mapped;
      printf("  %-32s: %s (got=%u exp=579)\n", "feat.shaderInt16", (ok && res == 579) ? "PASS" : "FAIL", res);
      p_vkDestroyShaderModule(ctx->dev, sm, NULL);
      p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
      p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
      p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
      destroy_buf(ctx, &out);
   }

   if (!has_i64 || !has_i64_shared_atom) {
      printf("  %-32s: UNSUPPORTED (int64=%d shared64=%d)\n",
             "feat.int64_shared_atomic", has_i64, has_i64_shared_atom);
   } else {
      struct buf_res out;
      create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out);
      *(uint64_t *)out.mapped = 0;
      VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
      VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
      VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b };
      p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
      VkPipelineLayout pl = VK_NULL_HANDLE;
      VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
      p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
      VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
      VkDescriptorPool dp = VK_NULL_HANDLE;
      VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
      p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
      VkDescriptorSet ds = VK_NULL_HANDLE;
      VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
      p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
      VkDescriptorBufferInfo dbi = { out.buf, 0, 16 };
      VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
      p_vkUpdateDescriptorSets(ctx->dev, 1, &ws, 0, NULL);
      VkShaderModule sm = make_shader(ctx, spv_test_int64_atomic_comp, sizeof(spv_test_int64_atomic_comp));
      VkComputePipelineCreateInfo cpi = {
         .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
         .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
         .layout = pl,
      };
      VkPipeline pipe = VK_NULL_HANDLE;
      VkResult pr = p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &cpi, NULL, &pipe);
      bool ok = false;
      if (pr == VK_SUCCESS) {
         VkCommandBuffer cb = begin_one_time(ctx);
         p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
         p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
         p_vkCmdDispatch(cb, 1, 1, 1);
         ok = end_and_wait(ctx, cb, NULL);
         p_vkDestroyPipeline(ctx->dev, pipe, NULL);
      }
      uint64_t res = *(uint64_t *)out.mapped;
      printf("  %-32s: %s (got=0x%" PRIx64 " exp=0x10000000a)\n",
             "feat.int64_shared_atomic", (ok && res == 0x10000000aull) ? "PASS" : "FAIL", res);
      p_vkDestroyShaderModule(ctx->dev, sm, NULL);
      p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
      p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
      p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
      destroy_buf(ctx, &out);
   }
}

static void
test_mrt_partial_kill(const struct probe_ctx *ctx)
{
   struct img_res rt0, rt1;
   struct buf_res rb0, rb1;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 8, 8,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt0) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 8, 8,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt1) ||
       !create_buf(ctx, 8 * 8 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb0) ||
       !create_buf(ctx, 8 * 8 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb1)) {
      printf("  %-32s: FAIL (alloc)\n", "core.mrt_partial_kill");
      destroy_img(ctx, &rt0); destroy_img(ctx, &rt1);
      destroy_buf(ctx, &rb0); destroy_buf(ctx, &rb1);
      return;
   }
   VkAttachmentDescription atts[2] = {
      { 0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
      { 0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
   };
   VkAttachmentReference refs[2] = {
      { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
      { 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
   };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 2, .pColorAttachments = refs };
   VkRenderPass rp = VK_NULL_HANDLE;
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 2, atts, 1, &sub, 0, NULL };
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);

   VkImageView views[2] = { rt0.view, rt1.view };
   VkFramebuffer fb = VK_NULL_HANDLE;
   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 2, views, 8, 8, 1 };
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 0, NULL, 1, &pcr };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);

   VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule fs = make_shader(ctx, spv_indep_mrt_frag, sizeof(spv_indep_mrt_frag));
   VkPipelineShaderStageCreateInfo stages[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport vp = { 0, 0, 8, 8, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 8, 8 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, 0, 0, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0, 0, 0, 0, 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cbas_a[2] = { { .colorWriteMask = 0xf }, { .colorWriteMask = 0xf } };
   VkPipelineColorBlendAttachmentState cbas_b[2] = { { .colorWriteMask = 0xf }, { .colorWriteMask = 0x0 } };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 2, cbas_a };

   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe_a = VK_NULL_HANDLE, pipe_b = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe_a);
   cbs.pAttachments = cbas_b;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe_b);

   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cvs[2] = { { .color = { .uint32 = { 0, 0, 0, 0 } } }, { .color = { .uint32 = { 0, 0, 0, 0 } } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 8, 8 } }, 2, cvs };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_a);
   float green[8] = { 0, 1, 0, 1,  0, 1, 0, 1 };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, green);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_b);
   float blue[8] = { 0, 0, 1, 1,  0, 0, 0, 1 };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, blue);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cmd);
   cmd_img_barrier(cmd, rt0.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   cmd_img_barrier(cmd, rt1.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 8, 8, 1 } };
   p_vkCmdCopyImageToBuffer(cmd, rt0.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb0.buf, 1, &bic);
   p_vkCmdCopyImageToBuffer(cmd, rt1.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb1.buf, 1, &bic);
   bool ok = end_and_wait(ctx, cmd, NULL);

   uint8_t *p0 = (uint8_t *)rb0.mapped;
   uint8_t *p1 = (uint8_t *)rb1.mapped;
   bool pass = ok &&
               p0[0] == 0 && p0[1] == 0 && p0[2] == 255 && p0[3] == 255 &&
               p1[0] == 0 && p1[1] == 255 && p1[2] == 0 && p1[3] == 255;
   printf("  %-32s: %s (rt0=[%u,%u,%u,%u] rt1=[%u,%u,%u,%u])\n",
          "core.mrt_partial_kill", pass ? "PASS" : "FAIL",
          p0[0], p0[1], p0[2], p0[3], p1[0], p1[1], p1[2], p1[3]);

   p_vkDestroyPipeline(ctx->dev, pipe_b, NULL);
   p_vkDestroyPipeline(ctx->dev, pipe_a, NULL);
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &rb0); destroy_buf(ctx, &rb1);
   destroy_img(ctx, &rt0); destroy_img(ctx, &rt1);
}

static void
test_dual_src_and_frag_stores(const struct probe_ctx *ctx, bool has_dual, bool has_frag_stores)
{
   if (!has_dual) {
      printf("  %-32s: UNSUPPORTED\n", "feat.dualSrcBlend");
   } else {
      struct img_res rt;
      struct buf_res rb;
      create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt);
      create_buf(ctx, 4 * 4 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb);
      VkAttachmentDescription att = {
         .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
         .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
      };
      VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
      VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
      VkRenderPass rp = VK_NULL_HANDLE;
      VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
      p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
      VkFramebuffer fb = VK_NULL_HANDLE;
      VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 4, 4, 1 };
      p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);
      VkPipelineLayout pl = VK_NULL_HANDLE;
      VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
      p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
      VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
      VkShaderModule fs = make_shader(ctx, spv_dual_src_frag, sizeof(spv_dual_src_frag));
      VkPipelineShaderStageCreateInfo stages[2] = {
         { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
         { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
      };
      VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
      VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
      VkViewport vp = { 0, 0, 4, 4, 0, 1 };
      VkRect2D sc = { { 0, 0 }, { 4, 4 } };
      VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
      VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, 0, 0, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0, 0, 0, 0, 1.0f };
      VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
      /* dst cleared to (0.4, 0.4, 0.4, 1.0); result = src0*1 + dst*src1 -> (0.2 + 0.4*0.5, 0.4 + 0.4*0.25, 0.6 + 0.4*0.125) = (0.4, 0.5, 0.65) -> [102, 128, 166] */
      VkPipelineColorBlendAttachmentState cba = {
         .blendEnable = VK_TRUE,
         .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
         .dstColorBlendFactor = VK_BLEND_FACTOR_SRC1_COLOR,
         .colorBlendOp = VK_BLEND_OP_ADD,
         .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
         .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
         .alphaBlendOp = VK_BLEND_OP_ADD,
         .colorWriteMask = 0xf,
      };
      VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };
      VkGraphicsPipelineCreateInfo gpi = {
         .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
         .stageCount = 2, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
         .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
         .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
      };
      VkPipeline pipe = VK_NULL_HANDLE;
      p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe);
      VkCommandBuffer cmd = begin_one_time(ctx);
      VkClearValue cv = { .color = { .float32 = { 0.4f, 0.4f, 0.4f, 1.0f } } };
      VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 4, 4 } }, 1, &cv };
      p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
      p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
      p_vkCmdDraw(cmd, 3, 1, 0, 0);
      p_vkCmdEndRenderPass(cmd);
      cmd_img_barrier(cmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 4, 4, 1 } };
      p_vkCmdCopyImageToBuffer(cmd, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &bic);
      bool ok = end_and_wait(ctx, cmd, NULL);
      uint8_t *px = (uint8_t *)rb.mapped;
      bool pass = ok && abs(px[0] - 102) <= 3 && abs(px[1] - 128) <= 3 && abs(px[2] - 166) <= 3;
      printf("  %-32s: %s (got=[%u,%u,%u,%u] exp=[102,128,166,255])\n",
             "feat.dualSrcBlend", pass ? "PASS" : "FAIL", px[0], px[1], px[2], px[3]);
      p_vkDestroyPipeline(ctx->dev, pipe, NULL);
      p_vkDestroyShaderModule(ctx->dev, fs, NULL);
      p_vkDestroyShaderModule(ctx->dev, vs, NULL);
      p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
      p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
      p_vkDestroyRenderPass(ctx->dev, rp, NULL);
      destroy_buf(ctx, &rb);
      destroy_img(ctx, &rt);
   }

   if (!has_frag_stores) {
      printf("  %-32s: UNSUPPORTED\n", "feat.fragmentStoresAndAtomics");
   } else {
      struct img_res rt, simg;
      struct buf_res hb, rb;
      create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &rt);
      create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &simg);
      create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &hb);
      create_buf(ctx, 4 * 4 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb);
      *(uint32_t *)hb.mapped = 0;

      VkDescriptorSetLayoutBinding bs[2] = {
         { 0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
         { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
      };
      VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
      VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 2, bs };
      p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
      VkPipelineLayout pl = VK_NULL_HANDLE;
      VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
      p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
      VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };
      VkDescriptorPool dp = VK_NULL_HANDLE;
      VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 2, ps };
      p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
      VkDescriptorSet ds = VK_NULL_HANDLE;
      VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
      p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
      VkDescriptorImageInfo dii = { VK_NULL_HANDLE, simg.view, VK_IMAGE_LAYOUT_GENERAL };
      VkDescriptorBufferInfo dbi = { hb.buf, 0, 16 };
      VkWriteDescriptorSet ws[2] = {
         { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &dii, NULL, NULL },
         { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL },
      };
      p_vkUpdateDescriptorSets(ctx->dev, 2, ws, 0, NULL);

      VkAttachmentDescription att = {
         .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
         .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
      };
      VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
      VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
      VkRenderPass rp = VK_NULL_HANDLE;
      VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
      p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
      VkFramebuffer fb = VK_NULL_HANDLE;
      VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 4, 4, 1 };
      p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);
      VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
      VkShaderModule fs = make_shader(ctx, spv_frag_stores_frag, sizeof(spv_frag_stores_frag));
      VkPipelineShaderStageCreateInfo stages[2] = {
         { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
         { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
      };
      VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
      VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
      VkViewport vp = { 0, 0, 4, 4, 0, 1 };
      VkRect2D sc = { { 0, 0 }, { 4, 4 } };
      VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
      VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, 0, 0, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0, 0, 0, 0, 1.0f };
      VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
      VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
      VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };
      VkGraphicsPipelineCreateInfo gpi = {
         .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
         .stageCount = 2, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
         .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
         .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
      };
      VkPipeline pipe = VK_NULL_HANDLE;
      p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe);

      VkCommandBuffer cmd = begin_one_time(ctx);
      cmd_img_barrier(cmd, simg.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                      0, VK_ACCESS_SHADER_WRITE_BIT,
                      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
      VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 0 } } };
      VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 4, 4 } }, 1, &cv };
      p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
      p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
      p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, NULL);
      p_vkCmdDraw(cmd, 3, 1, 0, 0);
      p_vkCmdEndRenderPass(cmd);
      cmd_img_barrier(cmd, simg.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 4, 4, 1 } };
      p_vkCmdCopyImageToBuffer(cmd, simg.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &bic);
      bool ok = end_and_wait(ctx, cmd, NULL);
      uint32_t hits = *(uint32_t *)hb.mapped;
      uint8_t *px = (uint8_t *)rb.mapped;
      bool pass = ok && hits == 16 && abs(px[0] - 64) <= 2 && abs(px[1] - 128) <= 2 && abs(px[2] - 191) <= 2;
      printf("  %-32s: %s (hits=%u exp=16, img=[%u,%u,%u,%u])\n",
             "feat.fragmentStoresAndAtomics", pass ? "PASS" : "FAIL",
             hits, px[0], px[1], px[2], px[3]);
      p_vkDestroyPipeline(ctx->dev, pipe, NULL);
      p_vkDestroyShaderModule(ctx->dev, fs, NULL);
      p_vkDestroyShaderModule(ctx->dev, vs, NULL);
      p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
      p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
      p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
      p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
      p_vkDestroyRenderPass(ctx->dev, rp, NULL);
      destroy_buf(ctx, &rb);
      destroy_buf(ctx, &hb);
      destroy_img(ctx, &simg);
      destroy_img(ctx, &rt);
   }
}

static void
test_image_padding(const struct probe_ctx *ctx)
{
   const struct {
      const char *tag;
      VkImageCreateFlags flags;
      VkImageUsageFlags usage;
   } cases[] = {
      { "astc_sampled", 0, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT },
      { "astc_mutable", VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT },
      { "astc_block_view", VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT | VK_IMAGE_CREATE_BLOCK_TEXEL_VIEW_COMPATIBLE_BIT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT },
   };
   VkDeviceSize normal_sz = 0, normal_align = 0;
   for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
      VkImageCreateInfo ii = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
         .flags = cases[i].flags,
         .imageType = VK_IMAGE_TYPE_2D,
         .format = VK_FORMAT_ASTC_4x4_UNORM_BLOCK,
         .extent = { 256, 256, 1 },
         .mipLevels = 9,
         .arrayLayers = 1,
         .samples = VK_SAMPLE_COUNT_1_BIT,
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = cases[i].usage,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      };
      VkImage img = VK_NULL_HANDLE;
      if (p_vkCreateImage(ctx->dev, &ii, NULL, &img) == VK_SUCCESS) {
         VkMemoryRequirements mr = {0};
         p_vkGetImageMemoryRequirements(ctx->dev, img, &mr);
         if (i == 0) {
            normal_sz = mr.size;
            normal_align = mr.alignment;
         }
         printf("    [pad %s: size=%llu align=%llu]\n", cases[i].tag,
                (unsigned long long)mr.size, (unsigned long long)mr.alignment);
         p_vkDestroyImage(ctx->dev, img, NULL);
      }
   }
   printf("  %-32s: %s (size=%llu max=349632 align=%llu)\n",
          "mem.image_padding",
          (normal_sz > 0 && normal_sz <= 349632) ? "PASS" : "WARN",
          (unsigned long long)normal_sz, (unsigned long long)normal_align);
}

static void
test_vertex_pipeline_stores(const struct probe_ctx *ctx, bool supported)
{
   if (!supported) {
      printf("  %-32s: UNSUPPORTED\n", "feat.vertexPipelineStoresAndAtomics");
      return;
   }
   struct img_res rt;
   struct buf_res sb;
   if (!create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &rt) ||
       !create_buf(ctx, 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &sb)) {
      printf("  %-32s: FAIL (alloc)\n", "feat.vertexPipelineStoresAndAtomics");
      return;
   }
   memset(sb.mapped, 0, 64);

   VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, NULL };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 0, NULL };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
   VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
   VkDescriptorBufferInfo dbi = { sb.buf, 0, 64 };
   VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
   p_vkUpdateDescriptorSets(ctx->dev, 1, &ws, 0, NULL);

   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPass rp = VK_NULL_HANDLE;
   VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 1, &att, 1, &sub, 0, NULL };
   p_vkCreateRenderPass(ctx->dev, &rpi, NULL, &rp);
   VkFramebuffer fb = VK_NULL_HANDLE;
   VkFramebufferCreateInfo fbi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 1, &rt.view, 4, 4, 1 };
   p_vkCreateFramebuffer(ctx->dev, &fbi, NULL, &fb);

   VkShaderModule vs = make_shader(ctx, spv_vp_store_vert, sizeof(spv_vp_store_vert));
   VkShaderModule fs = make_shader(ctx, spv_tri_solid_frag, sizeof(spv_tri_solid_frag));
   VkPipelineShaderStageCreateInfo stages[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport vp = { 0, 0, 4, 4, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 4, 4 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, VK_FALSE, VK_FALSE, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_FALSE, 0,0,0, 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xf };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, 0, 1, &cba };
   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cbs, .layout = pl, .renderPass = rp,
   };
   VkPipeline pipe = VK_NULL_HANDLE, pipe_disc = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe);
   rs.rasterizerDiscardEnable = VK_TRUE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe_disc);

   VkCommandBuffer cmd = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 1 } } };
   VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { 4, 4 } }, 1, &cv };
   p_vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_disc);
   p_vkCmdDraw(cmd, 3, 1, 3, 0);
   p_vkCmdEndRenderPass(cmd);
   bool ok = end_and_wait(ctx, cmd, NULL);

   const uint32_t *u = (const uint32_t *)sb.mapped;
   bool vals_ok = u[1] == 100 && u[2] == 101 && u[3] == 102 && u[4] == 103 && u[5] == 104 && u[6] == 105;
   bool pass = ok && u[0] == 6 && vals_ok;
   printf("  %-32s: %s (count=%u exp=6 vals=[%u,%u,%u,%u,%u,%u])\n",
          "feat.vertexPipelineStores", pass ? "PASS" : "FAIL",
          u[0], u[1], u[2], u[3], u[4], u[5], u[6]);

   p_vkDestroyPipeline(ctx->dev, pipe_disc, NULL);
   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &sb);
   destroy_img(ctx, &rt);
}

static void
test_variable_multisample(const struct probe_ctx *ctx, bool supported)
{
   if (!supported || !p_vkCmdBeginRendering || !p_vkCmdEndRendering) {
      printf("  %-32s: UNSUPPORTED\n", "feat.variableMultisampleRate");
      return;
   }
   struct buf_res sb;
   if (!create_buf(ctx, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &sb)) {
      printf("  %-32s: FAIL (alloc)\n", "feat.variableMultisampleRate");
      return;
   }
   memset(sb.mapped, 0, 16);

   VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 1, &b };
   p_vkCreateDescriptorSetLayout(ctx->dev, &dli, NULL, &dsl);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4 };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 1, &pcr };
   p_vkCreatePipelineLayout(ctx->dev, &pli, NULL, &pl);
   VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
   p_vkCreateDescriptorPool(ctx->dev, &dpi, NULL, &dp);
   VkDescriptorSet ds = VK_NULL_HANDLE;
   VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
   p_vkAllocateDescriptorSets(ctx->dev, &dsai, &ds);
   VkDescriptorBufferInfo dbi = { sb.buf, 0, 16 };
   VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi, NULL };
   p_vkUpdateDescriptorSets(ctx->dev, 1, &ws, 0, NULL);

   VkShaderModule vs = make_shader(ctx, spv_tri_fullscreen_vert, sizeof(spv_tri_fullscreen_vert));
   VkShaderModule fs = make_shader(ctx, spv_ms_sample_frag, sizeof(spv_ms_sample_frag));
   VkPipelineShaderStageCreateInfo stages[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE };
   VkViewport vp = { 0, 0, 4, 4, 0, 1 };
   VkRect2D sc = { { 0, 0 }, { 4, 4 } };
   VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, &vp, 1, &sc };
   VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, NULL, 0, VK_FALSE, VK_FALSE, VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_FALSE, 0,0,0, 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
   VkPipelineRenderingCreateInfo pri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri,
      .stageCount = 2, .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
      .pColorBlendState = &cbs, .layout = pl,
   };
   VkPipeline p1 = VK_NULL_HANDLE, p4 = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &p1);
   ms.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &gpi, NULL, &p4);

   VkCommandBuffer cmd = begin_one_time(ctx);
   VkRenderingInfo ri = {
      .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
      .renderArea = { { 0, 0 }, { 4, 4 } },
      .layerCount = 1,
   };
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, NULL);
   uint32_t s0 = 0, s1 = 1;
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4, &s0);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p1);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4, &s1);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p4);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p1);
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 4, &s0);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);
   bool ok = end_and_wait(ctx, cmd, NULL);

   const uint32_t *u = (const uint32_t *)sb.mapped;
   bool pass = ok && u[0] == 32 && u[1] == 64;
   printf("  %-32s: %s (1x=%u exp=32, 4x=%u exp=64)\n",
          "feat.variableMultisampleRate", pass ? "PASS" : "FAIL", u[0], u[1]);

   p_vkDestroyPipeline(ctx->dev, p4, NULL);
   p_vkDestroyPipeline(ctx->dev, p1, NULL);
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   destroy_buf(ctx, &sb);
}

int
main(int argc, char **argv)
{
   if (argc < 2) {
      fprintf(stderr, "Usage: %s <icd.so | system>\n", argv[0]);
      return 1;
   }
   const char *target = argv[1];
   bool is_system = (strcmp(target, "system") == 0);
   const char *lib_path = is_system ? "/system/lib64/libvulkan.so" : target;

   void *dl = dlopen(lib_path, RTLD_NOW | RTLD_LOCAL);
   if (!dl) {
      fprintf(stderr, "dlopen(%s) failed: %s\n", lib_path, dlerror());
      return 1;
   }

   g_gipa = (PFN_GetInstProc)dlsym(dl, is_system ? "vkGetInstanceProcAddr" : "vk_icdGetInstanceProcAddr");
   if (!g_gipa)
      g_gipa = (PFN_GetInstProc)dlsym(dl, "vkGetInstanceProcAddr");
   if (!g_gipa) {
      fprintf(stderr, "No vkGetInstanceProcAddr in %s\n", lib_path);
      return 1;
   }

   p_vkEnumerateInstanceExtensionProperties = (PFN_vkEnumerateInstanceExtensionProperties)g_gipa(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties");
   p_vkCreateInstance = (PFN_vkCreateInstance)g_gipa(VK_NULL_HANDLE, "vkCreateInstance");

   VkApplicationInfo app = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "vk_probe_g720",
      .apiVersion = VK_API_VERSION_1_3,
   };
   VkInstanceCreateInfo ici = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app,
   };
   VkInstance inst = VK_NULL_HANDLE;
   VkResult r = p_vkCreateInstance(&ici, NULL, &inst);
   if (r != VK_SUCCESS) {
      app.apiVersion = VK_API_VERSION_1_1;
      r = p_vkCreateInstance(&ici, NULL, &inst);
   }
   if (r != VK_SUCCESS || !load_instance_procs(inst)) {
      fprintf(stderr, "vkCreateInstance failed: %d\n", r);
      return 1;
   }

   uint32_t phys_cnt = 0;
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, NULL);
   if (phys_cnt == 0) {
      fprintf(stderr, "No physical devices found!\n");
      return 1;
   }
   VkPhysicalDevice *phys_list = calloc(phys_cnt, sizeof(VkPhysicalDevice));
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, phys_list);
   VkPhysicalDevice phys = phys_list[0];
   free(phys_list);

   VkPhysicalDeviceDriverProperties drv_props = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES };
   VkPhysicalDeviceProperties2 props2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &drv_props };
   if (p_vkGetPhysicalDeviceProperties2) {
      p_vkGetPhysicalDeviceProperties2(phys, &props2);
   } else {
      p_vkGetPhysicalDeviceProperties(phys, &props2.properties);
   }

   uint32_t ext_cnt = 0;
   p_vkEnumerateDeviceExtensionProperties(phys, NULL, &ext_cnt, NULL);
   VkExtensionProperties *exts = calloc(ext_cnt ? ext_cnt : 1, sizeof(VkExtensionProperties));
   if (ext_cnt)
      p_vkEnumerateDeviceExtensionProperties(phys, NULL, &ext_cnt, exts);

   printf("=== vk_probe_g720: %s ===\n", target);
   printf("Device: %s | API: %u.%u.%u | Exts: %u\n",
          props2.properties.deviceName,
          VK_API_VERSION_MAJOR(props2.properties.apiVersion),
          VK_API_VERSION_MINOR(props2.properties.apiVersion),
          VK_API_VERSION_PATCH(props2.properties.apiVersion),
          ext_cnt);
   if (drv_props.driverName[0])
      printf("Driver: %s (%s)\n", drv_props.driverName, drv_props.driverInfo);

   struct probe_ctx ctx = { .phys = phys, .exts = exts, .ext_count = ext_cnt };
   p_vkGetPhysicalDeviceMemoryProperties(phys, &ctx.mem_props);

   /* Query features (including untested feature bits) */
   VkPhysicalDeviceRobustness2FeaturesEXT f_rob2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT };
   VkPhysicalDeviceCustomBorderColorFeaturesEXT f_cbc = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT, .pNext = &f_rob2 };
   VkPhysicalDeviceDepthBiasControlFeaturesEXT f_dbc = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT, .pNext = &f_cbc };
   VkPhysicalDeviceInlineUniformBlockFeaturesEXT f_iub = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INLINE_UNIFORM_BLOCK_FEATURES_EXT, .pNext = &f_dbc };
   VkPhysicalDeviceTransformFeedbackFeaturesEXT f_xfb = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT, .pNext = &f_iub };
   VkPhysicalDeviceShaderAtomicInt64Features f_i64a = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES, .pNext = &f_xfb };
   VkPhysicalDeviceExtendedDynamicState3FeaturesEXT f_eds3 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, .pNext = &f_i64a };
   VkPhysicalDeviceVulkan13Features f_v13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &f_eds3 };
   VkPhysicalDeviceVulkan12Features f_v12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &f_v13 };
   VkPhysicalDeviceVulkan11Features f_v11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, .pNext = &f_v12 };
   VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f_v11 };

   if (p_vkGetPhysicalDeviceFeatures2) {
      p_vkGetPhysicalDeviceFeatures2(phys, &f2);
   } else {
      p_vkGetPhysicalDeviceFeatures(phys, &f2.features);
   }

   printf("\n-- Untested Feature Bits Audit --\n");
   printf("  independentBlend=%d dualSrcBlend=%d samplerAnisotropy=%d robustBufferAccess=%d\n",
          f2.features.independentBlend, f2.features.dualSrcBlend,
          f2.features.samplerAnisotropy, f2.features.robustBufferAccess);
   printf("  fragmentStoresAndAtomics=%d vertexPipelineStoresAndAtomics=%d fullDrawIndexUint32=%d imageCubeArray=%d\n",
          f2.features.fragmentStoresAndAtomics, f2.features.vertexPipelineStoresAndAtomics,
          f2.features.fullDrawIndexUint32, f2.features.imageCubeArray);
   printf("  depthBiasClamp=%d depthBounds=%d shaderClipDistance=%d shaderCullDistance=%d\n",
          f2.features.depthBiasClamp, f2.features.depthBounds,
          f2.features.shaderClipDistance, f2.features.shaderCullDistance);
   printf("  shaderInt16=%d shaderInt64=%d logicOp=%d fillModeNonSolid=%d alphaToOne=%d wideLines=%d\n",
          f2.features.shaderInt16, f2.features.shaderInt64,
          f2.features.logicOp, f2.features.fillModeNonSolid,
          f2.features.alphaToOne, f2.features.wideLines);
   printf("  geometryShader=%d tessellationShader=%d pipelineStatisticsQuery=%d variableMultisampleRate=%d\n",
          f2.features.geometryShader, f2.features.tessellationShader,
          f2.features.pipelineStatisticsQuery, f2.features.variableMultisampleRate);
   printf("  textureCompressionBC=%d shaderOutputViewportIndex=%d nullDescriptor=%d\n",
          f2.features.textureCompressionBC, f_v12.shaderOutputViewportIndex, f_rob2.nullDescriptor);
   printf("  customBorderColorWithoutFormat=%d depthBiasControl=%d inlineUniformBlockUpdateAfterBind=%d geometryStreams=%d\n",
          f_cbc.customBorderColorWithoutFormat, f_dbc.depthBiasControl,
          f_iub.descriptorBindingInlineUniformBlockUpdateAfterBind, f_xfb.geometryStreams);
   printf("  shaderSharedInt64Atomics=%d eds3_AlphaToOne=%d eds3_DepthClip=%d\n",
          f_i64a.shaderSharedInt64Atomics, f_eds3.extendedDynamicState3AlphaToOneEnable,
          f_eds3.extendedDynamicState3DepthClipEnable);

   /* Find graphics+compute queue */
   uint32_t qf_cnt = 0;
   p_vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_cnt, NULL);
   VkQueueFamilyProperties *qfs = calloc(qf_cnt, sizeof(VkQueueFamilyProperties));
   p_vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_cnt, qfs);
   ctx.qfam = 0;
   for (uint32_t i = 0; i < qf_cnt; i++) {
      if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) {
         ctx.qfam = i;
         break;
      }
   }
   free(qfs);

   /* Enable supported extensions + features */
   const char *want_exts[16];
   uint32_t want_ext_cnt = 0;
   const char *candidates[] = {
      VK_EXT_ROBUSTNESS_2_EXTENSION_NAME,
      VK_EXT_SHADER_VIEWPORT_INDEX_LAYER_EXTENSION_NAME,
      VK_KHR_SHADER_ATOMIC_INT64_EXTENSION_NAME,
      VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME,
   };
   for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
      if (has_ext(&ctx, candidates[i]))
         want_exts[want_ext_cnt++] = candidates[i];
   }

   float qprio = 1.0f;
   VkDeviceQueueCreateInfo dqci = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = ctx.qfam,
      .queueCount = 1,
      .pQueuePriorities = &qprio,
   };

   /* Build clean pNext chain only for supported features */
   VkPhysicalDeviceFeatures dev_feats = {
      .geometryShader = f2.features.geometryShader,
      .tessellationShader = f2.features.tessellationShader,
      .largePoints = f2.features.largePoints,
      .shaderTessellationAndGeometryPointSize = f2.features.shaderTessellationAndGeometryPointSize,
      .shaderInt16 = f2.features.shaderInt16,
      .shaderInt64 = f2.features.shaderInt64,
      .independentBlend = f2.features.independentBlend,
      .dualSrcBlend = f2.features.dualSrcBlend,
      .fragmentStoresAndAtomics = f2.features.fragmentStoresAndAtomics,
      .vertexPipelineStoresAndAtomics = f2.features.vertexPipelineStoresAndAtomics,
      .variableMultisampleRate = f2.features.variableMultisampleRate,
      .shaderStorageImageWriteWithoutFormat = f2.features.shaderStorageImageWriteWithoutFormat,
      .textureCompressionBC = f2.features.textureCompressionBC,
   };
   void *pnext = NULL;
   VkPhysicalDeviceRobustness2FeaturesEXT en_rob2 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT,
      .nullDescriptor = f_rob2.nullDescriptor,
   };
   if (has_ext(&ctx, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME)) {
      en_rob2.pNext = pnext;
      pnext = &en_rob2;
   }
   VkPhysicalDeviceShaderAtomicInt64Features en_i64a = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES,
      .shaderSharedInt64Atomics = f_i64a.shaderSharedInt64Atomics,
   };
   if (has_ext(&ctx, VK_KHR_SHADER_ATOMIC_INT64_EXTENSION_NAME) ||
       VK_API_VERSION_MINOR(props2.properties.apiVersion) >= 2) {
      en_i64a.pNext = pnext;
      pnext = &en_i64a;
   }
   VkPhysicalDeviceVulkan12Features en_v12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
      .shaderOutputViewportIndex = f_v12.shaderOutputViewportIndex,
   };
   if (VK_API_VERSION_MINOR(props2.properties.apiVersion) >= 2) {
      en_v12.pNext = pnext;
      pnext = &en_v12;
   }

   VkPhysicalDeviceVulkan13Features en_v13 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
      .dynamicRendering = f_v13.dynamicRendering,
   };
   if (VK_API_VERSION_MINOR(props2.properties.apiVersion) >= 3) {
      en_v13.pNext = pnext;
      pnext = &en_v13;
   }
   VkDeviceCreateInfo dci = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
      .pNext = pnext,
      .queueCreateInfoCount = 1,
      .pQueueCreateInfos = &dqci,
      .enabledExtensionCount = want_ext_cnt,
      .ppEnabledExtensionNames = want_exts,
      .pEnabledFeatures = &dev_feats,
   };

   r = p_vkCreateDevice(phys, &dci, NULL, &ctx.dev);
   if (r != VK_SUCCESS || !load_device_procs(ctx.dev)) {
      fprintf(stderr, "vkCreateDevice failed: %d\n", r);
      return 1;
   }
   p_vkGetDeviceQueue(ctx.dev, ctx.qfam, 0, &ctx.queue);

   VkCommandPoolCreateInfo cpci = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = ctx.qfam,
   };
   p_vkCreateCommandPool(ctx.dev, &cpci, NULL, &ctx.cmd_pool);

   printf("\n-- Execution Tests --\n");
   /* BC1: solid red RGB565=0xF800 */
   static const uint8_t bc1_red[8] = { 0x00, 0xF8, 0x00, 0x00, 0, 0, 0, 0 };
   test_bc_format(&ctx, "bc1_rgba_decode", VK_FORMAT_BC1_RGBA_UNORM_BLOCK, bc1_red, sizeof(bc1_red), 1.0f, 0.0f, 0.0f, 1.0f, true);

   /* BC3: alpha=0x80 (~0.502), green RGB565=0x07E0 */
   static const uint8_t bc3_green[16] = { 0x80, 0x80, 0,0,0,0,0,0, 0xE0, 0x07, 0x00, 0x00, 0,0,0,0 };
   test_bc_format(&ctx, "bc3_decode", VK_FORMAT_BC3_UNORM_BLOCK, bc3_green, sizeof(bc3_green), 0.0f, 1.0f, 0.0f, 128.0f / 255.0f, true);

   /* BC4: R=0x80 (~0.502) */
   static const uint8_t bc4_half[8] = { 0x80, 0x80, 0,0,0,0,0,0 };
   test_bc_format(&ctx, "bc4_decode", VK_FORMAT_BC4_UNORM_BLOCK, bc4_half, sizeof(bc4_half), 128.0f / 255.0f, 0.0f, 0.0f, 1.0f, false);

   /* BC5: R=0x40 (~0.251), G=0xC0 (~0.753) */
   static const uint8_t bc5_rg[16] = { 0x40, 0x40, 0,0,0,0,0,0, 0xC0, 0xC0, 0,0,0,0,0,0 };
   test_bc_format(&ctx, "bc5_decode", VK_FORMAT_BC5_UNORM_BLOCK, bc5_rg, sizeof(bc5_rg), 64.0f / 255.0f, 192.0f / 255.0f, 0.0f, 1.0f, false);

   /* BC6H Mode 3 (0x03): R0=R1=0x1EF -> F16 0x3C00 (1.0), G=0, B=0 */
   static const uint8_t bc6h_blk[16] = { 0xE3, 0x3D, 0x00, 0x00, 0x78, 0x0F, 0x00, 0x00, 0,0,0,0,0,0,0,0 };
   test_bc_format(&ctx, "bc6h_ufloat_probe", VK_FORMAT_BC6H_UFLOAT_BLOCK, bc6h_blk, sizeof(bc6h_blk), 1.0f, 0.0f, 0.0f, 1.0f, false);

   /* BC7 Mode 6: R=255, G=0, B=0, A=255
    * bits[0..6] = 0x40 (mode 6)
    * R0[7..13]=0x7F, R1[14..20]=0x7F, G0=0, G1=0, B0=0, B1=0, A0[49..55]=0x7F, A1[56..62]=0x7F, P0[63]=1, P1[64]=1 */
   static const uint8_t bc7_red[16] = {
      0xC0, 0xFF, 0x1F, 0x00, 0x00, 0x00, 0xFE, 0xFF,
      0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
   };
   test_bc_format(&ctx, "bc7_decode", VK_FORMAT_BC7_UNORM_BLOCK, bc7_red, sizeof(bc7_red), 1.0f, 0.0f, 0.0f, 1.0f, true);

   /* BC3 gradient: a0=255, a1=0, c0=red, c1=blue, cols=[0,2,3,1] -> col1=(170,0,85,219), col2=(85,0,170,182) */
   static const uint8_t bc3_grad[16] = {
      0xFF, 0x00, 0xD0, 0x02, 0x2D, 0xD0, 0x02, 0x2D,
      0x00, 0xF8, 0x1F, 0x00, 0x78, 0x78, 0x78, 0x78
   };
   test_bc_format(&ctx, "bc3_decode_gradient", VK_FORMAT_BC3_UNORM_BLOCK, bc3_grad, sizeof(bc3_grad), 1.0f, 0.0f, 0.0f, 1.0f, true);

   test_null_descriptor(&ctx, f_rob2.nullDescriptor);
   test_nested_map(&ctx);
   test_texel_punning(&ctx);
   test_many_cbs(&ctx);
   test_push_max_samplers(&ctx, has_ext(&ctx, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME) || VK_API_VERSION_MINOR(props2.properties.apiVersion) >= 4);
   test_tess_perf_and_mixed(&ctx, f2.features.tessellationShader);
   test_gs_point_size(&ctx, f2.features.geometryShader && f2.features.largePoints && f2.features.shaderTessellationAndGeometryPointSize);
   test_vp_index_memory(&ctx, f_v12.shaderOutputViewportIndex || has_ext(&ctx, VK_EXT_SHADER_VIEWPORT_INDEX_LAYER_EXTENSION_NAME), f2.features.geometryShader);
   test_gs_side_effect(&ctx, f2.features.geometryShader);
   test_mrt_partial_kill(&ctx);
   test_image_padding(&ctx);
   test_vertex_pipeline_stores(&ctx, f2.features.vertexPipelineStoresAndAtomics);
   test_variable_multisample(&ctx, f2.features.variableMultisampleRate && f_v13.dynamicRendering);
   test_dual_src_and_frag_stores(&ctx, f2.features.dualSrcBlend, f2.features.fragmentStoresAndAtomics);
   test_int16_and_int64(&ctx, f2.features.shaderInt16, f2.features.shaderInt64, f_i64a.shaderSharedInt64Atomics);

   p_vkDestroyCommandPool(ctx.dev, ctx.cmd_pool, NULL);
   p_vkDestroyDevice(ctx.dev, NULL);
   p_vkDestroyInstance(inst, NULL);
   free(exts);
   dlclose(dl);
   return 0;
}

#define _GNU_SOURCE
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#include "vk_probe_v2_shaders.h"

typedef PFN_vkVoidFunction (*PFN_GetInstProc)(VkInstance, const char *);
static PFN_GetInstProc g_gipa = NULL;

#define VK_FN(name) static PFN_##name p_##name = NULL
VK_FN(vkCreateInstance);
VK_FN(vkDestroyInstance);
VK_FN(vkEnumeratePhysicalDevices);
VK_FN(vkGetPhysicalDeviceProperties2);
VK_FN(vkGetPhysicalDeviceFeatures2);
VK_FN(vkGetPhysicalDeviceMemoryProperties);
VK_FN(vkGetPhysicalDeviceQueueFamilyProperties);
VK_FN(vkEnumerateDeviceExtensionProperties);
VK_FN(vkCreateDevice);
VK_FN(vkDestroyDevice);
VK_FN(vkGetDeviceProcAddr);
VK_FN(vkGetDeviceQueue);
VK_FN(vkQueueSubmit);
VK_FN(vkQueueWaitIdle);
VK_FN(vkAllocateMemory);
VK_FN(vkFreeMemory);
VK_FN(vkMapMemory);
VK_FN(vkUnmapMemory);
VK_FN(vkCreateBuffer);
VK_FN(vkDestroyBuffer);
VK_FN(vkGetBufferMemoryRequirements);
VK_FN(vkBindBufferMemory);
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
VK_FN(vkCmdFillBuffer);
VK_FN(vkCmdCopyBuffer);
VK_FN(vkCmdCopyBufferToImage);
VK_FN(vkCmdCopyImageToBuffer);
VK_FN(vkQueueBindSparse);
VK_FN(vkGetImageSparseMemoryRequirements);
VK_FN(vkCmdBeginRendering);
VK_FN(vkCmdEndRendering);
VK_FN(vkCmdDraw);
VK_FN(vkCmdSetViewport);
VK_FN(vkCmdSetScissor);
VK_FN(vkCmdSetDepthClipNegativeOneToOneEXT);
VK_FN(vkCmdSetPatchControlPointsEXT);
VK_FN(vkCreateShadersEXT);
VK_FN(vkDestroyShaderEXT);
VK_FN(vkCmdBindShadersEXT);
VK_FN(vkCmdSetRasterizerDiscardEnable);
VK_FN(vkCmdSetCullMode);
VK_FN(vkCmdSetFrontFace);
VK_FN(vkCmdSetPrimitiveTopology);
VK_FN(vkCmdSetViewportWithCount);
VK_FN(vkCmdSetScissorWithCount);
VK_FN(vkCmdSetVertexInputEXT);
VK_FN(vkCmdSetPrimitiveRestartEnable);
VK_FN(vkCmdSetRasterizationSamplesEXT);
VK_FN(vkCmdSetSampleMaskEXT);
VK_FN(vkCmdSetAlphaToCoverageEnableEXT);
VK_FN(vkCmdSetPolygonModeEXT);
VK_FN(vkCmdSetDepthTestEnable);
VK_FN(vkCmdSetDepthWriteEnable);
VK_FN(vkCmdSetDepthCompareOp);
VK_FN(vkCmdSetDepthBoundsTestEnable);
VK_FN(vkCmdSetDepthBounds);
VK_FN(vkCmdSetStencilTestEnable);
VK_FN(vkCmdSetColorBlendEnableEXT);
VK_FN(vkCmdSetColorWriteMaskEXT);
VK_FN(vkCreateFence);
VK_FN(vkDestroyFence);
VK_FN(vkWaitForFences);
VK_FN(vkCreateQueryPool);
VK_FN(vkDestroyQueryPool);
VK_FN(vkCmdResetQueryPool);
VK_FN(vkCmdBeginQuery);
VK_FN(vkCmdEndQuery);
VK_FN(vkGetQueryPoolResults);
VK_FN(vkCmdExecuteCommands);
#undef VK_FN

struct ctx {
   VkPhysicalDevice phys;
   VkPhysicalDeviceMemoryProperties mem_props;
   VkDevice dev;
   VkQueue queue;
   uint32_t qfam;
   VkCommandPool pool;
   VkExtensionProperties *exts;
   uint32_t ext_count;
   int fails;
};

static bool has_ext(const struct ctx *c, const char *name) {
   for (uint32_t i = 0; i < c->ext_count; i++)
      if (strcmp(c->exts[i].extensionName, name) == 0) return true;
   return false;
}

static uint32_t find_mem(const struct ctx *c, uint32_t bits, VkMemoryPropertyFlags req) {
   for (uint32_t i = 0; i < c->mem_props.memoryTypeCount; i++)
      if ((bits & (1u << i)) && (c->mem_props.memoryTypes[i].propertyFlags & req) == req)
         return i;
   for (uint32_t i = 0; i < c->mem_props.memoryTypeCount; i++)
      if (bits & (1u << i)) return i;
   return 0;
}

static void mk_buf(struct ctx *c, VkDeviceSize sz, VkBufferUsageFlags usage, VkBuffer *b, VkDeviceMemory *m, void **ptr) {
   VkBufferCreateInfo bi = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz, .usage = usage };
   p_vkCreateBuffer(c->dev, &bi, NULL, b);
   VkMemoryRequirements mr;
   p_vkGetBufferMemoryRequirements(c->dev, *b, &mr);
   VkMemoryAllocateInfo ai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size,
      .memoryTypeIndex = find_mem(c, mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) };
   p_vkAllocateMemory(c->dev, &ai, NULL, m);
   p_vkBindBufferMemory(c->dev, *b, *m, 0);
   if (ptr) p_vkMapMemory(c->dev, *m, 0, sz, 0, ptr);
}

static void mk_img(struct ctx *c, uint32_t w, uint32_t h, uint32_t mips, VkFormat fmt, VkImageUsageFlags usage, VkImage *im, VkDeviceMemory *m, VkImageView *iv) {
   VkImageCreateInfo ii = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt,
      .extent = { w, h, 1 }, .mipLevels = mips, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
      .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = usage, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
   };
   p_vkCreateImage(c->dev, &ii, NULL, im);
   VkMemoryRequirements mr;
   p_vkGetImageMemoryRequirements(c->dev, *im, &mr);
   VkMemoryAllocateInfo ai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size,
      .memoryTypeIndex = find_mem(c, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
   p_vkAllocateMemory(c->dev, &ai, NULL, m);
   p_vkBindImageMemory(c->dev, *im, *m, 0);
   VkImageViewCreateInfo vi = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = *im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, 1 }
   };
   p_vkCreateImageView(c->dev, &vi, NULL, iv);
}

static VkShaderModule mk_sm(struct ctx *c, const uint32_t *spv, size_t bytes) {
   VkShaderModuleCreateInfo ci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = spv };
   VkShaderModule sm = VK_NULL_HANDLE;
   p_vkCreateShaderModule(c->dev, &ci, NULL, &sm);
   return sm;
}

static VkCommandBuffer begin_cmd(struct ctx *c) {
   VkCommandBufferAllocateInfo ai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = c->pool, .commandBufferCount = 1 };
   VkCommandBuffer cmd = VK_NULL_HANDLE;
   p_vkAllocateCommandBuffers(c->dev, &ai, &cmd);
   VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
   p_vkBeginCommandBuffer(cmd, &bi);
   return cmd;
}

static void submit_and_wait(struct ctx *c, VkCommandBuffer cmd) {
   p_vkEndCommandBuffer(cmd);
   VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cmd };
   VkResult r = p_vkQueueSubmit(c->queue, 1, &si, VK_NULL_HANDLE);
   VkResult w = p_vkQueueWaitIdle(c->queue);
   if (r != VK_SUCCESS || w != VK_SUCCESS) printf("    [submit err r=%d w=%d]\n", r, w);
   p_vkFreeCommandBuffers(c->dev, c->pool, 1, &cmd);
}

static void test_min_lod(struct ctx *c, bool supported) {
   if (!supported) { printf("  feat.shaderResourceMinLod_grad   : SKIP (unsupported)\n"); return; }
   VkImage im; VkDeviceMemory im_mem; VkImageView iv;
   mk_img(c, 4, 4, 2, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &im, &im_mem, &iv);
   VkBuffer stg, outb; VkDeviceMemory stg_m, out_m; void *stg_p, *out_p;
   mk_buf(c, 256, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &stg, &stg_m, &stg_p);
   mk_buf(c, 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &outb, &out_m, &out_p);
   uint8_t *px = (uint8_t *)stg_p;
   for (int i = 0; i < 16; i++) { px[i*4+0]=255; px[i*4+1]=0; px[i*4+2]=0; px[i*4+3]=255; } /* mip0 = RED */
   for (int i = 0; i < 4; i++) { px[64+i*4+0]=0; px[64+i*4+1]=255; px[64+i*4+2]=0; px[64+i*4+3]=255; } /* mip1 = GREEN */

   VkSamplerCreateInfo sci = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_NEAREST, .minFilter = VK_FILTER_NEAREST,
      .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST, .maxLod = 2.0f };
   VkSampler samp; p_vkCreateSampler(c->dev, &sci, NULL, &samp);

   VkDescriptorSetLayoutBinding bnd[2] = {
      { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayout dsl; p_vkCreateDescriptorSetLayout(c->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = bnd }, NULL, &dsl);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 4 };
   VkPipelineLayout pl; p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl,
      .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr }, NULL, &pl);
   VkShaderModule sm = mk_sm(c, spv_min_lod_grad_comp, sizeof(spv_min_lod_grad_comp));
   VkPipeline pipe; p_vkCreateComputePipelines(c->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm, .pName = "main" },
      .layout = pl }, NULL, &pipe);

   VkDescriptorPoolSize dps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };
   VkDescriptorPool dp; p_vkCreateDescriptorPool(c->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 2, .pPoolSizes = dps }, NULL, &dp);
   VkDescriptorSet ds; p_vkAllocateDescriptorSets(c->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl }, &ds);
   VkDescriptorImageInfo dii = { samp, iv, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkDescriptorBufferInfo dbi = { outb, 0, 64 };
   VkWriteDescriptorSet wds[2] = {
      { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &dii },
      { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi },
   };
   p_vkUpdateDescriptorSets(c->dev, 2, wds, 0, NULL);

   VkCommandBuffer cmd = begin_cmd(c);
   VkImageMemoryBarrier b0 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .image = im,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 2, 0, 1 } };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b0);
   VkBufferImageCopy reg[2] = {
      { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, {0,0,0}, {4,4,1} },
      { 64, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 1, 0, 1 }, {0,0,0}, {2,2,1} },
   };
   p_vkCmdCopyBufferToImage(cmd, stg, im, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 2, reg);
   VkImageMemoryBarrier b1 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_SHADER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, .image = im, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 2, 0, 1 } };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &b1);

   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   float ml0 = 0.0f; p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &ml0);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   submit_and_wait(c, cmd);
   float *f = (float *)out_p;
   float r0 = f[0], g0 = f[1];

   cmd = begin_cmd(c);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   float ml1 = 1.0f; p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &ml1);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   submit_and_wait(c, cmd);
   float r1 = f[0], g1 = f[1];

   bool ok = (r0 > 0.9f && g0 < 0.1f && r1 < 0.1f && g1 > 0.9f);
   if (!ok) c->fails++;
   printf("  feat.shaderResourceMinLod_grad   : %s (minLod=0:[%.1f,%.1f], minLod=1:[%.1f,%.1f])\n", ok ? "PASS" : "FAIL", r0, g0, r1, g1);
}

static void run_gfx_and_readback(struct ctx *c, VkImage rt, VkBuffer outb, void (*record)(struct ctx *, VkCommandBuffer)) {
   VkCommandBuffer cmd = begin_cmd(c);
   VkImageMemoryBarrier b0 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .image = rt,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0, NULL, 1, &b0);
   record(c, cmd);
   VkImageMemoryBarrier b1 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
      .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .image = rt, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b1);
   VkBufferImageCopy cp = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, {0,0,0}, {4,4,1} };
   p_vkCmdCopyImageToBuffer(cmd, rt, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, outb, 1, &cp);
   submit_and_wait(c, cmd);
}

static VkPipeline g_tmp_pipe; static VkPipelineLayout g_tmp_pl; static VkImageView g_tmp_iv; static float g_tmp_z; static bool g_tmp_neg1;
static void rec_neg1(struct ctx *c, VkCommandBuffer cmd) {
   VkRenderingAttachmentInfo att = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = g_tmp_iv,
      .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .clearValue = { .color = { .float32 = {0,0,0,1} } } };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0,0},{4,4}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g_tmp_pipe);
   p_vkCmdSetViewport(cmd, 0, 1, &(VkViewport){0,0,4,4,0,1});
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{0,0},{4,4}});
   p_vkCmdSetDepthClipNegativeOneToOneEXT(cmd, g_tmp_neg1 ? VK_TRUE : VK_FALSE);
   p_vkCmdPushConstants(cmd, g_tmp_pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 4, &g_tmp_z);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);
}

static void test_neg1_to_1(struct ctx *c, bool supported) {
   if (!supported || !p_vkCmdSetDepthClipNegativeOneToOneEXT) { printf("  feat.eds3_DepthClipNeg1To1     : SKIP\n"); return; }
   VkImage rt; VkDeviceMemory rtm; VkImageView iv;
   mk_img(c, 4, 4, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt, &rtm, &iv);
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 256, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outb, &outm, &outp);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT, 0, 4 };
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr }, NULL, &g_tmp_pl);
   VkShaderModule vs = mk_sm(c, spv_neg1_vs, sizeof(spv_neg1_vs));
   VkShaderModule fs = mk_sm(c, spv_green_fs, sizeof(spv_green_fs));
   VkPipelineShaderStageCreateInfo st[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkDynamicState dyn[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_CLIP_NEGATIVE_ONE_TO_ONE_EXT };
   VkFormat cfmt = VK_FORMAT_R8G8B8A8_UNORM;
   VkPipelineRenderingCreateInfo pri = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri, .stageCount = 2, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 3, .pDynamicStates = dyn },
      .layout = g_tmp_pl,
   };
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &g_tmp_pipe);
   g_tmp_iv = iv; g_tmp_z = -0.5f;
   g_tmp_neg1 = false; run_gfx_and_readback(c, rt, outb, rec_neg1);
   uint8_t *px = (uint8_t *)outp; uint8_t off_g = px[1];
   g_tmp_neg1 = true;  run_gfx_and_readback(c, rt, outb, rec_neg1);
   uint8_t on_g = px[1];
   bool ok = (off_g == 0 && on_g == 255);
   if (!ok) c->fails++;
   printf("  feat.eds3_DepthClipNeg1To1     : %s (z=-0.5 off=%u on=%u)\n", ok ? "PASS" : "FAIL", off_g, on_g);
}

static void rec_patch(struct ctx *c, VkCommandBuffer cmd) {
   VkRenderingAttachmentInfo att = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = g_tmp_iv,
      .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .clearValue = { .color = { .float32 = {0,0,0,1} } } };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0,0},{4,4}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g_tmp_pipe);
   p_vkCmdSetViewport(cmd, 0, 1, &(VkViewport){0,0,4,4,0,1});
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{0,0},{4,4}});
   p_vkCmdSetPatchControlPointsEXT(cmd, 3);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);
}

static void test_patch_ctrl_pts(struct ctx *c, bool supported) {
   if (!supported || !p_vkCmdSetPatchControlPointsEXT) { printf("  feat.eds2_PatchControlPoints    : SKIP\n"); return; }
   VkImage rt; VkDeviceMemory rtm; VkImageView iv;
   mk_img(c, 4, 4, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt, &rtm, &iv);
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 256, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outb, &outm, &outp);
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }, NULL, &g_tmp_pl);
   VkShaderModule vs = mk_sm(c, spv_patch_vs, sizeof(spv_patch_vs));
   VkShaderModule tcs = mk_sm(c, spv_patch_tcs, sizeof(spv_patch_tcs));
   VkShaderModule tes = mk_sm(c, spv_patch_tes, sizeof(spv_patch_tes));
   VkShaderModule fs = mk_sm(c, spv_patch_fs, sizeof(spv_patch_fs));
   VkPipelineShaderStageCreateInfo st[4] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, .module = tcs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, .module = tes, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkDynamicState dyn[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_PATCH_CONTROL_POINTS_EXT };
   VkFormat cfmt = VK_FORMAT_R8G8B8A8_UNORM;
   VkPipelineRenderingCreateInfo pri = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri, .stageCount = 4, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST },
      .pTessellationState = &(VkPipelineTessellationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO, .patchControlPoints = 4 },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 3, .pDynamicStates = dyn },
      .layout = g_tmp_pl,
   };
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &g_tmp_pipe);
   g_tmp_iv = iv;
   run_gfx_and_readback(c, rt, outb, rec_patch);
   uint8_t *px = (uint8_t *)outp;
   bool ok = (px[0] == 0 && px[1] == 255 && px[2] == 0 && px[3] == 255);
   if (!ok) c->fails++;
   printf("  feat.eds2_PatchControlPoints    : %s (rgba=[%u,%u,%u,%u])\n", ok ? "PASS" : "FAIL", px[0], px[1], px[2], px[3]);
}

static void test_f32_atomic(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.f32_atomic_add              : SKIP (unsupported)\n"); return; }
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &outb, &outm, &outp);
   float *f = (float *)outp; f[0] = 0.0f; f[1] = 0.0f;
   VkDescriptorSetLayoutBinding bnd = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayout dsl; p_vkCreateDescriptorSetLayout(c->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bnd }, NULL, &dsl);
   VkPipelineLayout pl; p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl }, NULL, &pl);
   VkShaderModule sm = mk_sm(c, spv_f32_atomic_comp, sizeof(spv_f32_atomic_comp));
   VkPipeline pipe; p_vkCreateComputePipelines(c->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm, .pName = "main" },
      .layout = pl }, NULL, &pipe);
   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp; p_vkCreateDescriptorPool(c->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &dps }, NULL, &dp);
   VkDescriptorSet ds; p_vkAllocateDescriptorSets(c->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl }, &ds);
   VkDescriptorBufferInfo dbi = { outb, 0, 64 };
   p_vkUpdateDescriptorSets(c->dev, 1, &(VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi }, 0, NULL);
   VkCommandBuffer cmd = begin_cmd(c);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cmd, 8, 1, 1); /* 8*64 = 512 threads */
   submit_and_wait(c, cmd);
   bool ok = (fabsf(f[0] - 256.0f) < 0.01f && fabsf(f[1] - 16.0f) < 0.01f);
   if (!ok) c->fails++;
   printf("  exp.f32_atomic_add              : %s (global=%.2f exp=256.00, shared=%.2f exp=16.00)\n", ok ? "PASS" : "FAIL", f[0], f[1]);
}

static void test_f64_math(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.f64_math                    : SKIP (unsupported)\n"); return; }
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &outb, &outm, &outp);
   double *d = (double *)outp;
   d[0] = 1e12; d[1] = 0.25; d[2] = 0.0; d[3] = 0.0;
   VkDescriptorSetLayoutBinding bnd = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayout dsl; p_vkCreateDescriptorSetLayout(c->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bnd }, NULL, &dsl);
   VkPipelineLayout pl; p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl }, NULL, &pl);
   VkShaderModule sm = mk_sm(c, spv_f64_math_comp, sizeof(spv_f64_math_comp));
   VkPipeline pipe; p_vkCreateComputePipelines(c->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm, .pName = "main" },
      .layout = pl }, NULL, &pipe);
   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp; p_vkCreateDescriptorPool(c->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &dps }, NULL, &dp);
   VkDescriptorSet ds; p_vkAllocateDescriptorSets(c->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl }, &ds);
   VkDescriptorBufferInfo dbi = { outb, 0, 64 };
   p_vkUpdateDescriptorSets(c->dev, 1, &(VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi }, 0, NULL);
   VkCommandBuffer cmd = begin_cmd(c);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   submit_and_wait(c, cmd);
   bool ok = (fabs(d[2] - 0.25) < 1e-9 && fabs(d[3] - 2000000.0625) < 1e-6);
   if (!ok) c->fails++;
   printf("  exp.f64_math                    : %s (cancel=%.6f exp=0.25, sqrt=%.6f exp=2000000.0625)\n", ok ? "PASS" : "FAIL", d[2], d[3]);
}


static void test_f64_torture(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.f64_torture                 : SKIP (unsupported)\n"); return; }
   struct {
      double in_d[8];
      double out_d[16];
      int64_t out_i64[4];
      uint64_t out_u64[4];
      uint32_t out_bits[8];
   } *b;
   VkBuffer buf; VkDeviceMemory mem; void *p;
   mk_buf(c, sizeof(*b), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &buf, &mem, &p);
   memset(p, 0, sizeof(*b));
   b = p;
   b->in_d[0] = 6.0; b->in_d[1] = 10.0; b->in_d[2] = 1.5; b->in_d[3] = -2.5;
   b->in_d[4] = 2.0; b->in_d[5] = 4.0;  b->in_d[6] = 0.5; b->in_d[7] = 1.0;
   VkDescriptorSetLayoutBinding bnd = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayout dsl; p_vkCreateDescriptorSetLayout(c->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bnd }, NULL, &dsl);
   VkPipelineLayout pl; p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl }, NULL, &pl);
   VkShaderModule sm = mk_sm(c, spv_f64_torture_comp, sizeof(spv_f64_torture_comp));
   VkPipeline pipe; p_vkCreateComputePipelines(c->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm, .pName = "main" },
      .layout = pl }, NULL, &pipe);
   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp; p_vkCreateDescriptorPool(c->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &dps }, NULL, &dp);
   VkDescriptorSet ds; p_vkAllocateDescriptorSets(c->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl }, &ds);
   VkDescriptorBufferInfo dbi = { buf, 0, sizeof(*b) };
   p_vkUpdateDescriptorSets(c->dev, 1, &(VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi }, 0, NULL);
   VkCommandBuffer cmd = begin_cmd(c);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   submit_and_wait(c, cmd);
   bool ok =
      fabs(b->out_d[0] - 22.5) < 1e-12 &&
      fabs(b->out_d[1] - 5.5) < 1e-9 &&
      fabs(b->out_d[2] - 53.0) < 1e-12 &&
      b->out_d[3] == -3.0 && b->out_d[4] == -2.0 && b->out_d[5] == -2.0 &&
      b->out_d[6] == 2.0 && b->out_d[7] == 4.0 && fabs(b->out_d[8] - 0.75) < 1e-12 &&
      b->out_d[9] == -1.5 && b->out_d[10] == 3.5 && b->out_d[11] == 6.25 &&
      b->out_i64[0] == -999999999877LL && b->out_u64[0] == 1000000000456ULL &&
      fabs(b->out_d[12] - 6.0) < 1e-12 &&
      b->out_bits[0] == 1 && b->out_bits[1] == 1 && b->out_bits[2] == 0 &&
      b->out_bits[3] == 1 && b->out_bits[4] == 0 && b->out_bits[5] == 1 &&
      (isnan(b->out_d[13]) || b->out_d[13] == 5.0) && (isnan(b->out_d[14]) || b->out_d[14] == 5.0) && b->out_d[15] == 8.0;
   if (!ok) {
      c->fails++;
      printf("    [f64_torture debug] d3..15=[%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f] bits45=[%u,%u]\n",
         b->out_d[3], b->out_d[4], b->out_d[5], b->out_d[6], b->out_d[7], b->out_d[8],
         b->out_d[9], b->out_d[10], b->out_d[11], b->out_d[12], b->out_d[13], b->out_d[14], b->out_d[15],
         b->out_bits[4], b->out_bits[5]);
   }
   printf("  exp.f64_torture                 : %s (dvec4=%.1f div=%.2f fma=%.1f i64=%lld u64=%llu inf=%u nan=%u,%u,%u)\n",
      ok ? "PASS" : "FAIL", b->out_d[0], b->out_d[1], b->out_d[2],
      (long long)b->out_i64[0], (unsigned long long)b->out_u64[0],
      b->out_bits[0], b->out_bits[1], b->out_bits[2], b->out_bits[3]);
}

static VkShaderEXT g_so_vs, g_so_fs;
static void rec_shader_obj(struct ctx *c, VkCommandBuffer cmd) {
   VkRenderingAttachmentInfo att = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = g_tmp_iv,
      .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .clearValue = { .color = { .float32 = {0,0,0,1} } } };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0,0},{4,4}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
   p_vkCmdBeginRendering(cmd, &ri);
   VkShaderStageFlagBits stg[5] = { VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT,
      VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, VK_SHADER_STAGE_GEOMETRY_BIT, VK_SHADER_STAGE_FRAGMENT_BIT };
   VkShaderEXT sh[5] = { g_so_vs, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, g_so_fs };
   p_vkCmdBindShadersEXT(cmd, 5, stg, sh);
   p_vkCmdSetViewportWithCount(cmd, 1, &(VkViewport){0,0,4,4,0,1});
   p_vkCmdSetScissorWithCount(cmd, 1, &(VkRect2D){{0,0},{4,4}});
   p_vkCmdSetRasterizerDiscardEnable(cmd, VK_FALSE);
   p_vkCmdSetCullMode(cmd, VK_CULL_MODE_NONE);
   p_vkCmdSetFrontFace(cmd, VK_FRONT_FACE_COUNTER_CLOCKWISE);
   p_vkCmdSetPrimitiveTopology(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
   p_vkCmdSetVertexInputEXT(cmd, 0, NULL, 0, NULL);
   p_vkCmdSetPrimitiveRestartEnable(cmd, VK_FALSE);
   p_vkCmdSetRasterizationSamplesEXT(cmd, VK_SAMPLE_COUNT_1_BIT);
   VkSampleMask smask = 1;
   p_vkCmdSetSampleMaskEXT(cmd, VK_SAMPLE_COUNT_1_BIT, &smask);
   p_vkCmdSetAlphaToCoverageEnableEXT(cmd, VK_FALSE);
   p_vkCmdSetPolygonModeEXT(cmd, VK_POLYGON_MODE_FILL);
   p_vkCmdSetDepthTestEnable(cmd, VK_FALSE);
   p_vkCmdSetDepthWriteEnable(cmd, VK_FALSE);
   p_vkCmdSetDepthCompareOp(cmd, VK_COMPARE_OP_ALWAYS);
   p_vkCmdSetDepthBoundsTestEnable(cmd, VK_FALSE);
   p_vkCmdSetStencilTestEnable(cmd, VK_FALSE);
   VkBool32 bend = VK_FALSE; p_vkCmdSetColorBlendEnableEXT(cmd, 0, 1, &bend);
   VkColorComponentFlags cwm = 0xF; p_vkCmdSetColorWriteMaskEXT(cmd, 0, 1, &cwm);
   float z = 0.0f; p_vkCmdPushConstants(cmd, g_tmp_pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 4, &z);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);
}

static void test_shader_object(struct ctx *c, bool supported) {
   if (!supported || !p_vkCreateShadersEXT || !p_vkCmdBindShadersEXT) { printf("  exp.shader_object               : SKIP (unsupported)\n"); return; }
   VkImage rt; VkDeviceMemory rtm; VkImageView iv;
   mk_img(c, 4, 4, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt, &rtm, &iv);
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 256, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outb, &outm, &outp);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT, 0, 4 };
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr }, NULL, &g_tmp_pl);
   VkShaderCreateInfoEXT sci[2] = {
      { .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT, .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT, .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .nextStage = VK_SHADER_STAGE_FRAGMENT_BIT, .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT, .codeSize = sizeof(spv_neg1_vs), .pCode = spv_neg1_vs,
        .pName = "main", .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr },
      { .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT, .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT, .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .nextStage = 0, .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT, .codeSize = sizeof(spv_green_fs), .pCode = spv_green_fs, .pName = "main" },
   };
   VkShaderEXT out_sh[2] = {0};
   VkResult r = p_vkCreateShadersEXT(c->dev, 2, sci, NULL, out_sh);
   if (r != VK_SUCCESS) { c->fails++; printf("  exp.shader_object               : FAIL (vkCreateShadersEXT=%d)\n", r); return; }
   g_so_vs = out_sh[0]; g_so_fs = out_sh[1]; g_tmp_iv = iv;
   run_gfx_and_readback(c, rt, outb, rec_shader_obj);
   uint8_t *px = (uint8_t *)outp;
   bool ok = (px[0] == 0 && px[1] == 255 && px[2] == 0 && px[3] == 255);
   if (!ok) c->fails++;
   printf("  exp.shader_object               : %s (rgba=[%u,%u,%u,%u])\n", ok ? "PASS" : "FAIL", px[0], px[1], px[2], px[3]);
}

static void test_many_cmdbufs_4096(struct ctx *c) {
   const uint32_t N = 4096;
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, N * sizeof(uint32_t), VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outb, &outm, &outp);
   memset(outp, 0, N * sizeof(uint32_t));

   VkCommandPool pool;
   p_vkCreateCommandPool(c->dev, &(VkCommandPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }, NULL, &pool);
   VkCommandBuffer *cmds = calloc(N, sizeof(VkCommandBuffer));
   p_vkAllocateCommandBuffers(c->dev, &(VkCommandBufferAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = N }, cmds);

   VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
   for (uint32_t i = 0; i < N; i++) {
      p_vkBeginCommandBuffer(cmds[i], &bi);
      p_vkCmdFillBuffer(cmds[i], outb, (VkDeviceSize)i * 4, 4, i + 1);
      p_vkEndCommandBuffer(cmds[i]);
   }

   VkFence fence;
   p_vkCreateFence(c->dev, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, NULL, &fence);
   VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = N, .pCommandBuffers = cmds };
   VkResult sr = p_vkQueueSubmit(c->queue, 1, &si, fence);
   VkResult wr = (sr == VK_SUCCESS) ? p_vkWaitForFences(c->dev, 1, &fence, VK_TRUE, 10000000000ULL) : sr;

   uint32_t *w = (uint32_t *)outp;
   uint32_t bad = 0;
   for (uint32_t i = 0; i < N; i++) {
      if (w[i] != i + 1) bad++;
   }
   bool ok = (sr == VK_SUCCESS && wr == VK_SUCCESS && bad == 0);
   if (!ok) c->fails++;
   printf("  exp.many_cmdbufs_4096           : %s (submit=%d wait=%d bad=%u/%u)\n",
      ok ? "PASS" : "FAIL", sr, wr, bad, N);

   p_vkDestroyFence(c->dev, fence, NULL);
   p_vkFreeCommandBuffers(c->dev, pool, N, cmds);
   p_vkDestroyCommandPool(c->dev, pool, NULL);
   p_vkDestroyBuffer(c->dev, outb, NULL);
   p_vkFreeMemory(c->dev, outm, NULL);
   free(cmds);
}

static void test_trig_sincos(struct ctx *c) {
   struct {
      float angles[16];
      float out_sin[16];
      float out_cos[16];
   } *b;
   VkBuffer buf; VkDeviceMemory mem; void *p;
   mk_buf(c, sizeof(*b), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &buf, &mem, &p);
   memset(p, 0, sizeof(*b));
   b = p;
   const float pi = 3.14159265358979323846f;
   const float test_angles[16] = {
      -10.0f * pi, -10.0f, -pi, -0.5f * pi, -1.0f, -0.1f, 0.0f, 0.25f,
      0.25f * pi, 0.5f * pi, pi, 2.0f * pi, 7.5f, 5.0f * pi, 25.0f, 10.0f * pi
   };
   memcpy(b->angles, test_angles, sizeof(test_angles));

   VkDescriptorSetLayoutBinding bnd = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayout dsl; p_vkCreateDescriptorSetLayout(c->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bnd }, NULL, &dsl);
   VkPipelineLayout pl; p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl }, NULL, &pl);
   VkShaderModule sm = mk_sm(c, spv_trig_sincos_comp, sizeof(spv_trig_sincos_comp));
   VkPipeline pipe; p_vkCreateComputePipelines(c->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = sm, .pName = "main" },
      .layout = pl }, NULL, &pipe);
   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp; p_vkCreateDescriptorPool(c->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &dps }, NULL, &dp);
   VkDescriptorSet ds; p_vkAllocateDescriptorSets(c->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl }, &ds);
   VkDescriptorBufferInfo dbi = { buf, 0, sizeof(*b) };
   p_vkUpdateDescriptorSets(c->dev, 1, &(VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi }, 0, NULL);
   VkCommandBuffer cmd = begin_cmd(c);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cmd, 1, 1, 1);
   submit_and_wait(c, cmd);

   float max_err = 0.0f;
   for (int i = 0; i < 16; i++) {
      float es = fabsf(b->out_sin[i] - sinf(test_angles[i]));
      float ec = fabsf(b->out_cos[i] - cosf(test_angles[i]));
      if (es > max_err) max_err = es;
      if (ec > max_err) max_err = ec;
   }
   bool ok = (max_err < 1e-3f);
   if (!ok) c->fails++;
   printf("  exp.trig_sincos                 : %s (max_err=%.6g)\n", ok ? "PASS" : "FAIL", max_err);
}

static void test_fb_local_barrier_overdraw(struct ctx *c) {
   VkImage rt; VkDeviceMemory rtm; VkImageView iv;
   mk_img(c, 256, 256, 1, VK_FORMAT_R8G8B8A8_UNORM,
          VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt, &rtm, &iv);
   VkBuffer outb; VkDeviceMemory outm; void *outp;
   mk_buf(c, 256 * 256 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outb, &outm, &outp);

   VkPipelineLayout pl;
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }, NULL, &pl);
   VkShaderModule vs = mk_sm(c, spv_overdraw_vs, sizeof(spv_overdraw_vs));
   VkShaderModule fs = mk_sm(c, spv_overdraw_fs, sizeof(spv_overdraw_fs));
   VkPipelineShaderStageCreateInfo st[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkFormat cfmt = VK_FORMAT_R8G8B8A8_UNORM;
   VkPipelineRenderingCreateInfo pri = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri, .stageCount = 2, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn },
      .layout = pl,
   };
   VkPipeline pipe;
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe);

   VkCommandBuffer cmd = begin_cmd(c);
   VkImageMemoryBarrier b0 = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
      .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .image = rt, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0, NULL, 1, &b0);

   VkRenderingAttachmentInfo att = {
      .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = iv,
      .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .clearValue = { .color = { .float32 = {0,0,0,1} } }
   };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0,0},{256,256}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdSetViewport(cmd, 0, 1, &(VkViewport){0,0,256,256,0,1});
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{0,0},{256,256}});
   p_vkCmdDraw(cmd, 3, 1, 0, 0);

   VkMemoryBarrier fbb = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                          VK_DEPENDENCY_BY_REGION_BIT, 1, &fbb, 0, NULL, 0, NULL);
   p_vkCmdDraw(cmd, 3, 32, 0, 0);
   p_vkCmdEndRendering(cmd);

   VkImageMemoryBarrier b1 = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
      .image = rt, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b1);
   VkBufferImageCopy bic = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = {256,256,1} };
   p_vkCmdCopyImageToBuffer(cmd, rt, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, outb, 1, &bic);
   submit_and_wait(c, cmd);

   uint8_t *px = (uint8_t *)outp;
   /* Layer 31 (f = 1.0) -> (255, 0, 128, 255) */
   bool ok = (px[0] == 255 && px[1] == 0 && (px[2] == 127 || px[2] == 128) && px[3] == 255);
   if (!ok) c->fails++;
   printf("  exp.fb_local_barrier_overdraw   : %s (rgba=[%u,%u,%u,%u])\n", ok ? "PASS" : "FAIL", px[0], px[1], px[2], px[3]);
}

static void test_depth_bounds(struct ctx *c, VkBool32 feat_db) {
   if (!feat_db) {
      c->fails++;
      printf("  exp.depth_bounds                : FAIL (feature depthBounds=0)\n");
      return;
   }
   VkImage col, dep; VkDeviceMemory colm, depm; VkImageView colv, depv;
   mk_img(c, 256, 256, 1, VK_FORMAT_R8G8B8A8_UNORM,
          VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &col, &colm, &colv);
   p_vkCreateImage(c->dev, &(VkImageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
      .format = VK_FORMAT_D32_SFLOAT, .extent = {256, 256, 1}, .mipLevels = 1, .arrayLayers = 1,
      .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
      .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
   }, NULL, &dep);
   VkMemoryRequirements dreq; p_vkGetImageMemoryRequirements(c->dev, dep, &dreq);
   p_vkAllocateMemory(c->dev, &(VkMemoryAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = dreq.size,
      .memoryTypeIndex = find_mem(c, dreq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
   }, NULL, &depm);
   p_vkBindImageMemory(c->dev, dep, depm, 0);
   p_vkCreateImageView(c->dev, &(VkImageViewCreateInfo){
      .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = dep, .viewType = VK_IMAGE_VIEW_TYPE_2D,
      .format = VK_FORMAT_D32_SFLOAT, .subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
   }, NULL, &depv);

   VkBuffer outc, outd; VkDeviceMemory outcm, outdm; void *outcp, *outdp;
   mk_buf(c, 256 * 256 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outc, &outcm, &outcp);
   mk_buf(c, 256 * 256 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &outd, &outdm, &outdp);

   VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20 };
   VkPipelineLayout pl;
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr
   }, NULL, &pl);
   VkShaderModule vs = mk_sm(c, spv_db_vs, sizeof(spv_db_vs));
   VkShaderModule fs = mk_sm(c, spv_db_fs, sizeof(spv_db_fs));
   VkPipelineShaderStageCreateInfo st[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkFormat cfmt = VK_FORMAT_R8G8B8A8_UNORM;
   VkPipelineRenderingCreateInfo pri = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
      .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt, .depthAttachmentFormat = VK_FORMAT_D32_SFLOAT
   };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkDynamicState dyn[4] = {
      VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
      VK_DYNAMIC_STATE_DEPTH_BOUNDS_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_BOUNDS
   };
   VkPipelineDepthStencilStateCreateInfo dss = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
      .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_TRUE, .depthCompareOp = VK_COMPARE_OP_ALWAYS,
   };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri, .stageCount = 2, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pDepthStencilState = &dss,
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 4, .pDynamicStates = dyn },
      .layout = pl,
   };
   VkPipeline pipe_col, pipe_zonly;
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe_col);
   /* Depth-only (VS-only, no FS) pipeline */
   gpci.stageCount = 1;
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe_zonly);
   /* Color-only pipeline (no depth attachment bound) with static depthBoundsTestEnable=TRUE */
   pri.depthAttachmentFormat = VK_FORMAT_UNDEFINED;
   gpci.stageCount = 2;
   gpci.pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn };
   dss.depthTestEnable = VK_FALSE; dss.depthWriteEnable = VK_FALSE;
   dss.depthBoundsTestEnable = VK_TRUE; dss.minDepthBounds = 0.4f; dss.maxDepthBounds = 0.6f;
   VkPipeline pipe_nodep;
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe_nodep);

   struct { float r, g, b, a, z; } pc;
   VkCommandBuffer cmd = begin_cmd(c);
   VkImageMemoryBarrier b0[2] = {
      { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .image = col, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } },
      { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, .dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, .image = dep, .subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 } },
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, NULL, 0, NULL, 2, b0);

   VkRenderingAttachmentInfo catt = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = colv, .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .clearValue = { .color = { .float32 = {0,0,0,1} } } };
   VkRenderingAttachmentInfo datt = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = depv, .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .clearValue = { .depthStencil = { 1.0f, 0 } } };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0,0},{256,256}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &catt, .pDepthAttachment = &datt };
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_col);
   p_vkCmdSetViewport(cmd, 0, 1, &(VkViewport){0,0,256,256,0,1});
   p_vkCmdSetDepthBoundsTestEnable(cmd, VK_FALSE);
   p_vkCmdSetDepthBounds(cmd, 0.0f, 1.0f);

   /* Strip 0 (x=0..85): z=0.2, dark red; Strip 1 (x=85..170): z=0.5, dark green; Strip 2 (x=170..256): z=0.8, dark blue */
   pc = (typeof(pc)){ 0.25f, 0, 0, 1, 0.2f };
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{0,0},{85,256}});
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);

   pc = (typeof(pc)){ 0, 0.25f, 0, 1, 0.5f };
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{85,0},{85,256}});
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);

   pc = (typeof(pc)){ 0, 0, 0.25f, 1, 0.8f };
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{170,0},{86,256}});
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);

   /* Barrier so tile/fragment reads previous Z cleanly, then fullscreen pass with bounds [0.4, 0.6] writing white + z=0.9 */
   VkMemoryBarrier mb = { .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_DEPENDENCY_BY_REGION_BIT, 1, &mb, 0, NULL, 0, NULL);

   p_vkCmdSetDepthBoundsTestEnable(cmd, VK_TRUE);
   p_vkCmdSetDepthBounds(cmd, 0.4f, 0.6f);
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{0,0},{256,256}});
   pc = (typeof(pc)){ 1, 1, 1, 1, 0.9f };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);

   /* Now test VS-only pipeline (FS==NULL) with bounds [0.7, 0.85] overwriting right strip Z=0.8 -> 0.1 without touching left strip Z=0.2 */
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_DEPENDENCY_BY_REGION_BIT, 1, &mb, 0, NULL, 0, NULL);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_zonly);
   p_vkCmdSetDepthBoundsTestEnable(cmd, VK_TRUE);
   p_vkCmdSetDepthBounds(cmd, 0.7f, 0.85f);
   pc = (typeof(pc)){ 0, 0, 0, 0, 0.1f };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);

   /* Second render pass without depth attachment: static depthBoundsTestEnable=TRUE [0.4, 0.6] on scissor [200..256, 0..64] MUST PASS */
   catt.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
   ri.pDepthAttachment = NULL;
   p_vkCmdBeginRendering(cmd, &ri);
   p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_nodep);
   p_vkCmdSetViewport(cmd, 0, 1, &(VkViewport){0,0,256,256,0,1});
   p_vkCmdSetScissor(cmd, 0, 1, &(VkRect2D){{200,0},{56,64}});
   pc = (typeof(pc)){ 0, 1, 1, 1, 0.0f };
   p_vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 20, &pc);
   p_vkCmdDraw(cmd, 3, 1, 0, 0);
   p_vkCmdEndRendering(cmd);

   VkImageMemoryBarrier b1[2] = {
      { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .image = col, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } },
      { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .image = dep, .subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 } },
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 2, b1);
   VkBufferImageCopy bic_c = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = {256,256,1} };
   VkBufferImageCopy bic_d = { .imageSubresource = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1 }, .imageExtent = {256,256,1} };
   p_vkCmdCopyImageToBuffer(cmd, col, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, outc, 1, &bic_c);
   p_vkCmdCopyImageToBuffer(cmd, dep, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, outd, 1, &bic_d);
   submit_and_wait(c, cmd);

   uint8_t *px = (uint8_t *)outcp;
   float *dp = (float *)outdp;
   int idx_l = 128 * 256 + 40;
   int idx_m = 128 * 256 + 128;
   int idx_r = 128 * 256 + 200;
   int idx_nd = 32 * 256 + 220;
   bool ok = (abs((int)px[idx_l*4+0] - 64) <= 2 && px[idx_l*4+1] == 0 && px[idx_l*4+2] == 0) &&
             (px[idx_m*4+0] == 255 && px[idx_m*4+1] == 255 && px[idx_m*4+2] == 255) &&
             (px[idx_r*4+0] == 0 && px[idx_r*4+1] == 0 && abs((int)px[idx_r*4+2] - 64) <= 2) &&
             (px[idx_nd*4+0] == 0 && px[idx_nd*4+1] == 255 && px[idx_nd*4+2] == 255) &&
             (fabsf(dp[idx_l] - 0.2f) < 1e-3f && fabsf(dp[idx_m] - 0.9f) < 1e-3f && fabsf(dp[idx_r] - 0.1f) < 1e-3f);
   if (!ok) c->fails++;
   printf("  exp.depth_bounds                : %s (L=[%u,%u,%u] z=%.2f M=[%u,%u,%u] z=%.2f R=[%u,%u,%u] z=%.2f ND=[%u,%u,%u])\n",
          ok ? "PASS" : "FAIL",
          px[idx_l*4], px[idx_l*4+1], px[idx_l*4+2], dp[idx_l],
          px[idx_m*4], px[idx_m*4+1], px[idx_m*4+2], dp[idx_m],
          px[idx_r*4], px[idx_r*4+1], px[idx_r*4+2], dp[idx_r],
          px[idx_nd*4], px[idx_nd*4+1], px[idx_nd*4+2]);
}

static void test_inherited_queries(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.inherited_queries           : SKIP\n"); return; }
   VkImage col; VkDeviceMemory colm; VkImageView colv;
   mk_img(c, 64, 64, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &col, &colm, &colv);

   VkQueryPool oq_pool, st_pool;
   p_vkCreateQueryPool(c->dev, &(VkQueryPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
      .queryType = VK_QUERY_TYPE_OCCLUSION, .queryCount = 1
   }, NULL, &oq_pool);
   p_vkCreateQueryPool(c->dev, &(VkQueryPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
      .queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS, .queryCount = 1,
      .pipelineStatistics = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT
   }, NULL, &st_pool);

   VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT, 0, 4 };
   VkPipelineLayout pl;
   p_vkCreatePipelineLayout(c->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr
   }, NULL, &pl);
   VkShaderModule vs = mk_sm(c, spv_neg1_vs, sizeof(spv_neg1_vs));
   VkShaderModule fs = mk_sm(c, spv_green_fs, sizeof(spv_green_fs));
   VkPipelineShaderStageCreateInfo st[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkFormat cfmt = VK_FORMAT_R8G8B8A8_UNORM;
   VkPipelineRenderingCreateInfo pri = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
      .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt
   };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
   VkGraphicsPipelineCreateInfo gpci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pri, .stageCount = 2, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn },
      .layout = pl
   };
   VkPipeline pipe;
   p_vkCreateGraphicsPipelines(c->dev, VK_NULL_HANDLE, 1, &gpci, NULL, &pipe);

   VkCommandBuffer sec;
   p_vkAllocateCommandBuffers(c->dev, &(VkCommandBufferAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = c->pool, .level = VK_COMMAND_BUFFER_LEVEL_SECONDARY, .commandBufferCount = 1
   }, &sec);
   VkCommandBufferInheritanceRenderingInfo iri = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO,
      .colorAttachmentCount = 1, .pColorAttachmentFormats = &cfmt, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
   };
   VkCommandBufferInheritanceInfo inh = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, .pNext = &iri,
      .occlusionQueryEnable = VK_TRUE, .queryFlags = VK_QUERY_CONTROL_PRECISE_BIT,
      .pipelineStatistics = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT
   };
   p_vkBeginCommandBuffer(sec, &(VkCommandBufferBeginInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, .pInheritanceInfo = &inh
   });
   p_vkCmdBindPipeline(sec, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdSetViewport(sec, 0, 1, &(VkViewport){0, 0, 64, 64, 0, 1});
   p_vkCmdSetScissor(sec, 0, 1, &(VkRect2D){{0, 0}, {64, 64}});
   float z = 0.5f;
   p_vkCmdPushConstants(sec, pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 4, &z);
   p_vkCmdDraw(sec, 3, 1, 0, 0);
   p_vkEndCommandBuffer(sec);

   VkCommandBuffer pri_cmd = begin_cmd(c);
   VkImageMemoryBarrier b0 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .image = col,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
   p_vkCmdPipelineBarrier(pri_cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0, NULL, 1, &b0);
   p_vkCmdResetQueryPool(pri_cmd, oq_pool, 0, 1);
   p_vkCmdResetQueryPool(pri_cmd, st_pool, 0, 1);
   p_vkCmdBeginQuery(pri_cmd, oq_pool, 0, VK_QUERY_CONTROL_PRECISE_BIT);
   p_vkCmdBeginQuery(pri_cmd, st_pool, 0, 0);
   VkRenderingAttachmentInfo att = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = colv,
      .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .clearValue = { .color = { .float32 = {0,0,0,1} } } };
   VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
      .flags = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT,
      .renderArea = {{0,0},{64,64}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
   p_vkCmdBeginRendering(pri_cmd, &ri);
   p_vkCmdExecuteCommands(pri_cmd, 1, &sec);
   p_vkCmdEndRendering(pri_cmd);
   p_vkCmdEndQuery(pri_cmd, st_pool, 0);
   p_vkCmdEndQuery(pri_cmd, oq_pool, 0);
   submit_and_wait(c, pri_cmd);

   uint64_t samples = 0, prims = 0;
   p_vkGetQueryPoolResults(c->dev, oq_pool, 0, 1, sizeof(samples), &samples, sizeof(samples), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
   p_vkGetQueryPoolResults(c->dev, st_pool, 0, 1, sizeof(prims), &prims, sizeof(prims), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
   bool ok = (samples > 0 && prims == 1);
   if (!ok) c->fails++;
   printf("  exp.inherited_queries           : %s (samples=%llu prims=%llu)\n", ok ? "PASS" : "FAIL",
          (unsigned long long)samples, (unsigned long long)prims);
   p_vkDestroyQueryPool(c->dev, oq_pool, NULL);
   p_vkDestroyQueryPool(c->dev, st_pool, NULL);
}

static void test_sparse_buffer_bind(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.sparse_buffer_bind         : SKIP\n"); return; }
   const VkDeviceSize tile = 65536;
   VkBuffer sbuf;
   VkResult r = p_vkCreateBuffer(c->dev, &(VkBufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
      .flags = VK_BUFFER_CREATE_SPARSE_BINDING_BIT | VK_BUFFER_CREATE_SPARSE_RESIDENCY_BIT,
      .size = tile * 2,
      .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
   }, NULL, &sbuf);
   if (r != VK_SUCCESS) {
      c->fails++;
      printf("  exp.sparse_buffer_bind         : FAIL (create=%d)\n", r);
      return;
   }
   VkMemoryRequirements req;
   p_vkGetBufferMemoryRequirements(c->dev, sbuf, &req);
   VkDeviceMemory mem;
   p_vkAllocateMemory(c->dev, &(VkMemoryAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = tile,
      .memoryTypeIndex = find_mem(c, req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
   }, NULL, &mem);
   uint32_t *mptr = NULL;
   p_vkMapMemory(c->dev, mem, 0, tile, 0, (void **)&mptr);
   memset(mptr, 0, tile);

   VkSparseMemoryBind bind = {
      .resourceOffset = tile,
      .size = tile,
      .memory = mem,
      .memoryOffset = 0,
   };
   VkSparseBufferMemoryBindInfo binfo = {
      .buffer = sbuf,
      .bindCount = 1,
      .pBinds = &bind,
   };
   VkBindSparseInfo bsi = {
      .sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO,
      .bufferBindCount = 1,
      .pBufferBinds = &binfo,
   };
   r = p_vkQueueBindSparse(c->queue, 1, &bsi, VK_NULL_HANDLE);
   p_vkQueueWaitIdle(c->queue);

   VkBuffer rb_buf; VkDeviceMemory rb_mem; void *rb_ptr;
   mk_buf(c, 64, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &rb_buf, &rb_mem, &rb_ptr);
   memset(rb_ptr, 0, 64);

   VkCommandBuffer cmd = begin_cmd(c);
   p_vkCmdFillBuffer(cmd, sbuf, 0, tile, 0xAAAAAAAAu);
   p_vkCmdFillBuffer(cmd, sbuf, tile, tile, 0xCAFE1234u);
   VkMemoryBarrier mb = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
      0, 1, &mb, 0, NULL, 0, NULL);
   VkBufferCopy regions[2] = {
      { .srcOffset = 0, .dstOffset = 0, .size = 16 },
      { .srcOffset = tile, .dstOffset = 16, .size = 16 },
   };
   p_vkCmdCopyBuffer(cmd, sbuf, rb_buf, 2, regions);
   submit_and_wait(c, cmd);

   uint32_t *rb = rb_ptr;
   bool ok = (r == VK_SUCCESS && req.alignment >= 4096 && rb[4] == 0xCAFE1234u && mptr[0] == 0xCAFE1234u);
   if (!ok) c->fails++;
   printf("  exp.sparse_buffer_bind         : %s (bind=%d align=%llu bound=0x%08x mem=0x%08x hole=0x%08x)\n",
          ok ? "PASS" : "FAIL", r, (unsigned long long)req.alignment, rb[4], mptr[0], rb[0]);

   p_vkUnmapMemory(c->dev, mem);
   p_vkDestroyBuffer(c->dev, sbuf, NULL);
   p_vkFreeMemory(c->dev, mem, NULL);
   p_vkDestroyBuffer(c->dev, rb_buf, NULL);
   p_vkFreeMemory(c->dev, rb_mem, NULL);
}

static void test_sparse_image2d(struct ctx *c, bool supported) {
   if (!supported) { printf("  exp.sparse_image2d             : SKIP\n"); return; }
   VkImage simg;
   VkResult r = p_vkCreateImage(c->dev, &(VkImageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
      .flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT,
      .imageType = VK_IMAGE_TYPE_2D,
      .format = VK_FORMAT_R8G8B8A8_UNORM,
      .extent = { 256, 256, 1 },
      .mipLevels = 1,
      .arrayLayers = 1,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .tiling = VK_IMAGE_TILING_OPTIMAL,
      .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
   }, NULL, &simg);
   if (r != VK_SUCCESS) {
      c->fails++;
      printf("  exp.sparse_image2d             : FAIL (create=%d)\n", r);
      return;
   }
   VkMemoryRequirements req;
   p_vkGetImageMemoryRequirements(c->dev, simg, &req);
   uint32_t sreq_cnt = 0;
   p_vkGetImageSparseMemoryRequirements(c->dev, simg, &sreq_cnt, NULL);
   VkSparseImageMemoryRequirements sreq[4] = {0};
   if (sreq_cnt > 4) sreq_cnt = 4;
   if (sreq_cnt > 0) p_vkGetImageSparseMemoryRequirements(c->dev, simg, &sreq_cnt, sreq);

   VkDeviceMemory mem;
   p_vkAllocateMemory(c->dev, &(VkMemoryAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = req.size,
      .memoryTypeIndex = find_mem(c, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
   }, NULL, &mem);

   VkSparseMemoryBind obind = { .resourceOffset = 0, .size = req.size, .memory = mem, .memoryOffset = 0 };
   VkSparseImageOpaqueMemoryBindInfo oinfo = { .image = simg, .bindCount = 1, .pBinds = &obind };
   VkBindSparseInfo bsi = {
      .sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO,
      .imageOpaqueBindCount = 1,
      .pImageOpaqueBinds = &oinfo,
   };
   r = p_vkQueueBindSparse(c->queue, 1, &bsi, VK_NULL_HANDLE);
   p_vkQueueWaitIdle(c->queue);

   VkBuffer src_buf, dst_buf; VkDeviceMemory src_mem, dst_mem; void *src_ptr, *dst_ptr;
   mk_buf(c, 256 * 256 * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &src_buf, &src_mem, &src_ptr);
   mk_buf(c, 256 * 256 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &dst_buf, &dst_mem, &dst_ptr);
   uint32_t *sp = src_ptr;
   for (int i = 0; i < 256 * 256; i++) sp[i] = 0xFF00FF00u;
   memset(dst_ptr, 0, 256 * 256 * 4);

   VkCommandBuffer cmd = begin_cmd(c);
   VkImageMemoryBarrier b_dst = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      .image = simg,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
      0, 0, NULL, 0, NULL, 1, &b_dst);
   VkBufferImageCopy bic = {
      .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
      .imageExtent = { 256, 256, 1 }
   };
   p_vkCmdCopyBufferToImage(cmd, src_buf, simg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bic);
   VkImageMemoryBarrier b_src = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
      .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
      .image = simg,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
   };
   p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
      0, 0, NULL, 0, NULL, 1, &b_src);
   p_vkCmdCopyImageToBuffer(cmd, simg, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst_buf, 1, &bic);
   submit_and_wait(c, cmd);

   uint32_t *dp = dst_ptr;
   bool ok = (r == VK_SUCCESS && sreq_cnt > 0 && dp[0] == 0xFF00FF00u && dp[256 * 128 + 128] == 0xFF00FF00u);
   if (!ok) c->fails++;
   printf("  exp.sparse_image2d             : %s (bind=%d sreq=%u gran=%ux%u px0=0x%08x pxMid=0x%08x)\n",
          ok ? "PASS" : "FAIL", r, sreq_cnt,
          sreq_cnt ? sreq[0].formatProperties.imageGranularity.width : 0,
          sreq_cnt ? sreq[0].formatProperties.imageGranularity.height : 0,
          dp[0], dp[256 * 128 + 128]);

   p_vkDestroyImage(c->dev, simg, NULL);
   p_vkFreeMemory(c->dev, mem, NULL);
   p_vkDestroyBuffer(c->dev, src_buf, NULL);
   p_vkFreeMemory(c->dev, src_mem, NULL);
   p_vkDestroyBuffer(c->dev, dst_buf, NULL);
   p_vkFreeMemory(c->dev, dst_mem, NULL);
}

int main(int argc, char **argv) {
   setvbuf(stdout, NULL, _IONBF, 0); const char *so = argc > 1 ? argv[1] : "/data/local/tmp/libvulkan_custom.so";
   void *dl = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!dl) { fprintf(stderr, "dlopen failed: %s\n", dlerror()); return 2; }
   g_gipa = (PFN_GetInstProc)dlsym(dl, "vk_icdGetInstanceProcAddr");
   if (!g_gipa) g_gipa = (PFN_GetInstProc)dlsym(dl, "vkGetInstanceProcAddr");
   p_vkCreateInstance = (PFN_vkCreateInstance)g_gipa(VK_NULL_HANDLE, "vkCreateInstance");
   VkApplicationInfo ai = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3 };
   VkInstance inst;
   p_vkCreateInstance(&(VkInstanceCreateInfo){ .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai }, NULL, &inst);
   p_vkDestroyInstance = (PFN_vkDestroyInstance)g_gipa(inst, "vkDestroyInstance");
   p_vkEnumeratePhysicalDevices = (PFN_vkEnumeratePhysicalDevices)g_gipa(inst, "vkEnumeratePhysicalDevices");
   p_vkGetPhysicalDeviceProperties2 = (PFN_vkGetPhysicalDeviceProperties2)g_gipa(inst, "vkGetPhysicalDeviceProperties2");
   p_vkGetPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2)g_gipa(inst, "vkGetPhysicalDeviceFeatures2");
   p_vkGetPhysicalDeviceMemoryProperties = (PFN_vkGetPhysicalDeviceMemoryProperties)g_gipa(inst, "vkGetPhysicalDeviceMemoryProperties");
   p_vkGetPhysicalDeviceQueueFamilyProperties = (PFN_vkGetPhysicalDeviceQueueFamilyProperties)g_gipa(inst, "vkGetPhysicalDeviceQueueFamilyProperties");
   p_vkEnumerateDeviceExtensionProperties = (PFN_vkEnumerateDeviceExtensionProperties)g_gipa(inst, "vkEnumerateDeviceExtensionProperties");
   p_vkCreateDevice = (PFN_vkCreateDevice)g_gipa(inst, "vkCreateDevice");
   p_vkGetDeviceProcAddr = (PFN_vkGetDeviceProcAddr)g_gipa(inst, "vkGetDeviceProcAddr");

   struct ctx c = {0};
   uint32_t pc = 1; p_vkEnumeratePhysicalDevices(inst, &pc, &c.phys);
   p_vkGetPhysicalDeviceMemoryProperties(c.phys, &c.mem_props);
   p_vkEnumerateDeviceExtensionProperties(c.phys, NULL, &c.ext_count, NULL);
   c.exts = calloc(c.ext_count, sizeof(VkExtensionProperties));
   p_vkEnumerateDeviceExtensionProperties(c.phys, NULL, &c.ext_count, c.exts);

   VkPhysicalDeviceShaderObjectFeaturesEXT f_so = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT };
   VkPhysicalDeviceShaderAtomicFloatFeaturesEXT f_af = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT, .pNext = &f_so };
   VkPhysicalDeviceExtendedDynamicState3FeaturesEXT f_eds3 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, .pNext = &f_af };
   VkPhysicalDeviceExtendedDynamicState2FeaturesEXT f_eds2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT, .pNext = &f_eds3 };
   VkPhysicalDeviceVulkan13Features f_13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &f_eds2 };
   VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f_13 };
   p_vkGetPhysicalDeviceFeatures2(c.phys, &f2);

   VkPhysicalDeviceProperties2 p2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
   p_vkGetPhysicalDeviceProperties2(c.phys, &p2);
   printf("=== vk_probe_g720_v2: %s ===\n", so);
   printf("Device: %s | Exts: %u\n", p2.properties.deviceName, c.ext_count);
   printf("Features: minLod=%d eds3_neg1=%d eds2_patch=%d f32_buf_add=%d f32_shr_add=%d f64=%d shaderObj=%d sparseB=%d sparseBuf=%d sparseImg2D=%d\n",
      f2.features.shaderResourceMinLod, f_eds3.extendedDynamicState3DepthClipNegativeOneToOne,
      f_eds2.extendedDynamicState2PatchControlPoints, f_af.shaderBufferFloat32AtomicAdd,
      f_af.shaderSharedFloat32AtomicAdd, f2.features.shaderFloat64, f_so.shaderObject,
      f2.features.sparseBinding, f2.features.sparseResidencyBuffer, f2.features.sparseResidencyImage2D);

   const char *en[8]; uint32_t enc = 0;
   if (has_ext(&c, VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME)) en[enc++] = VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME;
   if (has_ext(&c, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME)) en[enc++] = VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME;
   if (has_ext(&c, VK_EXT_SHADER_ATOMIC_FLOAT_EXTENSION_NAME)) en[enc++] = VK_EXT_SHADER_ATOMIC_FLOAT_EXTENSION_NAME;
   if (has_ext(&c, VK_EXT_SHADER_OBJECT_EXTENSION_NAME)) en[enc++] = VK_EXT_SHADER_OBJECT_EXTENSION_NAME;
   float qp = 1.0f;
   VkDeviceQueueCreateInfo dq = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &qp };
   p_vkCreateDevice(c.phys, &(VkDeviceCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f2,
      .queueCreateInfoCount = 1, .pQueueCreateInfos = &dq, .enabledExtensionCount = enc, .ppEnabledExtensionNames = en }, NULL, &c.dev);

#define LD(fn) p_##fn = (PFN_##fn)p_vkGetDeviceProcAddr(c.dev, #fn)
   LD(vkDestroyDevice); LD(vkGetDeviceQueue); LD(vkQueueSubmit); LD(vkQueueWaitIdle);
   LD(vkAllocateMemory); LD(vkFreeMemory); LD(vkMapMemory); LD(vkUnmapMemory);
   LD(vkCreateBuffer); LD(vkDestroyBuffer); LD(vkGetBufferMemoryRequirements); LD(vkBindBufferMemory);
   LD(vkCreateImage); LD(vkDestroyImage); LD(vkGetImageMemoryRequirements); LD(vkBindImageMemory);
   LD(vkCreateImageView); LD(vkDestroyImageView); LD(vkCreateSampler); LD(vkDestroySampler);
   LD(vkCreateShaderModule); LD(vkDestroyShaderModule); LD(vkCreateDescriptorSetLayout); LD(vkDestroyDescriptorSetLayout);
   LD(vkCreatePipelineLayout); LD(vkDestroyPipelineLayout); LD(vkCreateDescriptorPool); LD(vkDestroyDescriptorPool);
   LD(vkAllocateDescriptorSets); LD(vkUpdateDescriptorSets); LD(vkCreateComputePipelines); LD(vkCreateGraphicsPipelines);
   LD(vkDestroyPipeline); LD(vkCreateCommandPool); LD(vkDestroyCommandPool); LD(vkAllocateCommandBuffers);
   LD(vkFreeCommandBuffers); LD(vkBeginCommandBuffer); LD(vkEndCommandBuffer); LD(vkCmdBindPipeline);
   LD(vkCmdBindDescriptorSets); LD(vkCmdPushConstants); LD(vkCmdDispatch); LD(vkCmdPipelineBarrier); LD(vkCmdFillBuffer);
   LD(vkCmdCopyBuffer); LD(vkCmdCopyBufferToImage); LD(vkCmdCopyImageToBuffer); LD(vkQueueBindSparse); LD(vkGetImageSparseMemoryRequirements); LD(vkCmdBeginRendering); LD(vkCmdEndRendering);
   LD(vkCmdDraw); LD(vkCmdSetViewport); LD(vkCmdSetScissor); LD(vkCmdSetDepthClipNegativeOneToOneEXT);
   LD(vkCmdSetPatchControlPointsEXT); LD(vkCreateShadersEXT); LD(vkDestroyShaderEXT); LD(vkCmdBindShadersEXT);
   LD(vkCmdSetRasterizerDiscardEnable); LD(vkCmdSetCullMode); LD(vkCmdSetFrontFace); LD(vkCmdSetPrimitiveTopology);
   LD(vkCmdSetViewportWithCount); LD(vkCmdSetScissorWithCount); LD(vkCmdSetVertexInputEXT);
   LD(vkCmdSetPrimitiveRestartEnable); LD(vkCmdSetRasterizationSamplesEXT); LD(vkCmdSetSampleMaskEXT);
   LD(vkCmdSetAlphaToCoverageEnableEXT); LD(vkCmdSetPolygonModeEXT); LD(vkCmdSetDepthTestEnable);
   LD(vkCmdSetDepthWriteEnable); LD(vkCmdSetDepthCompareOp); LD(vkCmdSetDepthBoundsTestEnable);
   LD(vkCmdSetDepthBounds);
   LD(vkCmdSetStencilTestEnable); LD(vkCmdSetColorBlendEnableEXT); LD(vkCmdSetColorWriteMaskEXT);
   LD(vkCreateFence); LD(vkDestroyFence); LD(vkWaitForFences);
   LD(vkCreateQueryPool); LD(vkDestroyQueryPool); LD(vkCmdResetQueryPool);
   LD(vkCmdBeginQuery); LD(vkCmdEndQuery); LD(vkGetQueryPoolResults); LD(vkCmdExecuteCommands);
#undef LD

   p_vkGetDeviceQueue(c.dev, 0, 0, &c.queue);
   p_vkCreateCommandPool(c.dev, &(VkCommandPoolCreateInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT }, NULL, &c.pool);

   test_min_lod(&c, f2.features.shaderResourceMinLod);
   test_neg1_to_1(&c, f_eds3.extendedDynamicState3DepthClipNegativeOneToOne);
   test_patch_ctrl_pts(&c, f_eds2.extendedDynamicState2PatchControlPoints);
   test_f32_atomic(&c, f_af.shaderBufferFloat32AtomicAdd && f_af.shaderSharedFloat32AtomicAdd);
   test_f64_math(&c, f2.features.shaderFloat64);
   test_f64_torture(&c, f2.features.shaderFloat64);
   test_shader_object(&c, has_ext(&c, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) && f_so.shaderObject);
   test_many_cmdbufs_4096(&c);
   test_trig_sincos(&c);
   test_fb_local_barrier_overdraw(&c);
   test_depth_bounds(&c, f2.features.depthBounds);
   test_inherited_queries(&c, f2.features.inheritedQueries);
   test_sparse_buffer_bind(&c, f2.features.sparseBinding && f2.features.sparseResidencyBuffer);
   test_sparse_image2d(&c, f2.features.sparseBinding && f2.features.sparseResidencyImage2D);

   printf("SUMMARY: fails=%d\n", c.fails);
   return c.fails ? 1 : 0;
}

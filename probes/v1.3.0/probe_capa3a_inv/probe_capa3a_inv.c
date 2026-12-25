/* SPDX-License-Identifier: MIT
 * Adversarial invariant probe for VegaVK Capa 3A (Compilador C sin Kraid).
 */
#define _POSIX_C_SOURCE 200809L
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vulkan/vulkan.h>
#include "gen/inv_shaders.h"

#define ST(n) .sType = VK_STRUCTURE_TYPE_##n
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define VK(call) do { VkResult r_ = (call); if (r_ != VK_SUCCESS) { fprintf(stderr, "FAIL line %d: %s = %d\n", __LINE__, #call, r_); exit(1); } } while (0)

#define DEV_CALLS(X) \
  X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(BindBufferMemory) \
  X(CreateImage) X(DestroyImage) X(GetImageMemoryRequirements) X(BindImageMemory) \
  X(CreateImageView) X(DestroyImageView) X(CreateRenderPass) X(DestroyRenderPass) \
  X(CreateFramebuffer) X(DestroyFramebuffer) X(AllocateMemory) X(FreeMemory) \
  X(MapMemory) X(UnmapMemory) X(GetDeviceQueue) X(CreateCommandPool) X(DestroyCommandPool) \
  X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreateDescriptorPool) X(DestroyDescriptorPool) \
  X(CreatePipelineLayout) X(DestroyPipelineLayout) X(AllocateDescriptorSets) X(UpdateDescriptorSets) \
  X(CreateShaderModule) X(DestroyShaderModule) X(CreateComputePipelines) X(CreateGraphicsPipelines) \
  X(DestroyPipeline) X(AllocateCommandBuffers) X(FreeCommandBuffers) X(BeginCommandBuffer) \
  X(EndCommandBuffer) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdPushConstants) \
  X(CmdDispatch) X(CmdPipelineBarrier) X(CmdBeginRenderPass) X(CmdEndRenderPass) \
  X(CmdDraw) X(CreateFence) X(DestroyFence) X(QueueSubmit) X(WaitForFences) X(DeviceWaitIdle) X(DestroyDevice)

#define DECL(n) static PFN_vk##n vk##n;
DEV_CALLS(DECL)

static VkDevice dev;
static VkQueue queue;
static VkCommandPool pool;
static VkPhysicalDeviceMemoryProperties mem;
static unsigned g_fails = 0;

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec * 1e-6;
}

static uint32_t find_mem(uint32_t bits, VkMemoryPropertyFlags flags) {
    for (uint32_t i = 0; i < mem.memoryTypeCount; i++) {
        if ((bits & (1u << i)) && (mem.memoryTypes[i].propertyFlags & flags) == flags)
            return i;
    }
    fprintf(stderr, "FAIL no mem type for bits=0x%x flags=0x%x\n", bits, flags);
    exit(1);
}

static VkDeviceMemory alloc_mem(VkMemoryRequirements req, VkMemoryPropertyFlags flags, VkDeviceSize extra) {
    VkDeviceMemory m;
    VK(vkAllocateMemory(dev, &(VkMemoryAllocateInfo){ST(MEMORY_ALLOCATE_INFO),
        .allocationSize = req.size + extra,
        .memoryTypeIndex = find_mem(req.memoryTypeBits, flags)}, NULL, &m));
    return m;
}

struct buf {
    VkBuffer h;
    VkDeviceMemory m;
    uint32_t *ptr;
    VkDeviceSize size;
    VkDeviceSize alloc_size;
};

static struct buf make_buf(VkDeviceSize size, VkBufferUsageFlags usage, VkDeviceSize extra_canary) {
    struct buf b = {.size = size};
    VK(vkCreateBuffer(dev, &(VkBufferCreateInfo){ST(BUFFER_CREATE_INFO), .size = size, .usage = usage}, NULL, &b.h));
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(dev, b.h, &req);
    b.alloc_size = req.size + extra_canary;
    b.m = alloc_mem(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, extra_canary);
    VK(vkBindBufferMemory(dev, b.h, b.m, 0));
    void *p = NULL;
    VK(vkMapMemory(dev, b.m, 0, b.alloc_size, 0, &p));
    b.ptr = p;
    return b;
}

static void free_buf(struct buf b) {
    vkUnmapMemory(dev, b.m);
    vkDestroyBuffer(dev, b.h, NULL);
    vkFreeMemory(dev, b.m, NULL);
}

static void submit_and_wait(VkCommandBuffer cmd) {
    VkFence f;
    VK(vkCreateFence(dev, &(VkFenceCreateInfo){ST(FENCE_CREATE_INFO)}, NULL, &f));
    VK(vkQueueSubmit(queue, 1, &(VkSubmitInfo){ST(SUBMIT_INFO), .commandBufferCount = 1, .pCommandBuffers = &cmd}, f));
    VkResult r = vkWaitForFences(dev, 1, &f, VK_TRUE, 20000000000ull);
    if (r != VK_SUCCESS) {
        fprintf(stderr, "FAIL fence wait = %d\n", r);
        exit(1);
    }
    vkDestroyFence(dev, f, NULL);
}

static VkShaderModule make_mod(const uint32_t *spv, size_t bytes) {
    VkShaderModule m;
    VK(vkCreateShaderModule(dev, &(VkShaderModuleCreateInfo){ST(SHADER_MODULE_CREATE_INFO),
        .codeSize = bytes, .pCode = spv}, NULL, &m));
    return m;
}

static uint32_t sample_u32(uint32_t i) {
    uint32_t x = i * 0xabc21795u + 0x15d316b7u;
    return (x ^ (x >> 15)) * 0x1927bac5u;
}

static void run_robust_read(int has_r2) {
    const uint32_t N = 64;
    struct buf bufs[4];
    for (int k = 0; k < 4; k++) {
        bufs[k] = make_buf(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 4096 - N * 4);
        for (uint32_t i = 0; i < 4096 / 4; i++)
            bufs[k].ptr[i] = (i < N) ? sample_u32(k * 1000u + i) : 0xdeadbeefu;
    }
    struct buf out = make_buf(32 * 16 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    memset(out.ptr, 0xaa, 32 * 16 * 4);

    VkDescriptorSetLayoutBinding bnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){
        ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = bnd}, NULL, &sl));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){
        ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl,
        .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}, NULL, &pl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){
        ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){
        ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[4];
    for (int k = 0; k < 4; k++) bi[k] = (VkDescriptorBufferInfo){bufs[k].h, 0, N * 4};
    VkDescriptorBufferInfo bo = {out.h, 0, 32 * 16 * 4};
    VkWriteDescriptorSet w[2] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 4, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = bi},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bo},
    };
    vkUpdateDescriptorSets(dev, 2, w, 0, NULL);

    VkShaderModule mod = make_mod(spv_robust_read, sizeof(spv_robust_read));
    VkPipelineRobustnessCreateInfoEXT rci = {
        ST(PIPELINE_ROBUSTNESS_CREATE_INFO_EXT),
        .storageBuffers = has_r2 ? VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_2_EXT
                                 : VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_EXT,
    };
    VkComputePipelineCreateInfo pci = {
        ST(COMPUTE_PIPELINE_CREATE_INFO),
        .pNext = has_r2 ? &rci : NULL,
        .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"},
    };
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &pci, NULL, &pipe));

    uint32_t bad = 0;
    for (uint32_t bidx = 0; bidx < 4; bidx++) {
        memset(out.ptr, 0xaa, 32 * 16 * 4);
        uint32_t pc[4] = {0, 64, bidx, 0};
        VkCommandBuffer cmd;
        VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
        VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
        vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, pc);
        vkCmdDispatch(cmd, 1, 1, 1);
        VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
        VK(vkEndCommandBuffer(cmd));
        submit_and_wait(cmd);
        vkFreeCommandBuffers(dev, pool, 1, &cmd);

        for (uint32_t g = 0; g < 32; g++) {
            uint32_t base = g * 16;
            for (uint32_t i = 0; i < 4; i++) {
                uint32_t exp_a = sample_u32(bidx * 1000u + 4 + i);
                if (out.ptr[base + i] != exp_a && ++bad <= 5)
                    printf("FAIL robust_read b=%u g=%u inbounds[%u] got=%08x exp=%08x\n", bidx, g, i, out.ptr[base+i], exp_a);
                // OOB read: under r2 MUST be 0; under r1 must be 0 or in-bounds value (never canary 0xdeadbeef!)
                uint32_t got_o = out.ptr[base + 4 + i];
                if (has_r2 ? (got_o != 0) : (got_o == 0xdeadbeefu)) {
                    if (++bad <= 5)
                        printf("FAIL robust_read b=%u g=%u oob[%u] got=%08x (canary/nonzero!)\n", bidx, g, i, got_o);
                }
                uint32_t idx = g * 4 + i;
                uint32_t got_d = out.ptr[base + 8 + i];
                if (idx < N) {
                    uint32_t exp_d = sample_u32(bidx * 1000u + idx);
                    if (got_d != exp_d && ++bad <= 5)
                        printf("FAIL robust_read b=%u g=%u div_in[%u] got=%08x exp=%08x\n", bidx, g, i, got_d, exp_d);
                } else {
                    if (has_r2 ? (got_d != 0) : (got_d == 0xdeadbeefu)) {
                        if (++bad <= 5)
                            printf("FAIL robust_read b=%u g=%u div_oob[%u] got=%08x\n", bidx, g, i, got_d);
                    }
                }
            }
            for (uint32_t i = 0; i < 4; i++) {
                uint32_t idx = 62 + i;
                uint32_t got_s = out.ptr[base + 12 + i];
                if (idx < N) {
                    uint32_t exp_s = sample_u32(bidx * 1000u + idx);
                    if (got_s != exp_s && ++bad <= 5)
                        printf("FAIL robust_read b=%u g=%u straddle_in[%u] got=%08x exp=%08x\n", bidx, g, i, got_s, exp_s);
                } else {
                    if (has_r2 ? (got_s != 0) : (got_s == 0xdeadbeefu)) {
                        if (++bad <= 5)
                            printf("FAIL robust_read b=%u g=%u straddle_oob[%u] got=%08x\n", bidx, g, i, got_s);
                    }
                }
            }
        }
    }
    printf("%s robust_read(r2=%d) bad=%u\n", bad ? "FAIL" : "PASS", has_r2, bad);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    for (int k = 0; k < 4; k++) free_buf(bufs[k]);
    free_buf(out);
}

static void run_robust_write_atomic(int has_r2) {
    const uint32_t N = 64;
    struct buf tgt = make_buf(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 4096 - N * 4);
    for (uint32_t i = 0; i < 4096 / 4; i++) tgt.ptr[i] = 0xdeadbeefu;
    struct buf out = make_buf(64 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    memset(out.ptr, 0xaa, 64 * 4);

    VkDescriptorSetLayoutBinding bnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = bnd}, NULL, &sl));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}, NULL, &pl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[2] = {{tgt.h, 0, N * 4}, {out.h, 0, 64 * 4}};
    VkWriteDescriptorSet w[2] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[0]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[1]},
    };
    vkUpdateDescriptorSets(dev, 2, w, 0, NULL);

    VkShaderModule mod = make_mod(spv_robust_write_atomic, sizeof(spv_robust_write_atomic));
    VkPipelineRobustnessCreateInfoEXT rci = {
        ST(PIPELINE_ROBUSTNESS_CREATE_INFO_EXT),
        .storageBuffers = has_r2 ? VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_2_EXT
                                 : VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_EXT,
    };
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .pNext = has_r2 ? &rci : NULL, .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"}}, NULL, &pipe));

    uint32_t pc[4] = {0, 64, 0, 0};
    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, pc);
    vkCmdDispatch(cmd, 1, 1, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    submit_and_wait(cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);

    uint32_t bad = 0;
    // Check in-bounds writes 32..63
    for (uint32_t g = 0; g < 8; g++) {
        uint32_t base = 32 + g * 4;
        uint32_t exp[4] = {0x11000000u | g, 0x22000000u | g, 0x33000000u | g, 0x44000000u | g};
        for (int i = 0; i < 4; i++) {
            if (tgt.ptr[base + i] != exp[i] && ++bad <= 5)
                printf("FAIL robust_write inbounds[%u] got=%08x exp=%08x\n", base+i, tgt.ptr[base+i], exp[i]);
        }
    }
    // Check ALL canary words past N (64..1023) are completely untouched!
    for (uint32_t i = N; i < 4096 / 4; i++) {
        if (tgt.ptr[i] != 0xdeadbeefu && ++bad <= 5)
            printf("FAIL robust_write CANARY_CORRUPT word=%u got=%08x exp=deadbeef\n", i, tgt.ptr[i]);
    }
    if (has_r2) {
        for (uint32_t i = 0; i < 64; i++) {
            if (out.ptr[i] != 0 && ++bad <= 5)
                printf("FAIL robust_atomic oob_ret[%u] got=%08x exp=0\n", i, out.ptr[i]);
        }
    }
    printf("%s robust_write_atomic(r2=%d) bad=%u\n", bad ? "FAIL" : "PASS", has_r2, bad);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    free_buf(tgt);
    free_buf(out);
}

static void run_shared_fold(void) {
    struct buf in = make_buf(128 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    struct buf out = make_buf(128 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    for (uint32_t i = 0; i < 128; i++) in.ptr[i] = sample_u32(77u + i);
    memset(out.ptr, 0xaa, 128 * 4);

    VkDescriptorSetLayoutBinding bnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = bnd}, NULL, &sl));
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl}, NULL, &pl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[2] = {{in.h, 0, 128 * 4}, {out.h, 0, 128 * 4}};
    VkWriteDescriptorSet w[2] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[0]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[1]},
    };
    vkUpdateDescriptorSets(dev, 2, w, 0, NULL);
    VkShaderModule mod = make_mod(spv_shared_fold, sizeof(spv_shared_fold));
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"}}, NULL, &pipe));
    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    vkCmdDispatch(cmd, 1, 1, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    submit_and_wait(cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);
    uint32_t bad = 0;
    for (uint32_t lid = 0; lid < 32; lid++) {
        uint32_t p = (lid ^ 1u) * 4u;
        for (uint32_t i = 0; i < 4; i++) {
            if (out.ptr[lid * 4 + i] != in.ptr[p + i] && ++bad <= 5)
                printf("FAIL shared_fold lid=%u i=%u got=%08x exp=%08x\n", lid, i, out.ptr[lid*4+i], in.ptr[p+i]);
        }
    }
    printf("%s shared_fold bad=%u\n", bad ? "FAIL" : "PASS", bad);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    free_buf(in);
    free_buf(out);
}

static void run_fau_pair(void) {
    const uint32_t N = 512;
    struct buf in = make_buf(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    struct buf out = make_buf(N * 2 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    for (uint32_t i = 0; i < N; i++) in.ptr[i] = sample_u32(500u + i);
    uint32_t pc[4] = {0x9e3779b9u, 0x85ebca6bu, 0xc2b2ae35u, 0x27d4eb2fu};

    VkDescriptorSetLayoutBinding bnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = bnd}, NULL, &sl));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}, NULL, &pl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[2] = {{in.h, 0, N * 4}, {out.h, 0, N * 2 * 4}};
    VkWriteDescriptorSet w[2] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[0]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[1]},
    };
    vkUpdateDescriptorSets(dev, 2, w, 0, NULL);

    double t0 = now_ms();
    VkShaderModule mod = make_mod(spv_fau_pair, sizeof(spv_fau_pair));
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"}}, NULL, &pipe));
    double c_ms = now_ms() - t0;

    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, pc);
    vkCmdDispatch(cmd, N / 32, 1, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    submit_and_wait(cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);

    uint32_t bad = 0;
    for (uint32_t g = 0; g < N; g++) {
        uint32_t x = in.ptr[g];
        uint32_t acc = x ^ pc[0];
        for (uint32_t i = 0; i < 56; i++) {
            uint32_t a = 0x13579bdfu + i * 0x01010101u;
            uint32_t b = 0x2468ace1u + i * 0x02030507u;
            acc = (acc ^ (x * a + b)) + (x ^ 0x1927bac5u);
        }
        acc = (acc + 0x3b9aca07u) ^ (x * 0x5f3759dfu);
        acc = (acc + 0x3b9aca07u) ^ (acc * 0x5f3759dfu);
        acc = (acc + 0x3b9aca07u) ^ (x * 0x5f3759dfu);
        acc = acc + (x * 1u + 0x71e3a92du);
        acc = acc + (x * 0x71e3a92du + pc[1]);
        float fx = (float)((int)(x & 0xffu) - 128) * 0.00390625f;
        float fy = fmaf(fx, -0.3712345f, -0.7123456f);
        float fz = fmaf(fy, 1.0f, 0.1938475f);
        float fw = fmaf(fz, -0.6180339f, 0.2718281f);
        uint32_t fwb;
        memcpy(&fwb, &fw, 4);
        if (out.ptr[g * 2] != acc && ++bad <= 5)
            printf("FAIL fau_pair[%u].acc got=%08x exp=%08x\n", g, out.ptr[g*2], acc);
        uint32_t got_f = out.ptr[g * 2 + 1];
        float gf; memcpy(&gf, &got_f, 4);
        if (fabsf(gf - fw) > 1e-6f && ++bad <= 5)
            printf("FAIL fau_pair[%u].fp got=%08x (%.8f) exp=%08x (%.8f)\n", g, got_f, gf, fwb, fw);
    }
    printf("%s fau_pair compile_ms=%.3f bad=%u\n", bad ? "FAIL" : "PASS", c_ms, bad);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    free_buf(in);
    free_buf(out);
}

static void run_fau_i64(void) {
    const uint32_t N = 512;
    struct buf in = make_buf(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    struct buf out = make_buf(N * 2 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    for (uint32_t i = 0; i < N; i++) in.ptr[i] = sample_u32(900u + i);
    uint32_t pc[4] = {0x9e3779b9u, 0x85ebca6bu, 0, 0};

    VkDescriptorSetLayoutBinding bnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = bnd}, NULL, &sl));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}, NULL, &pl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[2] = {{in.h, 0, N * 4}, {out.h, 0, N * 2 * 4}};
    VkWriteDescriptorSet w[2] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[0]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[1]},
    };
    vkUpdateDescriptorSets(dev, 2, w, 0, NULL);

    double t0 = now_ms();
    VkShaderModule mod = make_mod(spv_fau_i64, sizeof(spv_fau_i64));
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"}}, NULL, &pipe));
    double c_ms = now_ms() - t0;

    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    vkCmdPushConstants(cmd, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, pc);
    vkCmdDispatch(cmd, N / 32, 1, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    submit_and_wait(cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);

    uint32_t bad = 0;
    for (uint32_t g = 0; g < N; g++) {
        uint64_t a = (uint64_t)in.ptr[g] | ((uint64_t)(in.ptr[g] ^ 0x55aa33ccu) << 32);
        uint64_t b = a * 0x9e3779b97f4a7c15ull + 0xbf58476d1ce4e5b9ull;
        uint64_t c = (b ^ (b >> 30)) * 0x94d049bb133111ebull;
        uint64_t d = (c ^ (c >> 31)) + ((uint64_t)pc[0] | ((uint64_t)pc[1] << 32));
        uint64_t e = d + 0x123456789abcdef1ull;
        uint64_t f = (e ^ 0xfedcba9876543210ull) + (a << 7);
        uint32_t lo = (uint32_t)(f & 0xffffffffull), hi = (uint32_t)(f >> 32);
        if ((out.ptr[g * 2] != lo || out.ptr[g * 2 + 1] != hi) && ++bad <= 5)
            printf("FAIL fau_i64[%u] got=%08x:%08x exp=%08x:%08x\n", g, out.ptr[g*2+1], out.ptr[g*2], hi, lo);
    }
    printf("%s fau_i64 compile_ms=%.3f bad=%u\n", bad ? "FAIL" : "PASS", c_ms, bad);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    free_buf(in);
    free_buf(out);
}

static void run_sample_id_blend(int dual_src) {
    const uint32_t W = 64, H = 64;
    struct buf ubo = make_buf(64 * 16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, 0);
    for (uint32_t i = 0; i < 64 * 4; i++) ubo.ptr[i] = sample_u32(1200u + i);
    struct buf out = make_buf(W * H * 4 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    memset(out.ptr, 0, W * H * 4 * 4);

    VkImage img;
    VK(vkCreateImage(dev, &(VkImageCreateInfo){
        ST(IMAGE_CREATE_INFO), .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM,
        .extent = {W, H, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_4_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
    }, NULL, &img));
    VkMemoryRequirements ireq;
    vkGetImageMemoryRequirements(dev, img, &ireq);
    VkDeviceMemory imem = alloc_mem(ireq, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0);
    VK(vkBindImageMemory(dev, img, imem, 0));
    VkImageView iv;
    VK(vkCreateImageView(dev, &(VkImageViewCreateInfo){
        ST(IMAGE_VIEW_CREATE_INFO), .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = VK_FORMAT_R8G8B8A8_UNORM, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}}, NULL, &iv));

    VkAttachmentDescription att = {
        .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_4_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    VkAttachmentReference cref = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sp = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &cref};
    VkSubpassDependency dep = {
        .srcSubpass = 0, .dstSubpass = VK_SUBPASS_EXTERNAL,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
    };
    VkRenderPass rp;
    VK(vkCreateRenderPass(dev, &(VkRenderPassCreateInfo){
        ST(RENDER_PASS_CREATE_INFO), .attachmentCount = 1, .pAttachments = &att,
        .subpassCount = 1, .pSubpasses = &sp, .dependencyCount = 1, .pDependencies = &dep}, NULL, &rp));
    VkFramebuffer fb;
    VK(vkCreateFramebuffer(dev, &(VkFramebufferCreateInfo){
        ST(FRAMEBUFFER_CREATE_INFO), .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv,
        .width = W, .height = H, .layers = 1}, NULL, &fb));

    // Graphics pipeline descriptors
    VkDescriptorSetLayoutBinding gbnd = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayout gsl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 1, .pBindings = &gbnd}, NULL, &gsl));
    VkPipelineLayout gpl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &gsl}, NULL, &gpl));

    // Readback compute descriptors
    VkDescriptorSetLayoutBinding cbnd[2] = {
        {0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout csl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 2, .pBindings = cbnd}, NULL, &csl));
    VkPipelineLayout cpl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &csl}, NULL, &cpl));

    VkDescriptorPoolSize ps[3] = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
        {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1},
    };
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 2, .poolSizeCount = 3, .pPoolSizes = ps}, NULL, &dp));
    VkDescriptorSet gds, cds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &gsl}, &gds));
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &csl}, &cds));
    VkDescriptorBufferInfo ubi = {ubo.h, 0, 64 * 16};
    VkDescriptorImageInfo ii = {.imageView = iv, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorBufferInfo obi = {out.h, 0, W * H * 4 * 4};
    VkWriteDescriptorSet ws[3] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = gds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &ubi},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = cds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &ii},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = cds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &obi},
    };
    vkUpdateDescriptorSets(dev, 3, ws, 0, NULL);

    VkShaderModule vm = make_mod(spv_fs_quad, sizeof(spv_fs_quad));
    VkShaderModule fm = dual_src ? make_mod(spv_sample_id_dualsrc, sizeof(spv_sample_id_dualsrc))
                                 : make_mod(spv_sample_id_blend, sizeof(spv_sample_id_blend));
    VkPipelineShaderStageCreateInfo stages[2] = {
        {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vm, .pName = "main"},
        {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fm, .pName = "main"},
    };
    VkPipelineVertexInputStateCreateInfo vi = {ST(PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO)};
    VkPipelineInputAssemblyStateCreateInfo ia = {ST(PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO), .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp = {0, 0, (float)W, (float)H, 0, 1};
    VkRect2D sc = {{0, 0}, {W, H}};
    VkPipelineViewportStateCreateInfo vps = {ST(PIPELINE_VIEWPORT_STATE_CREATE_INFO), .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
    VkPipelineRasterizationStateCreateInfo rs = {ST(PIPELINE_RASTERIZATION_STATE_CREATE_INFO), .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f};
    VkPipelineMultisampleStateCreateInfo ms = {ST(PIPELINE_MULTISAMPLE_STATE_CREATE_INFO), .rasterizationSamples = VK_SAMPLE_COUNT_4_BIT, .sampleShadingEnable = VK_TRUE, .minSampleShading = 1.0f};
    VkPipelineColorBlendAttachmentState cba = {
        .blendEnable = VK_TRUE,
        .srcColorBlendFactor = dual_src ? VK_BLEND_FACTOR_SRC1_COLOR : VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = dual_src ? VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = 0xf,
    };
    VkPipelineColorBlendStateCreateInfo cbs = {ST(PIPELINE_COLOR_BLEND_STATE_CREATE_INFO), .attachmentCount = 1, .pAttachments = &cba};
    double t0 = now_ms();
    VkPipeline gp;
    VK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &(VkGraphicsPipelineCreateInfo){
        ST(GRAPHICS_PIPELINE_CREATE_INFO), .stageCount = 2, .pStages = stages,
        .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps,
        .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs,
        .layout = gpl, .renderPass = rp, .subpass = 0}, NULL, &gp));
    double c_ms = now_ms() - t0;

    VkShaderModule cm = make_mod(spv_msaa_readback, sizeof(spv_msaa_readback));
    VkPipeline cp;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .layout = cpl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = cm, .pName = "main"}}, NULL, &cp));

    VkClearValue cv = {.color = {.float32 = {0.2f, 0.4f, 0.6f, 0.5f}}};
    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBeginRenderPass(cmd, &(VkRenderPassBeginInfo){ST(RENDER_PASS_BEGIN_INFO), .renderPass = rp, .framebuffer = fb, .renderArea = sc, .clearValueCount = 1, .pClearValues = &cv}, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, gp);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, gpl, 0, 1, &gds, 0, NULL);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(cmd);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, cp);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &cds, 0, NULL);
    vkCmdDispatch(cmd, W / 8, H / 8, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    submit_and_wait(cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);

    uint32_t bad = 0;
    for (uint32_t py = 0; py < H; py++) {
        for (uint32_t px = 0; px < W; px++) {
            uint32_t seed = px * 17u + py * 31u;
            uint32_t v[8][4];
            for (int i = 0; i < 8; i++) {
                v[i][0] = ubo.ptr[i * 4 + 0] ^ (seed + (uint32_t)i * 13u);
                v[i][1] = ubo.ptr[i * 4 + 1] ^ (seed ^ (uint32_t)i * 7u);
                v[i][2] = ubo.ptr[i * 4 + 2] ^ (px + (uint32_t)i);
                v[i][3] = ubo.ptr[i * 4 + 3] ^ (py + (uint32_t)i);
            }
            uint32_t s = seed ^ 0x1b873593u;
            for (int k = 0; k < 3; k++) {
                uint32_t t[8][4];
                for (int i = 0; i < 8; i++) {
                    uint32_t o[4] = {v[i][0], v[i][1], v[i][2], v[i][3]};
                    if (((s >> (k + i)) & 1u) != 0u) {
                        uint32_t ui = (uint32_t)((k * 7 + i * 3 + 1) & 63) * 4u;
                        uint32_t mul = 0x16000003u + (uint32_t)i * 1781u;
                        uint32_t ad = s + (uint32_t)i * 101u;
                        t[i][0] = ((o[1] ^ ad) * mul) + ubo.ptr[ui + 0];
                        t[i][1] = ((o[2] ^ ad) * mul) + ubo.ptr[ui + 1];
                        t[i][2] = ((o[3] ^ ad) * mul) + ubo.ptr[ui + 2];
                        t[i][3] = ((o[0] ^ ad) * mul) + ubo.ptr[ui + 3];
                    } else {
                        uint32_t ui = (uint32_t)((k * 5 + i * 11 + 2) & 63) * 4u;
                        t[i][0] = (o[3] + s) ^ ubo.ptr[ui + 0];
                        t[i][1] = (o[0] + s) ^ ubo.ptr[ui + 1];
                        t[i][2] = (o[1] + s) ^ ubo.ptr[ui + 2];
                        t[i][3] = (o[2] + s) ^ ubo.ptr[ui + 3];
                    }
                }
                for (int i = 0; i < 8; i++) {
                    memcpy(v[i], t[i], 16);
                    s = (s ^ v[i][0]) * 1664525u + 1013904223u;
                }
            }
            uint32_t h = v[0][0] ^ v[3][1] ^ v[5][2] ^ v[7][3] ^ s;
            for (uint32_t sid = 0; sid < 4; sid++) {
                float sr = (float)((h & 15u) * 4u + sid * 48u) / 255.0f;
                float sg = (float)(((h >> 4) & 15u) * 4u + (3u - sid) * 48u) / 255.0f;
                float sb = (float)(sid * 64u + 16u) / 255.0f;
                float sa = 0.75f;
                float fr = dual_src ? 0.5f : sa;
                float fg = dual_src ? 0.25f : sa;
                float fb_ = dual_src ? ((float)sid * 0.25f) : sa;
                int er = (int)lroundf((sr * fr + 0.2f * (1.0f - fr)) * 255.0f);
                int eg = (int)lroundf((sg * fg + 0.4f * (1.0f - fg)) * 255.0f);
                int eb = (int)lroundf((sb * fb_ + 0.6f * (1.0f - fb_)) * 255.0f);
                int ea = (int)lroundf((sa * 1.0f + 0.5f * (1.0f - sa)) * 255.0f);
                uint32_t got = out.ptr[(py * W + px) * 4 + sid];
                int gr = (int)(got & 0xff), gg = (int)((got >> 8) & 0xff), gb = (int)((got >> 16) & 0xff), ga = (int)((got >> 24) & 0xff);
                if ((abs(gr - er) > 2 || abs(gg - eg) > 2 || abs(gb - eb) > 2 || abs(ga - ea) > 2) && ++bad <= 8)
                    printf("FAIL sample_id_blend(dual=%d) (%u,%u,s=%u) got=%02x%02x%02x%02x exp=%02x%02x%02x%02x\n",
                           dual_src, px, py, sid, gr, gg, gb, ga, er, eg, eb, ea);
            }
        }
    }
    printf("%s sample_id_blend(dual=%d) compile_ms=%.3f bad=%u/%u\n", bad ? "FAIL" : "PASS", dual_src, c_ms, bad, W * H * 4);
    g_fails += (bad != 0);
    vkDestroyPipeline(dev, cp, NULL);
    vkDestroyPipeline(dev, gp, NULL);
    vkDestroyShaderModule(dev, cm, NULL);
    vkDestroyShaderModule(dev, fm, NULL);
    vkDestroyShaderModule(dev, vm, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, cpl, NULL);
    vkDestroyPipelineLayout(dev, gpl, NULL);
    vkDestroyDescriptorSetLayout(dev, csl, NULL);
    vkDestroyDescriptorSetLayout(dev, gsl, NULL);
    vkDestroyFramebuffer(dev, fb, NULL);
    vkDestroyRenderPass(dev, rp, NULL);
    vkDestroyImageView(dev, iv, NULL);
    vkDestroyImage(dev, img, NULL);
    vkFreeMemory(dev, imem, NULL);
    free_buf(ubo);
    free_buf(out);
}

static void run_cfg_watchdog(const char *name, const uint32_t *spv, size_t bytes, uint32_t n_blocks, uint32_t n_vars) {
    const uint32_t N = 256;
    struct buf in = make_buf((N + 32) * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    struct buf out = make_buf(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0);
    struct buf ubo = make_buf(64 * 16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, 0);
    for (uint32_t i = 0; i < N + 32; i++) in.ptr[i] = sample_u32(2000u + i);
    for (uint32_t i = 0; i < 64 * 4; i++) ubo.ptr[i] = sample_u32(3000u + i);
    memset(out.ptr, 0xaa, N * 4);

    VkDescriptorSetLayoutBinding bnd[3] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
    };
    VkDescriptorSetLayout sl;
    VK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO), .bindingCount = 3, .pBindings = bnd}, NULL, &sl));
    VkPipelineLayout pl;
    VK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ST(PIPELINE_LAYOUT_CREATE_INFO), .setLayoutCount = 1, .pSetLayouts = &sl}, NULL, &pl));
    VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2}, {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1}};
    VkDescriptorPool dp;
    VK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ST(DESCRIPTOR_POOL_CREATE_INFO), .maxSets = 1, .poolSizeCount = 2, .pPoolSizes = ps}, NULL, &dp));
    VkDescriptorSet ds;
    VK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ST(DESCRIPTOR_SET_ALLOCATE_INFO), .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl}, &ds));
    VkDescriptorBufferInfo bi[3] = {{in.h, 0, (N + 32) * 4}, {out.h, 0, N * 4}, {ubo.h, 0, 64 * 16}};
    VkWriteDescriptorSet w[3] = {
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[0]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &bi[1]},
        {ST(WRITE_DESCRIPTOR_SET), .dstSet = ds, .dstBinding = 2, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &bi[2]},
    };
    vkUpdateDescriptorSets(dev, 3, w, 0, NULL);

    double t0 = now_ms();
    VkShaderModule mod = make_mod(spv, bytes);
    VkPipeline pipe;
    VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
        ST(COMPUTE_PIPELINE_CREATE_INFO), .layout = pl,
        .stage = {ST(PIPELINE_SHADER_STAGE_CREATE_INFO), .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod, .pName = "main"}}, NULL, &pipe));
    double c_ms = now_ms() - t0;

    VkCommandBuffer cmd;
    VK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ST(COMMAND_BUFFER_ALLOCATE_INFO), .commandPool = pool, .commandBufferCount = 1}, &cmd));
    VK(vkBeginCommandBuffer(cmd, &(VkCommandBufferBeginInfo){ST(COMMAND_BUFFER_BEGIN_INFO)}));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    vkCmdDispatch(cmd, N / 32, 1, 1);
    VkMemoryBarrier mb = {ST(MEMORY_BARRIER), .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    VK(vkEndCommandBuffer(cmd));
    double s0 = now_ms();
    submit_and_wait(cmd);
    double s_ms = now_ms() - s0;
    vkFreeCommandBuffers(dev, pool, 1, &cmd);

    uint32_t bad = 0;
    for (uint32_t gid = 0; gid < N; gid++) {
        uint32_t s = in.ptr[gid] ^ 0x1b873593u;
        uint32_t x[8][4];
        for (uint32_t i = 0; i < n_vars; i++) {
            x[i][0] = ubo.ptr[i * 4 + 0] ^ in.ptr[gid + i];
            x[i][1] = ubo.ptr[i * 4 + 1] ^ (gid + i);
            x[i][2] = ubo.ptr[i * 4 + 2] ^ (s + i * 7u);
            x[i][3] = ubo.ptr[i * 4 + 3] ^ in.ptr[gid + i + 16];
        }
        for (uint32_t k = 0; k < n_blocks; k++) {
            if (((s >> (k % 29)) & 1u) != 0u) {
                for (uint32_t i = 0; i < n_vars; i++) {
                    uint32_t j = (i + 1) % n_vars;
                    uint32_t ui = ((k * 5 + i * 3) % 64) * 4;
                    uint32_t mul = 0x16000003u + k * 17u + i * 131u;
                    uint32_t o[4] = {x[i][0], x[i][1], x[i][2], x[i][3]};
                    x[i][0] = (o[1] ^ x[j][0]) * mul + ubo.ptr[ui + 0];
                    x[i][1] = (o[2] ^ x[j][1]) * mul + ubo.ptr[ui + 1];
                    x[i][2] = (o[3] ^ x[j][2]) * mul + ubo.ptr[ui + 2];
                    x[i][3] = (o[0] ^ x[j][3]) * mul + ubo.ptr[ui + 3];
                }
                s = (s ^ x[k % n_vars][0]) * 1664525u + (1013904223u + k * 7u);
            } else {
                for (uint32_t i = 0; i < n_vars; i++) {
                    uint32_t j = (i + n_vars - 1) % n_vars;
                    uint32_t ui = ((k * 7 + i * 5 + 1) % 64) * 4;
                    uint32_t o[4] = {x[i][0], x[i][1], x[i][2], x[i][3]};
                    x[i][0] = (o[3] + x[j][0]) ^ ubo.ptr[ui + 0];
                    x[i][1] = (o[0] + x[j][1]) ^ ubo.ptr[ui + 1];
                    x[i][2] = (o[1] + x[j][2]) ^ ubo.ptr[ui + 2];
                    x[i][3] = (o[2] + x[j][3]) ^ ubo.ptr[ui + 3];
                }
                s = (s + x[k % n_vars][1]) ^ (0x9e3779b9u + k * 19u);
            }
        }
        uint32_t acc = s;
        for (uint32_t i = 0; i < n_vars; i++) acc ^= x[i][0] ^ x[i][1] ^ x[i][2] ^ x[i][3];
        if (out.ptr[gid] != acc && ++bad <= 5)
            printf("FAIL %s[%u] got=%08x exp=%08x\n", name, gid, out.ptr[gid], acc);
    }
    int over_40s = (c_ms >= 40000.0);
    printf("%s %s spv=%zu compile_ms=%.3f submit_ms=%.3f bad=%u slow_40s=%d\n",
           (bad || over_40s) ? "FAIL" : "PASS", name, bytes, c_ms, s_ms, bad, over_40s);
    g_fails += (bad != 0 || over_40s);
    vkDestroyPipeline(dev, pipe, NULL);
    vkDestroyShaderModule(dev, mod, NULL);
    vkDestroyDescriptorPool(dev, dp, NULL);
    vkDestroyPipelineLayout(dev, pl, NULL);
    vkDestroyDescriptorSetLayout(dev, sl, NULL);
    free_buf(in);
    free_buf(out);
    free_buf(ubo);
}

int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
    REQUIRE(argc >= 2);
    REQUIRE(setenv("MESA_SHADER_CACHE_DISABLE", "true", 1) == 0);
    const char *only = (argc >= 3) ? argv[2] : NULL;

    void *icd = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!icd) { fprintf(stderr, "dlopen: %s\n", dlerror()); return 2; }
    PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)dlsym(icd, "vk_icdGetInstanceProcAddr");
    REQUIRE(gipa);
    PFN_vkCreateInstance vkCreateInstance = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
    VkInstance inst;
    VK(vkCreateInstance(&(VkInstanceCreateInfo){
        ST(INSTANCE_CREATE_INFO),
        .pApplicationInfo = &(VkApplicationInfo){ST(APPLICATION_INFO), .pApplicationName = "capa3a_inv", .apiVersion = VK_API_VERSION_1_1}
    }, NULL, &inst));
#define IP(n) PFN_vk##n vk##n = (PFN_vk##n)gipa(inst, "vk" #n); REQUIRE(vk##n)
    IP(EnumeratePhysicalDevices);
    IP(GetPhysicalDeviceProperties);
    IP(GetPhysicalDeviceFeatures);
    IP(GetPhysicalDeviceFeatures2);
    IP(GetPhysicalDeviceQueueFamilyProperties);
    IP(GetPhysicalDeviceMemoryProperties);
    IP(EnumerateDeviceExtensionProperties);
    IP(CreateDevice);
    IP(GetDeviceProcAddr);
    IP(DestroyInstance);

    VkPhysicalDevice phys; uint32_t cnt = 1;
    VkResult er = vkEnumeratePhysicalDevices(inst, &cnt, &phys);
    REQUIRE((er == VK_SUCCESS || er == VK_INCOMPLETE) && cnt == 1);
    VkPhysicalDeviceProperties prop;
    vkGetPhysicalDeviceProperties(phys, &prop);
    vkGetPhysicalDeviceMemoryProperties(phys, &mem);
    printf("Driver %s device %s id %#x\n", argv[1], prop.deviceName, prop.deviceID);

    uint32_t nq = 0, q = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &nq, NULL);
    VkQueueFamilyProperties *qf = calloc(nq, sizeof(*qf));
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &nq, qf);
    while (q < nq && !(qf[q].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))) q++;
    while (q < nq && !((qf[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (qf[q].queueFlags & VK_QUEUE_COMPUTE_BIT))) q++;
    REQUIRE(q < nq);
    free(qf);

    uint32_t next = 0;
    vkEnumerateDeviceExtensionProperties(phys, NULL, &next, NULL);
    VkExtensionProperties *exts = calloc(next, sizeof(*exts));
    vkEnumerateDeviceExtensionProperties(phys, NULL, &next, exts);
    int has_r2_ext = 0, has_pr_ext = 0;
    for (uint32_t i = 0; i < next; i++) {
        if (!strcmp(exts[i].extensionName, "VK_EXT_robustness2")) has_r2_ext = 1;
        if (!strcmp(exts[i].extensionName, "VK_EXT_pipeline_robustness")) has_pr_ext = 1;
    }
    free(exts);

    VkPhysicalDeviceRobustness2FeaturesEXT r2f = {ST(PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT)};
    VkPhysicalDevicePipelineRobustnessFeaturesEXT prf = {ST(PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES_EXT)};
    VkPhysicalDeviceFeatures2 f2 = {ST(PHYSICAL_DEVICE_FEATURES_2)};
    if (has_r2_ext) { r2f.pNext = f2.pNext; f2.pNext = &r2f; }
    if (has_pr_ext) { prf.pNext = f2.pNext; f2.pNext = &prf; }
    vkGetPhysicalDeviceFeatures2(phys, &f2);
    int has_r2 = has_r2_ext && has_pr_ext && r2f.robustBufferAccess2 && prf.pipelineRobustness;
    int has_i64 = f2.features.shaderInt64;
    int has_dual = f2.features.dualSrcBlend;
    printf("Features: robust1=%d robust2=%d pipelineRobust=%d int64=%d sampleRate=%d dualSrc=%d\n",
           f2.features.robustBufferAccess, has_r2, has_pr_ext && prf.pipelineRobustness,
           has_i64, f2.features.sampleRateShading, has_dual);

    const char *en_exts[2]; uint32_t en_cnt = 0;
    if (has_r2) {
        en_exts[en_cnt++] = "VK_EXT_robustness2";
        en_exts[en_cnt++] = "VK_EXT_pipeline_robustness";
    }
    VkPhysicalDeviceRobustness2FeaturesEXT en_r2 = {ST(PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT), .robustBufferAccess2 = VK_TRUE};
    VkPhysicalDevicePipelineRobustnessFeaturesEXT en_pr = {ST(PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES_EXT), .pNext = &en_r2, .pipelineRobustness = VK_TRUE};
    VkPhysicalDeviceFeatures en_f = {
        .robustBufferAccess = f2.features.robustBufferAccess,
        .shaderInt64 = f2.features.shaderInt64,
        .sampleRateShading = f2.features.sampleRateShading,
        .dualSrcBlend = f2.features.dualSrcBlend,
    };
    VK(vkCreateDevice(phys, &(VkDeviceCreateInfo){
        ST(DEVICE_CREATE_INFO),
        .pNext = has_r2 ? &en_pr : NULL,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &(VkDeviceQueueCreateInfo){ST(DEVICE_QUEUE_CREATE_INFO), .queueFamilyIndex = q, .queueCount = 1, .pQueuePriorities = &(float){1}},
        .enabledExtensionCount = en_cnt,
        .ppEnabledExtensionNames = en_exts,
        .pEnabledFeatures = &en_f,
    }, NULL, &dev));
#define LOAD(n) vk##n = (PFN_vk##n)vkGetDeviceProcAddr(dev, "vk" #n); REQUIRE(vk##n);
    DEV_CALLS(LOAD)
    vkGetDeviceQueue(dev, q, 0, &queue);
    VK(vkCreateCommandPool(dev, &(VkCommandPoolCreateInfo){ST(COMMAND_POOL_CREATE_INFO), .queueFamilyIndex = q}, NULL, &pool));

    if (!only || !strcmp(only, "robust")) {
        run_robust_read(0);
        run_robust_write_atomic(0);
        if (has_r2) {
            run_robust_read(1);
            run_robust_write_atomic(1);
        }
        run_shared_fold();
    }
    if (!only || !strcmp(only, "fau")) {
        run_fau_pair();
        if (has_i64) run_fau_i64();
        else printf("SKIP fau_i64 (shaderInt64 unsupported)\n");
    }
    if (!only || !strcmp(only, "sample_id")) {
        if (f2.features.sampleRateShading) {
            run_sample_id_blend(0);
            if (has_dual) run_sample_id_blend(1);
            else printf("SKIP sample_id_dualsrc (dualSrcBlend unsupported)\n");
        } else {
            printf("SKIP sample_id_blend (sampleRateShading unsupported)\n");
        }
    }
    if (!only || !strcmp(only, "cfg")) {
        run_cfg_watchdog("med_cfg_32b", spv_med_cfg_32b, sizeof(spv_med_cfg_32b), 24, 6);
        run_cfg_watchdog("giant_cfg_80b", spv_giant_cfg_80b, sizeof(spv_giant_cfg_80b), 68, 8);
    }

    VK(vkDeviceWaitIdle(dev));
    vkDestroyCommandPool(dev, pool, NULL);
    vkDestroyDevice(dev, NULL);
    vkDestroyInstance(inst, NULL);
    printf("SUMMARY probe_capa3a_inv fails=%u\n", g_fails);
    return g_fails ? 1 : 0;
}

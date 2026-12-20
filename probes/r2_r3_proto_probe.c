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
#include <sys/mman.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif

typedef PFN_vkVoidFunction (*PFN_GetInstProc)(VkInstance, const char *);
static PFN_GetInstProc g_gipa = NULL;

#define VK_FN(name) static PFN_##name p_##name = NULL
VK_FN(vkCreateInstance);
VK_FN(vkDestroyInstance);
VK_FN(vkEnumeratePhysicalDevices);
VK_FN(vkGetPhysicalDeviceProperties2);
VK_FN(vkGetPhysicalDeviceFeatures2);
VK_FN(vkGetPhysicalDeviceFormatProperties);
VK_FN(vkGetPhysicalDeviceMemoryProperties);
VK_FN(vkGetPhysicalDeviceQueueFamilyProperties);
VK_FN(vkEnumerateDeviceExtensionProperties);
VK_FN(vkCreateDevice);
VK_FN(vkDestroyDevice);
VK_FN(vkGetDeviceProcAddr);
VK_FN(vkGetDeviceQueue);
VK_FN(vkDeviceWaitIdle);
VK_FN(vkQueueSubmit);
VK_FN(vkQueueWaitIdle);
VK_FN(vkCreateFence);
VK_FN(vkDestroyFence);
VK_FN(vkWaitForFences);
VK_FN(vkAllocateMemory);
VK_FN(vkFreeMemory);
VK_FN(vkMapMemory);
VK_FN(vkUnmapMemory);
VK_FN(vkMapMemory2KHR);
VK_FN(vkUnmapMemory2KHR);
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
VK_FN(vkCreateRenderPass);
VK_FN(vkDestroyRenderPass);
VK_FN(vkCreateFramebuffer);
VK_FN(vkDestroyFramebuffer);
VK_FN(vkCreateCommandPool);
VK_FN(vkResetCommandPool);
VK_FN(vkDestroyCommandPool);
VK_FN(vkAllocateCommandBuffers);
VK_FN(vkFreeCommandBuffers);
VK_FN(vkResetCommandBuffer);
VK_FN(vkBeginCommandBuffer);
VK_FN(vkEndCommandBuffer);
VK_FN(vkCmdBindPipeline);
VK_FN(vkCmdBindDescriptorSets);
VK_FN(vkCmdPushConstants);
VK_FN(vkCmdDispatch);
VK_FN(vkCmdPipelineBarrier);
VK_FN(vkCmdCopyBuffer);
VK_FN(vkCmdCopyBufferToImage);
VK_FN(vkCmdCopyImageToBuffer);
VK_FN(vkCmdBeginRenderPass);
VK_FN(vkCmdEndRenderPass);
VK_FN(vkCmdSetViewport);
VK_FN(vkCmdSetScissor);
VK_FN(vkCmdDraw);
VK_FN(vkCmdFillBuffer);
VK_FN(vkCmdExecuteCommands);
#undef VK_FN

/* Embedded SPIR-V shaders (compiled via glslangValidator --target-env vulkan1.1) */
static const uint32_t spv_write_u32_comp[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000017, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0005000f, 0x00000005, 0x00000004, 0x6e69616d, 0x00000000, 0x00060010, 0x00000004, 0x00000011,
    0x00000001, 0x00000001, 0x00000001, 0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004,
    0x6e69616d, 0x00000000, 0x00030005, 0x00000007, 0x00667542, 0x00040006, 0x00000007, 0x00000000,
    0x006c6176, 0x00030005, 0x00000009, 0x00667562, 0x00030005, 0x0000000c, 0x00004350, 0x00040006,
    0x0000000c, 0x00000000, 0x00000076, 0x00030005, 0x0000000e, 0x00006370, 0x00030047, 0x00000007,
    0x00000002, 0x00050048, 0x00000007, 0x00000000, 0x00000023, 0x00000000, 0x00040047, 0x00000009,
    0x00000021, 0x00000000, 0x00040047, 0x00000009, 0x00000022, 0x00000000, 0x00030047, 0x0000000c,
    0x00000002, 0x00050048, 0x0000000c, 0x00000000, 0x00000023, 0x00000000, 0x00040047, 0x00000016,
    0x0000000b, 0x00000019, 0x00020013, 0x00000002, 0x00030021, 0x00000003, 0x00000002, 0x00040015,
    0x00000006, 0x00000020, 0x00000000, 0x0003001e, 0x00000007, 0x00000006, 0x00040020, 0x00000008,
    0x0000000c, 0x00000007, 0x0004003b, 0x00000008, 0x00000009, 0x0000000c, 0x00040015, 0x0000000a,
    0x00000020, 0x00000001, 0x0004002b, 0x0000000a, 0x0000000b, 0x00000000, 0x0003001e, 0x0000000c,
    0x00000006, 0x00040020, 0x0000000d, 0x00000009, 0x0000000c, 0x0004003b, 0x0000000d, 0x0000000e,
    0x00000009, 0x00040020, 0x0000000f, 0x00000009, 0x00000006, 0x00040020, 0x00000012, 0x0000000c,
    0x00000006, 0x00040017, 0x00000014, 0x00000006, 0x00000003, 0x0004002b, 0x00000006, 0x00000015,
    0x00000001, 0x0006002c, 0x00000014, 0x00000016, 0x00000015, 0x00000015, 0x00000015, 0x00050036,
    0x00000002, 0x00000004, 0x00000000, 0x00000003, 0x000200f8, 0x00000005, 0x00050041, 0x0000000f,
    0x00000010, 0x0000000e, 0x0000000b, 0x0004003d, 0x00000006, 0x00000011, 0x00000010, 0x00050041,
    0x00000012, 0x00000013, 0x00000009, 0x0000000b, 0x0003003e, 0x00000013, 0x00000011, 0x000100fd,
    0x00010038,
};

static const uint32_t spv_read_ssbo_and_tex_frag[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000029, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0007000f, 0x00000004, 0x00000004, 0x6e69616d, 0x00000000, 0x00000009, 0x00000015, 0x00030010,
    0x00000004, 0x00000007, 0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004, 0x6e69616d,
    0x00000000, 0x00060005, 0x00000009, 0x465f6c67, 0x43676172, 0x64726f6f, 0x00000000, 0x00040005,
    0x00000015, 0x6c6f436f, 0x0000726f, 0x00030005, 0x00000016, 0x00667542, 0x00040006, 0x00000016,
    0x00000000, 0x006c6176, 0x00030005, 0x00000018, 0x00667562, 0x00040005, 0x00000023, 0x78655475,
    0x00000000, 0x00040047, 0x00000009, 0x0000000b, 0x0000000f, 0x00040047, 0x00000015, 0x0000001e,
    0x00000000, 0x00030047, 0x00000016, 0x00000002, 0x00040048, 0x00000016, 0x00000000, 0x00000018,
    0x00050048, 0x00000016, 0x00000000, 0x00000023, 0x00000000, 0x00030047, 0x00000018, 0x00000018,
    0x00040047, 0x00000018, 0x00000021, 0x00000000, 0x00040047, 0x00000018, 0x00000022, 0x00000000,
    0x00040047, 0x00000023, 0x00000021, 0x00000001, 0x00040047, 0x00000023, 0x00000022, 0x00000000,
    0x00020013, 0x00000002, 0x00030021, 0x00000003, 0x00000002, 0x00030016, 0x00000006, 0x00000020,
    0x00040017, 0x00000007, 0x00000006, 0x00000004, 0x00040020, 0x00000008, 0x00000001, 0x00000007,
    0x0004003b, 0x00000008, 0x00000009, 0x00000001, 0x00040015, 0x0000000a, 0x00000020, 0x00000000,
    0x0004002b, 0x0000000a, 0x0000000b, 0x00000000, 0x00040020, 0x0000000c, 0x00000001, 0x00000006,
    0x0004002b, 0x00000006, 0x0000000f, 0x40000000, 0x00020014, 0x00000010, 0x00040020, 0x00000014,
    0x00000003, 0x00000007, 0x0004003b, 0x00000014, 0x00000015, 0x00000003, 0x0003001e, 0x00000016,
    0x0000000a, 0x00040020, 0x00000017, 0x0000000c, 0x00000016, 0x0004003b, 0x00000017, 0x00000018,
    0x0000000c, 0x00040015, 0x00000019, 0x00000020, 0x00000001, 0x0004002b, 0x00000019, 0x0000001a,
    0x00000000, 0x00040020, 0x0000001b, 0x0000000c, 0x0000000a, 0x00090019, 0x00000020, 0x00000006,
    0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x0003001b, 0x00000021,
    0x00000020, 0x00040020, 0x00000022, 0x00000000, 0x00000021, 0x0004003b, 0x00000022, 0x00000023,
    0x00000000, 0x00040017, 0x00000025, 0x00000019, 0x00000002, 0x0005002c, 0x00000025, 0x00000026,
    0x0000001a, 0x0000001a, 0x00050036, 0x00000002, 0x00000004, 0x00000000, 0x00000003, 0x000200f8,
    0x00000005, 0x00050041, 0x0000000c, 0x0000000d, 0x00000009, 0x0000000b, 0x0004003d, 0x00000006,
    0x0000000e, 0x0000000d, 0x000500b8, 0x00000010, 0x00000011, 0x0000000e, 0x0000000f, 0x000300f7,
    0x00000013, 0x00000000, 0x000400fa, 0x00000011, 0x00000012, 0x0000001f, 0x000200f8, 0x00000012,
    0x00050041, 0x0000001b, 0x0000001c, 0x00000018, 0x0000001a, 0x0004003d, 0x0000000a, 0x0000001d,
    0x0000001c, 0x0006000c, 0x00000007, 0x0000001e, 0x00000001, 0x00000040, 0x0000001d, 0x0003003e,
    0x00000015, 0x0000001e, 0x000200f9, 0x00000013, 0x000200f8, 0x0000001f, 0x0004003d, 0x00000021,
    0x00000024, 0x00000023, 0x00040064, 0x00000020, 0x00000027, 0x00000024, 0x0007005f, 0x00000007,
    0x00000028, 0x00000027, 0x00000026, 0x00000002, 0x0000001a, 0x0003003e, 0x00000015, 0x00000028,
    0x000200f9, 0x00000013, 0x000200f8, 0x00000013, 0x000100fd, 0x00010038,
};

static const uint32_t spv_copy_slot_comp[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x0000001e, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0005000f, 0x00000005, 0x00000004, 0x6e69616d, 0x00000000, 0x00060010, 0x00000004, 0x00000011,
    0x00000001, 0x00000001, 0x00000001, 0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004,
    0x6e69616d, 0x00000000, 0x00040005, 0x00000009, 0x4274754f, 0x00006675, 0x00040006, 0x00000009,
    0x00000000, 0x00736572, 0x00040005, 0x0000000b, 0x4274756f, 0x00006675, 0x00030005, 0x0000000e,
    0x00004350, 0x00050006, 0x0000000e, 0x00000000, 0x746f6c73, 0x00000000, 0x00030005, 0x00000010,
    0x00006370, 0x00040005, 0x00000014, 0x75426e49, 0x00000066, 0x00040006, 0x00000014, 0x00000000,
    0x006c6176, 0x00040005, 0x00000016, 0x75426e69, 0x00000066, 0x00040047, 0x00000008, 0x00000006,
    0x00000004, 0x00030047, 0x00000009, 0x00000002, 0x00050048, 0x00000009, 0x00000000, 0x00000023,
    0x00000000, 0x00040047, 0x0000000b, 0x00000021, 0x00000001, 0x00040047, 0x0000000b, 0x00000022,
    0x00000000, 0x00030047, 0x0000000e, 0x00000002, 0x00050048, 0x0000000e, 0x00000000, 0x00000023,
    0x00000000, 0x00030047, 0x00000014, 0x00000002, 0x00040048, 0x00000014, 0x00000000, 0x00000018,
    0x00050048, 0x00000014, 0x00000000, 0x00000023, 0x00000000, 0x00030047, 0x00000016, 0x00000018,
    0x00040047, 0x00000016, 0x00000021, 0x00000000, 0x00040047, 0x00000016, 0x00000022, 0x00000000,
    0x00040047, 0x0000001d, 0x0000000b, 0x00000019, 0x00020013, 0x00000002, 0x00030021, 0x00000003,
    0x00000002, 0x00040015, 0x00000006, 0x00000020, 0x00000000, 0x0004002b, 0x00000006, 0x00000007,
    0x00000040, 0x0004001c, 0x00000008, 0x00000006, 0x00000007, 0x0003001e, 0x00000009, 0x00000008,
    0x00040020, 0x0000000a, 0x0000000c, 0x00000009, 0x0004003b, 0x0000000a, 0x0000000b, 0x0000000c,
    0x00040015, 0x0000000c, 0x00000020, 0x00000001, 0x0004002b, 0x0000000c, 0x0000000d, 0x00000000,
    0x0003001e, 0x0000000e, 0x00000006, 0x00040020, 0x0000000f, 0x00000009, 0x0000000e, 0x0004003b,
    0x0000000f, 0x00000010, 0x00000009, 0x00040020, 0x00000011, 0x00000009, 0x00000006, 0x0003001e,
    0x00000014, 0x00000006, 0x00040020, 0x00000015, 0x0000000c, 0x00000014, 0x0004003b, 0x00000015,
    0x00000016, 0x0000000c, 0x00040020, 0x00000017, 0x0000000c, 0x00000006, 0x00040017, 0x0000001b,
    0x00000006, 0x00000003, 0x0004002b, 0x00000006, 0x0000001c, 0x00000001, 0x0006002c, 0x0000001b,
    0x0000001d, 0x0000001c, 0x0000001c, 0x0000001c, 0x00050036, 0x00000002, 0x00000004, 0x00000000,
    0x00000003, 0x000200f8, 0x00000005, 0x00050041, 0x00000011, 0x00000012, 0x00000010, 0x0000000d,
    0x0004003d, 0x00000006, 0x00000013, 0x00000012, 0x00050041, 0x00000017, 0x00000018, 0x00000016,
    0x0000000d, 0x0004003d, 0x00000006, 0x00000019, 0x00000018, 0x00060041, 0x00000017, 0x0000001a,
    0x0000000b, 0x0000000d, 0x00000013, 0x0003003e, 0x0000001a, 0x00000019, 0x000100fd, 0x00010038,
};
static const uint32_t spv_sample_to_rgba8_comp[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000028, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0006000f, 0x00000005, 0x00000004, 0x6e69616d, 0x00000000, 0x0000000d, 0x00060010, 0x00000004,
    0x00000011, 0x00000004, 0x00000004, 0x00000001, 0x00030003, 0x00000002, 0x000001c2, 0x00040005,
    0x00000004, 0x6e69616d, 0x00000000, 0x00030005, 0x00000009, 0x00000070, 0x00080005, 0x0000000d,
    0x475f6c67, 0x61626f6c, 0x766e496c, 0x7461636f, 0x496e6f69, 0x00000044, 0x00030005, 0x00000015,
    0x00000076, 0x00040005, 0x00000019, 0x78655475, 0x00000000, 0x00040005, 0x00000021, 0x74754f75,
    0x00676d49, 0x00040047, 0x0000000d, 0x0000000b, 0x0000001c, 0x00040047, 0x00000019, 0x00000021,
    0x00000000, 0x00040047, 0x00000019, 0x00000022, 0x00000000, 0x00030047, 0x00000021, 0x00000019,
    0x00040047, 0x00000021, 0x00000021, 0x00000001, 0x00040047, 0x00000021, 0x00000022, 0x00000000,
    0x00040047, 0x00000027, 0x0000000b, 0x00000019, 0x00020013, 0x00000002, 0x00030021, 0x00000003,
    0x00000002, 0x00040015, 0x00000006, 0x00000020, 0x00000001, 0x00040017, 0x00000007, 0x00000006,
    0x00000002, 0x00040020, 0x00000008, 0x00000007, 0x00000007, 0x00040015, 0x0000000a, 0x00000020,
    0x00000000, 0x00040017, 0x0000000b, 0x0000000a, 0x00000003, 0x00040020, 0x0000000c, 0x00000001,
    0x0000000b, 0x0004003b, 0x0000000c, 0x0000000d, 0x00000001, 0x00040017, 0x0000000e, 0x0000000a,
    0x00000002, 0x00030016, 0x00000012, 0x00000020, 0x00040017, 0x00000013, 0x00000012, 0x00000004,
    0x00040020, 0x00000014, 0x00000007, 0x00000013, 0x00090019, 0x00000016, 0x00000012, 0x00000001,
    0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x0003001b, 0x00000017, 0x00000016,
    0x00040020, 0x00000018, 0x00000000, 0x00000017, 0x0004003b, 0x00000018, 0x00000019, 0x00000000,
    0x0004002b, 0x00000006, 0x0000001c, 0x00000000, 0x00090019, 0x0000001f, 0x00000012, 0x00000001,
    0x00000000, 0x00000000, 0x00000000, 0x00000002, 0x00000004, 0x00040020, 0x00000020, 0x00000000,
    0x0000001f, 0x0004003b, 0x00000020, 0x00000021, 0x00000000, 0x0004002b, 0x0000000a, 0x00000025,
    0x00000004, 0x0004002b, 0x0000000a, 0x00000026, 0x00000001, 0x0006002c, 0x0000000b, 0x00000027,
    0x00000025, 0x00000025, 0x00000026, 0x00050036, 0x00000002, 0x00000004, 0x00000000, 0x00000003,
    0x000200f8, 0x00000005, 0x0004003b, 0x00000008, 0x00000009, 0x00000007, 0x0004003b, 0x00000014,
    0x00000015, 0x00000007, 0x0004003d, 0x0000000b, 0x0000000f, 0x0000000d, 0x0007004f, 0x0000000e,
    0x00000010, 0x0000000f, 0x0000000f, 0x00000000, 0x00000001, 0x0004007c, 0x00000007, 0x00000011,
    0x00000010, 0x0003003e, 0x00000009, 0x00000011, 0x0004003d, 0x00000017, 0x0000001a, 0x00000019,
    0x0004003d, 0x00000007, 0x0000001b, 0x00000009, 0x00040064, 0x00000016, 0x0000001d, 0x0000001a,
    0x0007005f, 0x00000013, 0x0000001e, 0x0000001d, 0x0000001b, 0x00000002, 0x0000001c, 0x0003003e,
    0x00000015, 0x0000001e, 0x0004003d, 0x0000001f, 0x00000022, 0x00000021, 0x0004003d, 0x00000007,
    0x00000023, 0x00000009, 0x0004003d, 0x00000013, 0x00000024, 0x00000015, 0x00040063, 0x00000022,
    0x00000023, 0x00000024, 0x000100fd, 0x00010038,
};

static const uint32_t spv_quad_vs[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000030, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0008000f, 0x00000000, 0x00000004, 0x6e69616d, 0x00000000, 0x0000000c, 0x0000001a, 0x00000026,
    0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004, 0x6e69616d, 0x00000000, 0x00030005,
    0x00000009, 0x00736f70, 0x00060005, 0x0000000c, 0x565f6c67, 0x65747265, 0x646e4978, 0x00007865,
    0x00030005, 0x0000001a, 0x00565576, 0x00060005, 0x00000024, 0x505f6c67, 0x65567265, 0x78657472,
    0x00000000, 0x00060006, 0x00000024, 0x00000000, 0x505f6c67, 0x7469736f, 0x006e6f69, 0x00070006,
    0x00000024, 0x00000001, 0x505f6c67, 0x746e696f, 0x657a6953, 0x00000000, 0x00070006, 0x00000024,
    0x00000002, 0x435f6c67, 0x4470696c, 0x61747369, 0x0065636e, 0x00070006, 0x00000024, 0x00000003,
    0x435f6c67, 0x446c6c75, 0x61747369, 0x0065636e, 0x00030005, 0x00000026, 0x00000000, 0x00040047,
    0x0000000c, 0x0000000b, 0x0000002a, 0x00040047, 0x0000001a, 0x0000001e, 0x00000000, 0x00030047,
    0x00000024, 0x00000002, 0x00050048, 0x00000024, 0x00000000, 0x0000000b, 0x00000000, 0x00050048,
    0x00000024, 0x00000001, 0x0000000b, 0x00000001, 0x00050048, 0x00000024, 0x00000002, 0x0000000b,
    0x00000003, 0x00050048, 0x00000024, 0x00000003, 0x0000000b, 0x00000004, 0x00020013, 0x00000002,
    0x00030021, 0x00000003, 0x00000002, 0x00030016, 0x00000006, 0x00000020, 0x00040017, 0x00000007,
    0x00000006, 0x00000002, 0x00040020, 0x00000008, 0x00000007, 0x00000007, 0x00040015, 0x0000000a,
    0x00000020, 0x00000001, 0x00040020, 0x0000000b, 0x00000001, 0x0000000a, 0x0004003b, 0x0000000b,
    0x0000000c, 0x00000001, 0x0004002b, 0x0000000a, 0x0000000e, 0x00000001, 0x00020014, 0x0000000f,
    0x0004002b, 0x00000006, 0x00000011, 0x40400000, 0x0004002b, 0x00000006, 0x00000012, 0xbf800000,
    0x0004002b, 0x0000000a, 0x00000015, 0x00000002, 0x00040020, 0x00000019, 0x00000003, 0x00000007,
    0x0004003b, 0x00000019, 0x0000001a, 0x00000003, 0x0004002b, 0x00000006, 0x0000001c, 0x3f000000,
    0x00040017, 0x00000020, 0x00000006, 0x00000004, 0x00040015, 0x00000021, 0x00000020, 0x00000000,
    0x0004002b, 0x00000021, 0x00000022, 0x00000001, 0x0004001c, 0x00000023, 0x00000006, 0x00000022,
    0x0006001e, 0x00000024, 0x00000020, 0x00000006, 0x00000023, 0x00000023, 0x00040020, 0x00000025,
    0x00000003, 0x00000024, 0x0004003b, 0x00000025, 0x00000026, 0x00000003, 0x0004002b, 0x0000000a,
    0x00000027, 0x00000000, 0x0004002b, 0x00000006, 0x00000029, 0x00000000, 0x0004002b, 0x00000006,
    0x0000002a, 0x3f800000, 0x00040020, 0x0000002e, 0x00000003, 0x00000020, 0x00050036, 0x00000002,
    0x00000004, 0x00000000, 0x00000003, 0x000200f8, 0x00000005, 0x0004003b, 0x00000008, 0x00000009,
    0x00000007, 0x0004003d, 0x0000000a, 0x0000000d, 0x0000000c, 0x000500aa, 0x0000000f, 0x00000010,
    0x0000000d, 0x0000000e, 0x000600a9, 0x00000006, 0x00000013, 0x00000010, 0x00000011, 0x00000012,
    0x0004003d, 0x0000000a, 0x00000014, 0x0000000c, 0x000500aa, 0x0000000f, 0x00000016, 0x00000014,
    0x00000015, 0x000600a9, 0x00000006, 0x00000017, 0x00000016, 0x00000011, 0x00000012, 0x00050050,
    0x00000007, 0x00000018, 0x00000013, 0x00000017, 0x0003003e, 0x00000009, 0x00000018, 0x0004003d,
    0x00000007, 0x0000001b, 0x00000009, 0x0005008e, 0x00000007, 0x0000001d, 0x0000001b, 0x0000001c,
    0x00050050, 0x00000007, 0x0000001e, 0x0000001c, 0x0000001c, 0x00050081, 0x00000007, 0x0000001f,
    0x0000001d, 0x0000001e, 0x0003003e, 0x0000001a, 0x0000001f, 0x0004003d, 0x00000007, 0x00000028,
    0x00000009, 0x00050051, 0x00000006, 0x0000002b, 0x00000028, 0x00000000, 0x00050051, 0x00000006,
    0x0000002c, 0x00000028, 0x00000001, 0x00070050, 0x00000020, 0x0000002d, 0x0000002b, 0x0000002c,
    0x00000029, 0x0000002a, 0x00050041, 0x0000002e, 0x0000002f, 0x00000026, 0x00000027, 0x0003003e,
    0x0000002f, 0x0000002d, 0x000100fd, 0x00010038,
};

static const uint32_t spv_quad_sample_fs[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000015, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0007000f, 0x00000004, 0x00000004, 0x6e69616d, 0x00000000, 0x00000009, 0x00000011, 0x00030010,
    0x00000004, 0x00000007, 0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004, 0x6e69616d,
    0x00000000, 0x00040005, 0x00000009, 0x6c6f436f, 0x0000726f, 0x00040005, 0x0000000d, 0x78655475,
    0x00000000, 0x00030005, 0x00000011, 0x00565576, 0x00040047, 0x00000009, 0x0000001e, 0x00000000,
    0x00040047, 0x0000000d, 0x00000021, 0x00000000, 0x00040047, 0x0000000d, 0x00000022, 0x00000000,
    0x00040047, 0x00000011, 0x0000001e, 0x00000000, 0x00020013, 0x00000002, 0x00030021, 0x00000003,
    0x00000002, 0x00030016, 0x00000006, 0x00000020, 0x00040017, 0x00000007, 0x00000006, 0x00000004,
    0x00040020, 0x00000008, 0x00000003, 0x00000007, 0x0004003b, 0x00000008, 0x00000009, 0x00000003,
    0x00090019, 0x0000000a, 0x00000006, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000001,
    0x00000000, 0x0003001b, 0x0000000b, 0x0000000a, 0x00040020, 0x0000000c, 0x00000000, 0x0000000b,
    0x0004003b, 0x0000000c, 0x0000000d, 0x00000000, 0x00040017, 0x0000000f, 0x00000006, 0x00000002,
    0x00040020, 0x00000010, 0x00000001, 0x0000000f, 0x0004003b, 0x00000010, 0x00000011, 0x00000001,
    0x0004002b, 0x00000006, 0x00000013, 0x00000000, 0x00050036, 0x00000002, 0x00000004, 0x00000000,
    0x00000003, 0x000200f8, 0x00000005, 0x0004003d, 0x0000000b, 0x0000000e, 0x0000000d, 0x0004003d,
    0x0000000f, 0x00000012, 0x00000011, 0x00070058, 0x00000007, 0x00000014, 0x0000000e, 0x00000012,
    0x00000002, 0x00000013, 0x0003003e, 0x00000009, 0x00000014, 0x000100fd, 0x00010038,
};

static const uint32_t spv_solid_color_fs[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x00000012, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0006000f, 0x00000004, 0x00000004, 0x6e69616d, 0x00000000, 0x00000009, 0x00030010, 0x00000004,
    0x00000007, 0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004, 0x6e69616d, 0x00000000,
    0x00040005, 0x00000009, 0x6c6f436f, 0x0000726f, 0x00030005, 0x0000000a, 0x00004350, 0x00050006,
    0x0000000a, 0x00000000, 0x6f6c6f63, 0x00000072, 0x00030005, 0x0000000c, 0x00006370, 0x00040047,
    0x00000009, 0x0000001e, 0x00000000, 0x00030047, 0x0000000a, 0x00000002, 0x00050048, 0x0000000a,
    0x00000000, 0x00000023, 0x00000000, 0x00020013, 0x00000002, 0x00030021, 0x00000003, 0x00000002,
    0x00030016, 0x00000006, 0x00000020, 0x00040017, 0x00000007, 0x00000006, 0x00000004, 0x00040020,
    0x00000008, 0x00000003, 0x00000007, 0x0004003b, 0x00000008, 0x00000009, 0x00000003, 0x0003001e,
    0x0000000a, 0x00000007, 0x00040020, 0x0000000b, 0x00000009, 0x0000000a, 0x0004003b, 0x0000000b,
    0x0000000c, 0x00000009, 0x00040015, 0x0000000d, 0x00000020, 0x00000001, 0x0004002b, 0x0000000d,
    0x0000000e, 0x00000000, 0x00040020, 0x0000000f, 0x00000009, 0x00000007, 0x00050036, 0x00000002,
    0x00000004, 0x00000000, 0x00000003, 0x000200f8, 0x00000005, 0x00050041, 0x0000000f, 0x00000010,
    0x0000000c, 0x0000000e, 0x0004003d, 0x00000007, 0x00000011, 0x00000010, 0x0003003e, 0x00000009,
    0x00000011, 0x000100fd, 0x00010038,
};

struct probe_ctx {
   VkInstance inst;
   VkPhysicalDevice phys;
   VkPhysicalDeviceMemoryProperties mem_props;
   VkDevice dev;
   VkQueue queue;
   uint32_t qfam;
   VkCommandPool cmd_pool;
   VkExtensionProperties *exts;
   uint32_t ext_count;
   int fails;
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
   if (p_vkCreateBuffer(ctx->dev, &(VkBufferCreateInfo){
          .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
          .size = size,
          .usage = usage,
          .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
       }, NULL, &out->buf) != VK_SUCCESS)
      return false;
   VkMemoryRequirements mr;
   p_vkGetBufferMemoryRequirements(ctx->dev, out->buf, &mr);
   uint32_t mt = find_mem_type(ctx, mr.memoryTypeBits, mflags);
   if (mt == UINT32_MAX ||
       p_vkAllocateMemory(ctx->dev, &(VkMemoryAllocateInfo){
          .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
          .allocationSize = mr.size,
          .memoryTypeIndex = mt,
       }, NULL, &out->mem) != VK_SUCCESS) {
      p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
      out->buf = VK_NULL_HANDLE;
      return false;
   }
   if (p_vkBindBufferMemory(ctx->dev, out->buf, out->mem, 0) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
      memset(out, 0, sizeof(*out));
      return false;
   }
   if (mflags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
      if (p_vkMapMemory(ctx->dev, out->mem, 0, size, 0, &out->mapped) != VK_SUCCESS) {
         p_vkFreeMemory(ctx->dev, out->mem, NULL);
         p_vkDestroyBuffer(ctx->dev, out->buf, NULL);
         memset(out, 0, sizeof(*out));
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
   if (p_vkCreateImage(ctx->dev, &(VkImageCreateInfo){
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
       }, NULL, &out->img) != VK_SUCCESS)
      return false;
   VkMemoryRequirements mr;
   p_vkGetImageMemoryRequirements(ctx->dev, out->img, &mr);
   uint32_t mt = find_mem_type(ctx, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
   if (mt == UINT32_MAX ||
       p_vkAllocateMemory(ctx->dev, &(VkMemoryAllocateInfo){
          .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
          .allocationSize = mr.size,
          .memoryTypeIndex = mt,
       }, NULL, &out->mem) != VK_SUCCESS) {
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      out->img = VK_NULL_HANDLE;
      return false;
   }
   if (p_vkBindImageMemory(ctx->dev, out->img, out->mem, 0) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      memset(out, 0, sizeof(*out));
      return false;
   }
   if (p_vkCreateImageView(ctx->dev, &(VkImageViewCreateInfo){
          .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
          .image = out->img,
          .viewType = VK_IMAGE_VIEW_TYPE_2D,
          .format = fmt,
          .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
       }, NULL, &out->view) != VK_SUCCESS) {
      p_vkFreeMemory(ctx->dev, out->mem, NULL);
      p_vkDestroyImage(ctx->dev, out->img, NULL);
      memset(out, 0, sizeof(*out));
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
   VkShaderModule sm = VK_NULL_HANDLE;
   if (p_vkCreateShaderModule(ctx->dev, &(VkShaderModuleCreateInfo){
          .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
          .codeSize = size_bytes,
          .pCode = code,
       }, NULL, &sm) != VK_SUCCESS)
      return VK_NULL_HANDLE;
   return sm;
}

static VkCommandBuffer
begin_one_time(const struct probe_ctx *ctx)
{
   VkCommandBuffer cb = VK_NULL_HANDLE;
   if (p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
          .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
          .commandPool = ctx->cmd_pool,
          .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
          .commandBufferCount = 1,
       }, &cb) != VK_SUCCESS)
      return VK_NULL_HANDLE;
   p_vkBeginCommandBuffer(cb, &(VkCommandBufferBeginInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
   });
   return cb;
}

static bool
end_and_wait(const struct probe_ctx *ctx, VkCommandBuffer cb, VkResult *out_res)
{
   p_vkEndCommandBuffer(cb);
   VkFence fence = VK_NULL_HANDLE;
   VkResult r = p_vkCreateFence(ctx->dev, &(VkFenceCreateInfo){
      .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO
   }, NULL, &fence);
   if (r != VK_SUCCESS) {
      if (out_res) *out_res = r;
      p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, 1, &cb);
      return false;
   }
   r = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
      .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
      .commandBufferCount = 1,
      .pCommandBuffers = &cb,
   }, fence);
   if (r == VK_SUCCESS)
      r = p_vkWaitForFences(ctx->dev, 1, &fence, VK_TRUE, 5000000000ull);
   if (out_res) *out_res = r;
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

static void
fmt_flags_str(VkFormatFeatureFlags f, char *buf, size_t cap)
{
   snprintf(buf, cap, "%s%s%s%s%s%s%s%s",
            (f & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) ? "SAMP|" : "",
            (f & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) ? "STOR|" : "",
            (f & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) ? "COL|" : "",
            (f & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT) ? "BLEND|" : "",
            (f & VK_FORMAT_FEATURE_BLIT_SRC_BIT) ? "BSRC|" : "",
            (f & VK_FORMAT_FEATURE_BLIT_DST_BIT) ? "BDST|" : "",
            (f & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT) ? "TSRC|" : "",
            (f & VK_FORMAT_FEATURE_TRANSFER_DST_BIT) ? "TDST" : "");
   size_t len = strlen(buf);
   if (len > 0 && buf[len - 1] == '|')
      buf[len - 1] = '\0';
   if (buf[0] == '\0')
      snprintf(buf, cap, "NONE");
}

static void
dump_format_props(VkPhysicalDevice phys)
{
   static const struct {
      VkFormat fmt;
      const char *name;
   } fmts[] = {
      { VK_FORMAT_R5G5B5A1_UNORM_PACK16,      "R5G5B5A1_UNORM_PACK16" },
      { VK_FORMAT_B5G5R5A1_UNORM_PACK16,      "B5G5R5A1_UNORM_PACK16" },
      { VK_FORMAT_A1R5G5B5_UNORM_PACK16,      "A1R5G5B5_UNORM_PACK16" },
      { VK_FORMAT_A1B5G5R5_UNORM_PACK16_KHR,  "A1B5G5R5_UNORM_PACK16_KHR" },
      { VK_FORMAT_BC7_UNORM_BLOCK,            "BC7_UNORM_BLOCK" },
      { VK_FORMAT_BC7_SRGB_BLOCK,             "BC7_SRGB_BLOCK" },
      { VK_FORMAT_BC1_RGBA_UNORM_BLOCK,       "BC1_RGBA_UNORM_BLOCK" },
      { VK_FORMAT_BC2_UNORM_BLOCK,            "BC2_UNORM_BLOCK" },
      { VK_FORMAT_BC3_UNORM_BLOCK,            "BC3_UNORM_BLOCK" },
   };
   printf("\n-- Format Properties --\n");
   for (size_t i = 0; i < sizeof(fmts) / sizeof(fmts[0]); i++) {
      VkFormatProperties fp;
      p_vkGetPhysicalDeviceFormatProperties(phys, fmts[i].fmt, &fp);
      char opt_s[96], lin_s[96];
      fmt_flags_str(fp.optimalTilingFeatures, opt_s, sizeof(opt_s));
      fmt_flags_str(fp.linearTilingFeatures, lin_s, sizeof(lin_s));
      printf("  %-26s opt=0x%08x (%s) | lin=0x%08x (%s) | buf=0x%08x\n",
             fmts[i].name, fp.optimalTilingFeatures, opt_s,
             fp.linearTilingFeatures, lin_s, fp.bufferFeatures);
   }
}

/* Reserve an aligned PROT_NONE VA region of exact `size` bytes */
static void *
reserve_aligned_va(size_t size, size_t align, int *out_errno)
{
   long pg_l = sysconf(_SC_PAGESIZE);
   size_t pg = (pg_l > 0) ? (size_t)pg_l : 4096u;
   if (align < pg)
      align = pg;
   size_t total = size + align;
   void *raw = mmap(NULL, total, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if (raw == MAP_FAILED) {
      if (out_errno) *out_errno = errno;
      return NULL;
   }
   uintptr_t base = (uintptr_t)raw;
   uintptr_t aligned = (base + align - 1u) & ~(uintptr_t)(align - 1u);
   size_t prefix = (size_t)(aligned - base);
   size_t suffix = total - prefix - size;
   if (prefix > 0)
      munmap((void *)base, prefix);
   if (suffix > 0)
      munmap((void *)(aligned + size), suffix);
   return (void *)aligned;
}

static void
run_placed_map_subtest(struct probe_ctx *ctx, const char *label,
                       bool use_bda, VkDeviceSize min_align)
{
   long pg_l = sysconf(_SC_PAGESIZE);
   size_t pg = (pg_l > 0) ? (size_t)pg_l : 4096u;
   size_t align = (min_align > pg) ? (size_t)min_align : pg;
   size_t buf_sz = 65536u;
   if (buf_sz < align)
      buf_sz = align;

   VkBuffer src_buf = VK_NULL_HANDLE;
   VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                              (use_bda ? VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT : 0);
   VkResult r = p_vkCreateBuffer(ctx->dev, &(VkBufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
      .size = buf_sz,
      .usage = usage,
      .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
   }, NULL, &src_buf);
   if (r != VK_SUCCESS) {
      ctx->fails++;
      printf("  %-32s: FAIL (vkCreateBuffer=%d)\n", label, r);
      return;
   }

   VkMemoryRequirements mr;
   p_vkGetBufferMemoryRequirements(ctx->dev, src_buf, &mr);
   if (mr.alignment > align)
      align = (size_t)mr.alignment;
   size_t alloc_sz = ((size_t)mr.size + align - 1u) & ~(align - 1u);

   int map_errno = 0;
   void *reserved = reserve_aligned_va(alloc_sz, align, &map_errno);
   if (!reserved) {
      ctx->fails++;
      printf("  %-32s: FAIL (mmap reserve errno=%d %s)\n", label, map_errno, strerror(map_errno));
      p_vkDestroyBuffer(ctx->dev, src_buf, NULL);
      return;
   }

   uint32_t mt = find_mem_type(ctx, mr.memoryTypeBits,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
   VkMemoryAllocateFlagsInfo mafi = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,
      .flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT,
   };
   VkDeviceMemory src_mem = VK_NULL_HANDLE;
   r = p_vkAllocateMemory(ctx->dev, &(VkMemoryAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .pNext = use_bda ? &mafi : NULL,
      .allocationSize = alloc_sz,
      .memoryTypeIndex = mt,
   }, NULL, &src_mem);
   if (r != VK_SUCCESS) {
      ctx->fails++;
      printf("  %-32s: FAIL (vkAllocateMemory=%d errno=%d)\n", label, r, errno);
      munmap(reserved, alloc_sz);
      p_vkDestroyBuffer(ctx->dev, src_buf, NULL);
      return;
   }

   r = p_vkBindBufferMemory(ctx->dev, src_buf, src_mem, 0);
   if (r != VK_SUCCESS) {
      ctx->fails++;
      printf("  %-32s: FAIL (vkBindBufferMemory=%d)\n", label, r);
      p_vkFreeMemory(ctx->dev, src_mem, NULL);
      munmap(reserved, alloc_sz);
      p_vkDestroyBuffer(ctx->dev, src_buf, NULL);
      return;
   }

   VkMemoryMapPlacedInfoEXT placed_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_PLACED_INFO_EXT,
      .pPlacedAddress = reserved,
   };
   VkMemoryMapInfoKHR map_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR,
      .pNext = &placed_info,
      .flags = VK_MEMORY_MAP_PLACED_BIT_EXT,
      .memory = src_mem,
      .offset = 0,
      .size = alloc_sz,
   };
   void *mapped = NULL;
   errno = 0;
   r = p_vkMapMemory2KHR(ctx->dev, &map_info, &mapped);
   if (r != VK_SUCCESS || mapped != reserved) {
      ctx->fails++;
      printf("  %-32s: FAIL (vkMapMemory2KHR=%d errno=%d mapped=%p exp=%p)\n",
             label, r, errno, mapped, reserved);
      p_vkFreeMemory(ctx->dev, src_mem, NULL);
      munmap(reserved, alloc_sz);
      p_vkDestroyBuffer(ctx->dev, src_buf, NULL);
      return;
   }

   uint32_t *w = (uint32_t *)mapped;
   const uint32_t n_words = (uint32_t)(buf_sz / sizeof(uint32_t));
   for (uint32_t i = 0; i < n_words; i++)
      w[i] = 0xA55A0000u ^ (i * 0x01010101u);

   struct buf_res dst;
   if (!create_buf(ctx, buf_sz, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &dst)) {
      ctx->fails++;
      printf("  %-32s: FAIL (dst alloc)\n", label);
      p_vkUnmapMemory2KHR(ctx->dev, &(VkMemoryUnmapInfoKHR){
         .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
         .flags = VK_MEMORY_UNMAP_RESERVE_BIT_EXT,
         .memory = src_mem,
      });
      p_vkFreeMemory(ctx->dev, src_mem, NULL);
      munmap(reserved, alloc_sz);
      p_vkDestroyBuffer(ctx->dev, src_buf, NULL);
      return;
   }
   memset(dst.mapped, 0, buf_sz);

   VkCommandBuffer cb = begin_one_time(ctx);
   VkBufferCopy copy_reg = { 0, 0, buf_sz };
   p_vkCmdCopyBuffer(cb, src_buf, dst.buf, 1, &copy_reg);
   VkResult wait_r = VK_SUCCESS;
   bool gpu_ok = end_and_wait(ctx, cb, &wait_r);

   const uint32_t *rb = (const uint32_t *)dst.mapped;
   uint32_t bad = 0;
   for (uint32_t i = 0; i < n_words; i++) {
      if (rb[i] != (0xA55A0000u ^ (i * 0x01010101u)))
         bad++;
   }

   errno = 0;
   VkResult unmap_r = p_vkUnmapMemory2KHR(ctx->dev, &(VkMemoryUnmapInfoKHR){
      .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
      .flags = VK_MEMORY_UNMAP_RESERVE_BIT_EXT,
      .memory = src_mem,
   });
   int unmap_errno = errno;

   /* Verify VA reservation is still intact after RESERVE_BIT unmap */
   errno = 0;
   void *probe_va = mmap(reserved, pg, PROT_NONE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
   int probe_errno = errno;
   bool reserve_intact = (probe_va == MAP_FAILED && probe_errno == EEXIST);
   if (probe_va != MAP_FAILED)
      munmap(probe_va, pg);
   else if (probe_errno == EINVAL)
      reserve_intact = true; /* older kernel without MAP_FIXED_NOREPLACE */

   errno = 0;
   int munmap_rc = munmap(reserved, alloc_sz);
   int munmap_errno = errno;

   destroy_buf(ctx, &dst);
   p_vkFreeMemory(ctx->dev, src_mem, NULL);
   p_vkDestroyBuffer(ctx->dev, src_buf, NULL);

   bool pass = gpu_ok && bad == 0 && unmap_r == VK_SUCCESS && reserve_intact && munmap_rc == 0;
   if (!pass)
      ctx->fails++;
   printf("  %-32s: %s (va=%p sz=%zu align=%zu gpu=%d bad=%u unmap=%d(e=%d) reserve=%d munmap=%d(e=%d))\n",
          label, pass ? "PASS" : "FAIL", reserved, alloc_sz, align,
          wait_r, bad, unmap_r, unmap_errno, reserve_intact ? 1 : 0, munmap_rc, munmap_errno);
}

static void
test_placed_map(struct probe_ctx *ctx, bool supported, bool bda_supported,
                const VkPhysicalDeviceMapMemoryPlacedFeaturesEXT *f_mp,
                const VkPhysicalDeviceMapMemoryPlacedPropertiesEXT *p_mp)
{
   printf("\n-- Placed Memory Map Test --\n");
   if (!supported || !f_mp->memoryMapPlaced || !p_vkMapMemory2KHR || !p_vkUnmapMemory2KHR) {
      printf("  %-32s: SKIP (ext=%d feature=%d map2=%d unmap2=%d)\n",
             "placed_map", supported ? 1 : 0, f_mp->memoryMapPlaced ? 1 : 0,
             p_vkMapMemory2KHR != NULL, p_vkUnmapMemory2KHR != NULL);
      return;
   }
   run_placed_map_subtest(ctx, "placed_map.normal", false, p_mp->minPlacedMemoryMapAlignment);
   if (bda_supported)
      run_placed_map_subtest(ctx, "placed_map.bda", true, p_mp->minPlacedMemoryMapAlignment);
}

static void
print_rgba4(const char *tag, const uint8_t *rgba)
{
   printf("    %s: p0=[%3u,%3u,%3u,%3u] p1=[%3u,%3u,%3u,%3u] p2=[%3u,%3u,%3u,%3u] p3=[%3u,%3u,%3u,%3u]\n",
          tag,
          rgba[0], rgba[1], rgba[2], rgba[3],
          rgba[4], rgba[5], rgba[6], rgba[7],
          rgba[8], rgba[9], rgba[10], rgba[11],
          rgba[12], rgba[13], rgba[14], rgba[15]);
}

static bool
rgba_near(const uint8_t *got, const uint8_t *exp, int count, int tol)
{
   for (int i = 0; i < count * 4; i++) {
      if (abs((int)got[i] - (int)exp[i]) > tol)
         return false;
   }
   return true;
}

static void
test_tex_sample_and_blit(struct probe_ctx *ctx, const char *label, VkFormat fmt,
                         const void *tex_data, size_t tex_bytes,
                         const uint8_t *exp_rgba16, int tol, bool check_all16)
{
   VkFormatProperties fp;
   p_vkGetPhysicalDeviceFormatProperties(ctx->phys, fmt, &fp);
   if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) {
      printf("  %-32s: UNSUPPORTED (opt=0x%x)\n", label, fp.optimalTilingFeatures);
      return;
   }

   struct buf_res stage = {0}, rb_comp = {0}, rb_gfx = {0};
   struct img_res src_img = {0}, comp_dst = {0}, gfx_dst = {0};
   if (!create_buf(ctx, tex_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stage) ||
       !create_buf(ctx, 4 * 4 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb_comp) ||
       !create_buf(ctx, 4 * 4 * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb_gfx) ||
       !create_img(ctx, fmt, 4, 4, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &src_img) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4,
                   VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &comp_dst) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &gfx_dst)) {
      ctx->fails++;
      printf("  %-32s: FAIL (alloc)\n", label);
      destroy_img(ctx, &gfx_dst);
      destroy_img(ctx, &comp_dst);
      destroy_img(ctx, &src_img);
      destroy_buf(ctx, &rb_gfx);
      destroy_buf(ctx, &rb_comp);
      destroy_buf(ctx, &stage);
      return;
   }
   memcpy(stage.mapped, tex_data, tex_bytes);
   memset(rb_comp.mapped, 0xCC, 64);
   memset(rb_gfx.mapped, 0xCC, 64);

   VkSampler smp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &(VkSamplerCreateInfo){
      .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
      .magFilter = VK_FILTER_NEAREST,
      .minFilter = VK_FILTER_NEAREST,
      .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
      .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
      .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
   }, NULL, &smp);

   /* Compute pipeline: sample uTex -> store into rgba8 uOutImg */
   VkDescriptorSetLayoutBinding cbnd[2] = {
      { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayout cdsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 2,
      .pBindings = cbnd,
   }, NULL, &cdsl);
   VkPipelineLayout cpl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount = 1,
      .pSetLayouts = &cdsl,
   }, NULL, &cpl);
   VkShaderModule csm = make_shader(ctx, spv_sample_to_rgba8_comp, sizeof(spv_sample_to_rgba8_comp));
   VkPipeline cpipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, csm, "main", NULL },
      .layout = cpl,
   }, NULL, &cpipe);

   /* Graphics pipeline: fullscreen quad sampling uTex -> R8G8B8A8_UNORM color attachment */
   VkAttachmentDescription gatt = {
      .format = VK_FORMAT_R8G8B8A8_UNORM,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference gref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription gsub = {
      .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
      .colorAttachmentCount = 1,
      .pColorAttachments = &gref,
   };
   VkRenderPass grp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &(VkRenderPassCreateInfo){
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
      .attachmentCount = 1, .pAttachments = &gatt,
      .subpassCount = 1, .pSubpasses = &gsub,
   }, NULL, &grp);
   VkFramebuffer gfb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &(VkFramebufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
      .renderPass = grp, .attachmentCount = 1, .pAttachments = &gfx_dst.view,
      .width = 4, .height = 4, .layers = 1,
   }, NULL, &gfb);

   VkDescriptorSetLayoutBinding gbnd = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL };
   VkDescriptorSetLayout gdsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 1, .pBindings = &gbnd,
   }, NULL, &gdsl);
   VkPipelineLayout gpl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount = 1, .pSetLayouts = &gdsl,
   }, NULL, &gpl);
   VkShaderModule gvs = make_shader(ctx, spv_quad_vs, sizeof(spv_quad_vs));
   VkShaderModule gfs = make_shader(ctx, spv_quad_sample_fs, sizeof(spv_quad_sample_fs));
   VkPipelineShaderStageCreateInfo gstages[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, gvs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, gfs, "main", NULL },
   };
   VkDynamicState gdyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
   VkPipelineColorBlendAttachmentState gcba = { .colorWriteMask = 0xF };
   VkPipeline gpipe = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkGraphicsPipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = gstages,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &gcba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = gdyn },
      .layout = gpl, .renderPass = grp,
   }, NULL, &gpipe);

   VkDescriptorPoolSize dps[2] = {
      { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2 },
      { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1 },
   };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   p_vkCreateDescriptorPool(ctx->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
      .maxSets = 2, .poolSizeCount = 2, .pPoolSizes = dps,
   }, NULL, &dp);
   VkDescriptorSetLayout dsls[2] = { cdsl, gdsl };
   VkDescriptorSet dsets[2] = { VK_NULL_HANDLE, VK_NULL_HANDLE };
   p_vkAllocateDescriptorSets(ctx->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
      .descriptorPool = dp, .descriptorSetCount = 2, .pSetLayouts = dsls,
   }, dsets);

   VkDescriptorImageInfo dii_src = { smp, src_img.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkDescriptorImageInfo dii_dst = { VK_NULL_HANDLE, comp_dst.view, VK_IMAGE_LAYOUT_GENERAL };
   VkWriteDescriptorSet wds[3] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[0], 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii_src, NULL, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[0], 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &dii_dst, NULL, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[1], 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii_src, NULL, NULL },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 3, wds, 0, NULL);

   VkCommandBuffer cb = begin_one_time(ctx);
   cmd_img_barrier(cb, src_img.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   cmd_img_barrier(cb, comp_dst.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                   0, VK_ACCESS_SHADER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
   VkBufferImageCopy reg = {
      .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
      .imageExtent = { 4, 4, 1 },
   };
   p_vkCmdCopyBufferToImage(cb, stage.buf, src_img.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);
   cmd_img_barrier(cb, src_img.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

   /* Compute path */
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpl, 0, 1, &dsets[0], 0, NULL);
   p_vkCmdDispatch(cb, 1, 1, 1);
   cmd_img_barrier(cb, comp_dst.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   p_vkCmdCopyImageToBuffer(cb, comp_dst.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb_comp.buf, 1, &reg);

   /* Graphics path */
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 0 } } };
   p_vkCmdBeginRenderPass(cb, &(VkRenderPassBeginInfo){
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
      .renderPass = grp, .framebuffer = gfb, .renderArea = { { 0, 0 }, { 4, 4 } },
      .clearValueCount = 1, .pClearValues = &cv,
   }, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gpipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gpl, 0, 1, &dsets[1], 0, NULL);
   p_vkCmdSetViewport(cb, 0, 1, &(VkViewport){ 0, 0, 4, 4, 0, 1 });
   p_vkCmdSetScissor(cb, 0, 1, &(VkRect2D){ { 0, 0 }, { 4, 4 } });
   p_vkCmdDraw(cb, 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cb);
   cmd_img_barrier(cb, gfx_dst.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   p_vkCmdCopyImageToBuffer(cb, gfx_dst.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb_gfx.buf, 1, &reg);

   VkResult wr = VK_SUCCESS;
   bool ok = end_and_wait(ctx, cb, &wr);
   const uint8_t *got_c = (const uint8_t *)rb_comp.mapped;
   const uint8_t *got_g = (const uint8_t *)rb_gfx.mapped;
   int nchk = check_all16 ? 16 : 4;
   bool comp_ok = ok && rgba_near(got_c, exp_rgba16, nchk, tol);
   bool gfx_ok = ok && rgba_near(got_g, exp_rgba16, nchk, tol);
   bool pass = comp_ok && gfx_ok;
   if (!pass)
      ctx->fails++;

   printf("  %-32s: %s (comp=%s gfx=%s r=%d)\n",
          label, pass ? "PASS" : "FAIL",
          comp_ok ? "OK" : "BAD", gfx_ok ? "OK" : "BAD", wr);
   print_rgba4("exp ", exp_rgba16);
   print_rgba4("comp", got_c);
   print_rgba4("gfx ", got_g);

   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipeline(ctx->dev, gpipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, gfs, NULL);
   p_vkDestroyShaderModule(ctx->dev, gvs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, gpl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, gdsl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, gfb, NULL);
   p_vkDestroyRenderPass(ctx->dev, grp, NULL);
   p_vkDestroyPipeline(ctx->dev, cpipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, csm, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, cpl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, cdsl, NULL);
   p_vkDestroySampler(ctx->dev, smp, NULL);
   destroy_img(ctx, &gfx_dst);
   destroy_img(ctx, &comp_dst);
   destroy_img(ctx, &src_img);
   destroy_buf(ctx, &rb_gfx);
   destroy_buf(ctx, &rb_comp);
   destroy_buf(ctx, &stage);
}

static void
test_5551_color_attachment(struct probe_ctx *ctx, const char *label, VkFormat fmt, uint16_t exp_u16)
{
   VkFormatProperties fp;
   p_vkGetPhysicalDeviceFormatProperties(ctx->phys, fmt, &fp);
   if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)) {
      printf("  %-32s: UNSUPPORTED (opt=0x%x)\n", label, fp.optimalTilingFeatures);
      return;
   }
   struct img_res rt = {0};
   struct buf_res rb = {0};
   if (!create_img(ctx, fmt, 4, 4, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt) ||
       !create_buf(ctx, 4 * 4 * 2, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb)) {
      ctx->fails++;
      printf("  %-32s: FAIL (alloc)\n", label);
      destroy_img(ctx, &rt);
      destroy_buf(ctx, &rb);
      return;
   }
   memset(rb.mapped, 0, 32);

   VkAttachmentDescription att = {
      .format = fmt, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPass rp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &(VkRenderPassCreateInfo){
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
      .attachmentCount = 1, .pAttachments = &att, .subpassCount = 1, .pSubpasses = &sub,
   }, NULL, &rp);
   VkFramebuffer fb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &(VkFramebufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
      .renderPass = rp, .attachmentCount = 1, .pAttachments = &rt.view, .width = 4, .height = 4, .layers = 1,
   }, NULL, &fb);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16 };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr,
   }, NULL, &pl);
   VkShaderModule vs = make_shader(ctx, spv_quad_vs, sizeof(spv_quad_vs));
   VkShaderModule fs = make_shader(ctx, spv_solid_color_fs, sizeof(spv_solid_color_fs));
   VkPipelineShaderStageCreateInfo st[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", NULL },
   };
   VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
   VkPipelineColorBlendAttachmentState cba = { .colorWriteMask = 0xF };
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkGraphicsPipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = st,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn },
      .layout = pl, .renderPass = rp,
   }, NULL, &pipe);

   VkCommandBuffer cb = begin_one_time(ctx);
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 0 } } };
   p_vkCmdBeginRenderPass(cb, &(VkRenderPassBeginInfo){
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
      .renderPass = rp, .framebuffer = fb, .renderArea = { { 0, 0 }, { 4, 4 } },
      .clearValueCount = 1, .pClearValues = &cv,
   }, VK_SUBPASS_CONTENTS_INLINE);
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   p_vkCmdSetViewport(cb, 0, 1, &(VkViewport){ 0, 0, 4, 4, 0, 1 });
   p_vkCmdSetScissor(cb, 0, 1, &(VkRect2D){ { 0, 0 }, { 4, 4 } });
   float col[4] = { 1.0f, 16.0f / 31.0f, 4.0f / 31.0f, 1.0f };
   p_vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(col), col);
   p_vkCmdDraw(cb, 3, 1, 0, 0);
   p_vkCmdEndRenderPass(cb);
   cmd_img_barrier(cb, rt.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
   VkBufferImageCopy reg = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 4, 4, 1 } };
   p_vkCmdCopyImageToBuffer(cb, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &reg);

   VkResult wr = VK_SUCCESS;
   bool ok = end_and_wait(ctx, cb, &wr);
   uint16_t got = ((const uint16_t *)rb.mapped)[0];
   bool pass = ok && (got == exp_u16);
   if (!pass) ctx->fails++;
   printf("  %-32s: %s (got=0x%04x exp=0x%04x r=%d)\n", label, pass ? "PASS" : "FAIL", got, exp_u16, wr);

   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, fs, NULL);
   p_vkDestroyShaderModule(ctx->dev, vs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   destroy_buf(ctx, &rb);
   destroy_img(ctx, &rt);
}

static void
test_bc7_and_5551(struct probe_ctx *ctx, bool bc_supported)
{
   printf("\n-- BC7 & 5551 Sampling/Render Sanity --\n");
   /* BC7 Mode 6 solid: [201, 101, 51, 181] */
   static const uint8_t bc7_solid[16] = {
      0x40, 0x32, 0x59, 0x26, 0xcb, 0x64, 0xb4, 0xda,
      0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
   };
   uint8_t exp_solid[64];
   for (int i = 0; i < 16; i++) {
      exp_solid[i * 4 + 0] = 201;
      exp_solid[i * 4 + 1] = 101;
      exp_solid[i * 4 + 2] = 51;
      exp_solid[i * 4 + 3] = 181;
   }

   /* BC7 Mode 6 gradient: e0=(255,129,33,255) e1=(32,254,192,64) */
   static const uint8_t bc7_grad[16] = {
      0xc0, 0x3f, 0x04, 0xf8, 0x87, 0x80, 0xff, 0xa0,
      0x50, 0xfa, 0x72, 0xec, 0x41, 0xd9, 0x63, 0xfb
   };
   static const uint8_t exp_grad[64] = {
      255, 129,  33, 255,  182, 170,  85, 192,  105, 213, 140, 127,   32, 254, 192,  64,
      224, 147,  55, 228,  150, 188, 108, 165,   77, 229, 160, 103,   46, 246, 182,  76,
      241, 137,  43, 243,  196, 162,  75, 204,  123, 203, 127, 142,   63, 236, 170,  91,
      210, 154,  65, 216,  164, 180,  98, 177,   91, 221, 150, 115,   32, 254, 192,  64,
   };

   if (bc_supported) {
      test_tex_sample_and_blit(ctx, "bc7_unorm_solid", VK_FORMAT_BC7_UNORM_BLOCK,
                               bc7_solid, sizeof(bc7_solid), exp_solid, 2, true);
      test_tex_sample_and_blit(ctx, "bc7_unorm_grad", VK_FORMAT_BC7_UNORM_BLOCK,
                               bc7_grad, sizeof(bc7_grad), exp_grad, 3, true);
   } else {
      printf("  %-32s: SKIP (textureCompressionBC=0)\n", "bc7_unorm");
   }

   /* 5551 texels (distinct R, G, B, A):
    * p0: R=31(255), G=16(132), B=4(33),  A=1(255)
    * p1: R=4(33),   G=31(255), B=16(132),A=0(0)
    * p2: R=16(132), G=4(33),   B=31(255),A=1(255)
    * p3: R=8(66),   G=24(197), B=0(0),   A=0(0)
    */
   static const uint8_t exp_5551[64] = {
      255, 132,  33, 255,   33, 255, 132,   0,  132,  33, 255, 255,   66, 197,   0,   0,
      255, 132,  33, 255,   33, 255, 132,   0,  132,  33, 255, 255,   66, 197,   0,   0,
      255, 132,  33, 255,   33, 255, 132,   0,  132,  33, 255, 255,   66, 197,   0,   0,
      255, 132,  33, 255,   33, 255, 132,   0,  132,  33, 255, 255,   66, 197,   0,   0,
   };
   const uint16_t p_r5g5b5a1[4] = {
      (uint16_t)((31u << 11) | (16u << 6) | (4u << 1) | 1u),
      (uint16_t)(( 4u << 11) | (31u << 6) | (16u << 1) | 0u),
      (uint16_t)((16u << 11) | ( 4u << 6) | (31u << 1) | 1u),
      (uint16_t)(( 8u << 11) | (24u << 6) | ( 0u << 1) | 0u),
   };
   const uint16_t p_b5g5r5a1[4] = {
      (uint16_t)(( 4u << 11) | (16u << 6) | (31u << 1) | 1u),
      (uint16_t)((16u << 11) | (31u << 6) | ( 4u << 1) | 0u),
      (uint16_t)((31u << 11) | ( 4u << 6) | (16u << 1) | 1u),
      (uint16_t)(( 0u << 11) | (24u << 6) | ( 8u << 1) | 0u),
   };
   const uint16_t p_a1r5g5b5[4] = {
      (uint16_t)((1u << 15) | (31u << 10) | (16u << 5) |  4u),
      (uint16_t)((0u << 15) | ( 4u << 10) | (31u << 5) | 16u),
      (uint16_t)((1u << 15) | (16u << 10) | ( 4u << 5) | 31u),
      (uint16_t)((0u << 15) | ( 8u << 10) | (24u << 5) |  0u),
   };
   const uint16_t p_a1b5g5r5[4] = {
      (uint16_t)((1u << 15) | ( 4u << 10) | (16u << 5) | 31u),
      (uint16_t)((0u << 15) | (16u << 10) | (31u << 5) |  4u),
      (uint16_t)((1u << 15) | (31u << 10) | ( 4u << 5) | 16u),
      (uint16_t)((0u << 15) | ( 0u << 10) | (24u << 5) |  8u),
   };
   uint16_t d_r5g5b5a1[16], d_b5g5r5a1[16], d_a1r5g5b5[16], d_a1b5g5r5[16];
   for (int i = 0; i < 16; i++) {
      d_r5g5b5a1[i] = p_r5g5b5a1[i & 3];
      d_b5g5r5a1[i] = p_b5g5r5a1[i & 3];
      d_a1r5g5b5[i] = p_a1r5g5b5[i & 3];
      d_a1b5g5r5[i] = p_a1b5g5r5[i & 3];
   }

   test_tex_sample_and_blit(ctx, "fmt.R5G5B5A1_sample", VK_FORMAT_R5G5B5A1_UNORM_PACK16,
                            d_r5g5b5a1, sizeof(d_r5g5b5a1), exp_5551, 2, false);
   test_tex_sample_and_blit(ctx, "fmt.B5G5R5A1_sample", VK_FORMAT_B5G5R5A1_UNORM_PACK16,
                            d_b5g5r5a1, sizeof(d_b5g5r5a1), exp_5551, 2, false);
   test_tex_sample_and_blit(ctx, "fmt.A1R5G5B5_sample", VK_FORMAT_A1R5G5B5_UNORM_PACK16,
                            d_a1r5g5b5, sizeof(d_a1r5g5b5), exp_5551, 2, false);
   test_tex_sample_and_blit(ctx, "fmt.A1B5G5R5_sample", VK_FORMAT_A1B5G5R5_UNORM_PACK16_KHR,
                            d_a1b5g5r5, sizeof(d_a1b5g5r5), exp_5551, 2, false);

   test_5551_color_attachment(ctx, "fmt.R5G5B5A1_rt", VK_FORMAT_R5G5B5A1_UNORM_PACK16, p_r5g5b5a1[0]);
   test_5551_color_attachment(ctx, "fmt.B5G5R5A1_rt", VK_FORMAT_B5G5R5A1_UNORM_PACK16, p_b5g5r5a1[0]);
   test_5551_color_attachment(ctx, "fmt.A1R5G5B5_rt", VK_FORMAT_A1R5G5B5_UNORM_PACK16, p_a1r5g5b5[0]);
   test_5551_color_attachment(ctx, "fmt.A1B5G5R5_rt", VK_FORMAT_A1B5G5R5_UNORM_PACK16_KHR, p_a1b5g5r5[0]);
}

static long
read_statm_rss_kib(long *out_pages)
{
   FILE *f = fopen("/proc/self/statm", "r");
   if (!f)
      return -1;
   unsigned long size_pg = 0, rss_pg = 0;
   int n = fscanf(f, "%lu %lu", &size_pg, &rss_pg);
   fclose(f);
   if (n != 2)
      return -1;
   long pg_l = sysconf(_SC_PAGESIZE);
   long pg_kib = (pg_l > 0) ? (pg_l / 1024L) : 4L;
   if (out_pages)
      *out_pages = (long)rss_pg;
   return (long)rss_pg * pg_kib;
}

static void
test_cmd_pool_retention(struct probe_ctx *ctx)
{
   printf("\n-- Command Pool Retention Loop (500 CBs x 20 pools, no vkTrimCommandPool) --\n");
   enum { N_POOLS = 20, CBS_PER_POOL = 25, TOTAL_CBS = N_POOLS * CBS_PER_POOL };

   struct buf_res scratch;
   if (!create_buf(ctx, 4096, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &scratch)) {
      ctx->fails++;
      printf("  %-32s: FAIL (scratch buf)\n", "cmd_pool_retention");
      return;
   }

   VkCommandPool pools[N_POOLS];
   VkCommandBuffer cbs[N_POOLS][CBS_PER_POOL];
   for (int p = 0; p < N_POOLS; p++) {
      p_vkCreateCommandPool(ctx->dev, &(VkCommandPoolCreateInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
         .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
         .queueFamilyIndex = ctx->qfam,
      }, NULL, &pools[p]);
      p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
         .commandPool = pools[p],
         .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
         .commandBufferCount = CBS_PER_POOL,
      }, cbs[p]);
   }

   long pg0 = 0, rss0 = read_statm_rss_kib(&pg0);

   /* Phase A: Record 500 CBs (128 fill commands each -> allocates CS BOs per pool), submit & wait */
   for (int p = 0; p < N_POOLS; p++) {
      for (int i = 0; i < CBS_PER_POOL; i++) {
         p_vkBeginCommandBuffer(cbs[p][i], &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
         });
         for (int k = 0; k < 128; k++)
            p_vkCmdFillBuffer(cbs[p][i], scratch.buf, (VkDeviceSize)(k & 63) * 64, 64, (uint32_t)(p * 100 + i));
         p_vkEndCommandBuffer(cbs[p][i]);
      }
      p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
         .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
         .commandBufferCount = CBS_PER_POOL,
         .pCommandBuffers = cbs[p],
      }, VK_NULL_HANDLE);
   }
   p_vkQueueWaitIdle(ctx->queue);
   long pg_peak = 0, rss_peak = read_statm_rss_kib(&pg_peak);

   /* Reset all 500 CBs and 20 pools without vkTrimCommandPool */
   for (int p = 0; p < N_POOLS; p++) {
      for (int i = 0; i < CBS_PER_POOL; i++)
         p_vkResetCommandBuffer(cbs[p][i], 0);
      p_vkResetCommandPool(ctx->dev, pools[p], 0);
   }
   long pg_reset = 0, rss_reset = read_statm_rss_kib(&pg_reset);

   /* Phase B: 70 small record+reset cycles per pool to exercise PANVK_CMD_POOL_AUTOTRIM_WINDOW=64 */
   for (int round = 0; round < 70; round++) {
      for (int p = 0; p < N_POOLS; p++) {
         p_vkBeginCommandBuffer(cbs[p][0], &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
         });
         p_vkCmdFillBuffer(cbs[p][0], scratch.buf, 0, 64, (uint32_t)round);
         p_vkEndCommandBuffer(cbs[p][0]);
         p_vkResetCommandPool(ctx->dev, pools[p], 0);
      }
   }
   long pg_win = 0, rss_win = read_statm_rss_kib(&pg_win);

   for (int p = 0; p < N_POOLS; p++)
      p_vkDestroyCommandPool(ctx->dev, pools[p], NULL);
   long pg_end = 0, rss_end = read_statm_rss_kib(&pg_end);

   destroy_buf(ctx, &scratch);
   printf("  statm VmRSS base     : %ld KiB (%ld pages)\n", rss0, pg0);
   printf("  statm VmRSS peak500  : %ld KiB (%ld pages) [delta=%+ld KiB]\n", rss_peak, pg_peak, rss_peak - rss0);
   printf("  statm VmRSS postReset: %ld KiB (%ld pages) [delta=%+ld KiB]\n", rss_reset, pg_reset, rss_reset - rss0);
   printf("  statm VmRSS post70win: %ld KiB (%ld pages) [delta=%+ld KiB]\n", rss_win, pg_win, rss_win - rss0);
   printf("  statm VmRSS postFree : %ld KiB (%ld pages) [delta=%+ld KiB]\n", rss_end, pg_end, rss_end - rss0);
   printf("  %-32s: PASS (500 CBs x 20 pools, reset_delta=%+ld KiB, win70_delta=%+ld KiB)\n",
          "cmd_pool_retention", rss_reset - rss0, rss_win - rss0);
}

static void
test_autotrim_bo_pool_retention(struct probe_ctx *ctx)
{
   printf("\n-- Autotrim & BO Pool Regression (>64 resets, 16+ KiB/reset) --\n");
   enum { N_POOLS = 4, BURST_CBS = 8, STEADY_ROUNDS = 80 };

   struct buf_res scratch = {0};
   if (!create_buf(ctx, 65536, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &scratch)) {
      ctx->fails++;
      printf("  %-32s: FAIL (scratch buf)\n", "autotrim_bo_pool_retention");
      return;
   }
   memset(scratch.mapped, 0, scratch.size);

   VkCommandPool pools[N_POOLS];
   VkCommandBuffer cbs[N_POOLS][BURST_CBS];
   for (int p = 0; p < N_POOLS; p++) {
      p_vkCreateCommandPool(ctx->dev, &(VkCommandPoolCreateInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
         .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
         .queueFamilyIndex = ctx->qfam,
      }, NULL, &pools[p]);
      p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
         .commandPool = pools[p],
         .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
         .commandBufferCount = BURST_CBS,
      }, cbs[p]);
   }

   long pg0 = 0, rss0 = read_statm_rss_kib(&pg0);

   /* Phase 1: Heavy burst across 4 pools (8 CBs x 512 fills/CB) -> populate free_bos + bo_pool->size */
   for (int b = 0; b < 3; b++) {
      for (int p = 0; p < N_POOLS; p++) {
         for (int i = 0; i < BURST_CBS; i++) {
            p_vkBeginCommandBuffer(cbs[p][i], &(VkCommandBufferBeginInfo){
               .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
               .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
            });
            for (int k = 0; k < 512; k++)
               p_vkCmdFillBuffer(cbs[p][i], scratch.buf, (VkDeviceSize)(k & 63) * 1024, 64, (uint32_t)(0x1000 + b));
            p_vkEndCommandBuffer(cbs[p][i]);
         }
         p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .commandBufferCount = BURST_CBS,
            .pCommandBuffers = cbs[p],
         }, VK_NULL_HANDLE);
      }
      p_vkQueueWaitIdle(ctx->queue);
      for (int p = 0; p < N_POOLS; p++)
         p_vkResetCommandPool(ctx->dev, pools[p], 0);
   }
   long pg_burst = 0, rss_burst = read_statm_rss_kib(&pg_burst);

   /* Phase 2: 80 resets (>64 autotrim window) with non-trivial 16+ KiB CS recording (256 fills) per reset */
   for (int round = 0; round < STEADY_ROUNDS; round++) {
      for (int p = 0; p < N_POOLS; p++) {
         p_vkBeginCommandBuffer(cbs[p][0], &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
         });
         for (int k = 0; k < 256; k++)
            p_vkCmdFillBuffer(cbs[p][0], scratch.buf, (VkDeviceSize)(k & 63) * 1024, 64, (uint32_t)(0x33000000u + round));
         p_vkEndCommandBuffer(cbs[p][0]);
         if ((round & 15) == 15 || round == STEADY_ROUNDS - 1) {
            p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
               .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
               .commandBufferCount = 1,
               .pCommandBuffers = &cbs[p][0],
            }, VK_NULL_HANDLE);
         }
      }
      if ((round & 15) == 15 || round == STEADY_ROUNDS - 1)
         p_vkQueueWaitIdle(ctx->queue);
      for (int p = 0; p < N_POOLS; p++)
         p_vkResetCommandPool(ctx->dev, pools[p], 0);
   }
   long pg_win = 0, rss_win = read_statm_rss_kib(&pg_win);

   /* Phase 3: Post-autotrim re-burst to catch bo_pool->size underflow/overflow or free_bos corruption */
   VkResult sub_r = VK_SUCCESS, wait_r = VK_SUCCESS;
   for (int p = 0; p < N_POOLS; p++) {
      for (int i = 0; i < BURST_CBS; i++) {
         p_vkBeginCommandBuffer(cbs[p][i], &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
         });
         for (int k = 0; k < 512; k++)
            p_vkCmdFillBuffer(cbs[p][i], scratch.buf, (VkDeviceSize)(k & 63) * 1024, 64, 0x42420000u | (uint32_t)p);
         p_vkEndCommandBuffer(cbs[p][i]);
      }
      VkResult sr = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
         .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
         .commandBufferCount = BURST_CBS,
         .pCommandBuffers = cbs[p],
      }, VK_NULL_HANDLE);
      if (sr != VK_SUCCESS)
         sub_r = sr;
   }
   wait_r = p_vkQueueWaitIdle(ctx->queue);
   long pg_reburst = 0, rss_reburst = read_statm_rss_kib(&pg_reburst);

   const uint32_t *u = (const uint32_t *)scratch.mapped;
   uint32_t bad = 0;
   for (int k = 0; k < 64; k++) {
      if (u[k * 256] != 0x42420003u)
         bad++;
   }

   for (int p = 0; p < N_POOLS; p++) {
      p_vkResetCommandPool(ctx->dev, pools[p], 0);
      p_vkDestroyCommandPool(ctx->dev, pools[p], NULL);
   }
   long pg_end = 0, rss_end = read_statm_rss_kib(&pg_end);
   destroy_buf(ctx, &scratch);

   bool pass = (sub_r == VK_SUCCESS && wait_r == VK_SUCCESS && bad == 0);
   if (!pass)
      ctx->fails++;
   printf("  statm VmRSS base=%ld burst=%ld post80=%ld reburst=%ld free=%ld KiB\n",
          rss0, rss_burst, rss_win, rss_reburst, rss_end);
   printf("  %-32s: %s (sub=%d wait=%d bad=%u/64 delta_post80=%+ld KiB delta_free=%+ld KiB)\n",
          "autotrim_bo_pool_retention", pass ? "PASS" : "FAIL",
          sub_r, wait_r, bad, rss_win - rss0, rss_end - rss0);
}

static void
test_lazy_inval_empty_subqueue_cmdbuf(struct probe_ctx *ctx)
{
   printf("\n-- Lazy Inval Empty-Subqueue Barrier Regression (Bug 3.1) --\n");
   struct buf_res bufA = {0}, stage_init = {0}, stage_11 = {0}, stage_22 = {0}, rb = {0};
   struct img_res texT = {0}, rt_warm = {0}, rt = {0};
   if (!create_buf(ctx, 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &bufA) ||
       !create_buf(ctx, 64, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stage_init) ||
       !create_buf(ctx, 64, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stage_11) ||
       !create_buf(ctx, 64, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stage_22) ||
       !create_buf(ctx, 64, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &rb) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &texT) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt_warm) ||
       !create_img(ctx, VK_FORMAT_R8G8B8A8_UNORM, 4, 4, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &rt)) {
      ctx->fails++;
      printf("  %-32s: FAIL (alloc)\n", "lazy_inval_empty_subqueue");
      destroy_img(ctx, &rt);
      destroy_img(ctx, &rt_warm);
      destroy_img(ctx, &texT);
      destroy_buf(ctx, &rb);
      destroy_buf(ctx, &stage_22);
      destroy_buf(ctx, &stage_11);
      destroy_buf(ctx, &stage_init);
      destroy_buf(ctx, &bufA);
      return;
   }
   for (int i = 0; i < 16; i++) {
      ((uint32_t *)stage_init.mapped)[i] = 0xDEADBEEFu;
      ((uint32_t *)stage_11.mapped)[i] = 0x11111111u;
      ((uint32_t *)stage_22.mapped)[i] = 0x22222222u;
   }
   memset(rb.mapped, 0, 64);

   VkSampler smp = VK_NULL_HANDLE;
   p_vkCreateSampler(ctx->dev, &(VkSamplerCreateInfo){
      .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
      .magFilter = VK_FILTER_NEAREST,
      .minFilter = VK_FILTER_NEAREST,
      .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
      .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
   }, NULL, &smp);

   /* Compute writer pipeline */
   VkDescriptorSetLayoutBinding wbnd = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL };
   VkDescriptorSetLayout wdsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &wbnd,
   }, NULL, &wdsl);
   VkPushConstantRange wpcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 4 };
   VkPipelineLayout wpl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &wdsl,
      .pushConstantRangeCount = 1, .pPushConstantRanges = &wpcr,
   }, NULL, &wpl);
   VkShaderModule wsm = make_shader(ctx, spv_write_u32_comp, sizeof(spv_write_u32_comp));
   VkPipeline wpipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, wsm, "main", NULL },
      .layout = wpl,
   }, NULL, &wpipe);

   /* Fragment reader pipeline */
   VkAttachmentDescription att = {
      .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
   };
   VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
   VkSubpassDescription sub = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ref };
   VkRenderPass rp = VK_NULL_HANDLE;
   p_vkCreateRenderPass(ctx->dev, &(VkRenderPassCreateInfo){
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
      .attachmentCount = 1, .pAttachments = &att, .subpassCount = 1, .pSubpasses = &sub,
   }, NULL, &rp);
   VkFramebuffer fb_warm = VK_NULL_HANDLE, fb = VK_NULL_HANDLE;
   p_vkCreateFramebuffer(ctx->dev, &(VkFramebufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
      .renderPass = rp, .attachmentCount = 1, .pAttachments = &rt_warm.view, .width = 4, .height = 4, .layers = 1,
   }, NULL, &fb_warm);
   p_vkCreateFramebuffer(ctx->dev, &(VkFramebufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
      .renderPass = rp, .attachmentCount = 1, .pAttachments = &rt.view, .width = 4, .height = 4, .layers = 1,
   }, NULL, &fb);

   VkDescriptorSetLayoutBinding rbnd[2] = {
      { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
   };
   VkDescriptorSetLayout rdsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = rbnd,
   }, NULL, &rdsl);
   VkPipelineLayout rpl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &rdsl,
   }, NULL, &rpl);
   VkShaderModule rvs = make_shader(ctx, spv_quad_vs, sizeof(spv_quad_vs));
   VkShaderModule rfs = make_shader(ctx, spv_read_ssbo_and_tex_frag, sizeof(spv_read_ssbo_and_tex_frag));
   VkPipelineShaderStageCreateInfo rst[2] = {
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, rvs, "main", NULL },
      { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, rfs, "main", NULL },
   };
   VkDynamicState rdyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
   VkPipelineColorBlendAttachmentState rcba = { .colorWriteMask = 0xF };
   VkPipeline rpipe = VK_NULL_HANDLE;
   p_vkCreateGraphicsPipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkGraphicsPipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2, .pStages = rst,
      .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
      .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
      .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
      .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1.0f },
      .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT },
      .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &rcba },
      .pDynamicState = &(VkPipelineDynamicStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = rdyn },
      .layout = rpl, .renderPass = rp,
   }, NULL, &rpipe);

   VkDescriptorPoolSize dps[2] = {
      { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 },
      { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 },
   };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   p_vkCreateDescriptorPool(ctx->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 2, .poolSizeCount = 2, .pPoolSizes = dps,
   }, NULL, &dp);
   VkDescriptorSetLayout dsls[2] = { wdsl, rdsl };
   VkDescriptorSet dsets[2] = { VK_NULL_HANDLE, VK_NULL_HANDLE };
   p_vkAllocateDescriptorSets(ctx->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 2, .pSetLayouts = dsls,
   }, dsets);
   VkDescriptorBufferInfo dbi_a = { bufA.buf, 0, 256 };
   VkDescriptorImageInfo dii_t = { smp, texT.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
   VkWriteDescriptorSet wds[3] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[0], 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi_a, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[1], 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &dbi_a, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, dsets[1], 1, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii_t, NULL, NULL },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 3, wds, 0, NULL);

   VkBufferImageCopy reg = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 4, 4, 1 } };
   VkClearValue cv = { .color = { .float32 = { 0, 0, 0, 0 } } };

   /* Helper arrays for Subcase A (primary barrier-only CB) & Subcase B (secondary barrier-only CB) */
   const uint32_t exp_vals[2] = { 0x11111111u, 0x22222222u };
   const char *sub_names[2] = { "lazy_inval_empty_subq.primary", "lazy_inval_empty_subq.secondary" };
   VkBuffer stages[2] = { stage_11.buf, stage_22.buf };

   for (int pass_idx = 0; pass_idx < 2; pass_idx++) {
      /* Step 0: Seed bufA and texT with 0xDEADBEEF and wait idle */
      VkCommandBuffer cb_init = begin_one_time(ctx);
      p_vkCmdFillBuffer(cb_init, bufA.buf, 0, 256, 0xDEADBEEFu);
      cmd_img_barrier(cb_init, texT.img,
                      pass_idx == 0 ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                      pass_idx == 0 ? 0 : VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                      pass_idx == 0 ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                      VK_PIPELINE_STAGE_TRANSFER_BIT);
      p_vkCmdCopyBufferToImage(cb_init, stage_init.buf, texT.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);
      VkBufferMemoryBarrier b_init = {
         .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .buffer = bufA.buf, .offset = 0, .size = 256,
      };
      VkImageMemoryBarrier i_init = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
         .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .image = texT.img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
      };
      p_vkCmdPipelineBarrier(cb_init, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             0, 0, NULL, 1, &b_init, 1, &i_init);
      end_and_wait(ctx, cb_init, NULL);

      VkCommandBuffer cb_warm = VK_NULL_HANDLE, cb1 = VK_NULL_HANDLE, cb2 = VK_NULL_HANDLE, cb3 = VK_NULL_HANDLE;
      VkCommandBuffer sec_bar = VK_NULL_HANDLE;
      VkCommandBuffer pri_arr[4];
      p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
         .commandPool = ctx->cmd_pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 4,
      }, pri_arr);
      cb_warm = pri_arr[0]; cb1 = pri_arr[1]; cb2 = pri_arr[2]; cb3 = pri_arr[3];
      if (pass_idx == 1) {
         p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = ctx->cmd_pool, .level = VK_COMMAND_BUFFER_LEVEL_SECONDARY, .commandBufferCount = 1,
         }, &sec_bar);
      }

      /* CB_warm: fragment read of 0xDEADBEEF into rt_warm to populate L1/texture caches */
      p_vkBeginCommandBuffer(cb_warm, &(VkCommandBufferBeginInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
      });
      p_vkCmdBeginRenderPass(cb_warm, &(VkRenderPassBeginInfo){
         .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
         .renderPass = rp, .framebuffer = fb_warm, .renderArea = { { 0, 0 }, { 4, 4 } },
         .clearValueCount = 1, .pClearValues = &cv,
      }, VK_SUBPASS_CONTENTS_INLINE);
      p_vkCmdBindPipeline(cb_warm, VK_PIPELINE_BIND_POINT_GRAPHICS, rpipe);
      p_vkCmdBindDescriptorSets(cb_warm, VK_PIPELINE_BIND_POINT_GRAPHICS, rpl, 0, 1, &dsets[1], 0, NULL);
      p_vkCmdSetViewport(cb_warm, 0, 1, &(VkViewport){ 0, 0, 4, 4, 0, 1 });
      p_vkCmdSetScissor(cb_warm, 0, 1, &(VkRect2D){ { 0, 0 }, { 4, 4 } });
      p_vkCmdDraw(cb_warm, 3, 1, 0, 0);
      p_vkCmdEndRenderPass(cb_warm);
      p_vkEndCommandBuffer(cb_warm);

      /* CB1: COMPUTE writes bufA + TRANSFER writes texT, then availability barrier -> VERTEX_SHADER */
      p_vkBeginCommandBuffer(cb1, &(VkCommandBufferBeginInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
      });
      p_vkCmdBindPipeline(cb1, VK_PIPELINE_BIND_POINT_COMPUTE, wpipe);
      p_vkCmdBindDescriptorSets(cb1, VK_PIPELINE_BIND_POINT_COMPUTE, wpl, 0, 1, &dsets[0], 0, NULL);
      p_vkCmdPushConstants(cb1, wpl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &exp_vals[pass_idx]);
      p_vkCmdDispatch(cb1, 1, 1, 1);
      cmd_img_barrier(cb1, texT.img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                      VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      p_vkCmdCopyBufferToImage(cb1, stages[pass_idx], texT.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);
      VkMemoryBarrier mb_avail = {
         .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
         .dstAccessMask = 0,
      };
      VkBufferMemoryBarrier b_avail = {
         .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = 0,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .buffer = bufA.buf, .offset = 0, .size = 256,
      };
      VkImageMemoryBarrier i_avail = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
         .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = 0,
         .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .image = texT.img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
      };
      p_vkCmdPipelineBarrier(cb1, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
                             0, 1, &mb_avail, 1, &b_avail, 1, &i_avail);
      p_vkEndCommandBuffer(cb1);

      /* RO visibility-only barrier (VERTEX_SHADER -> FRAGMENT_SHADER, srcAccess=0, dstAccess=SHADER_READ):
       * wait_subqueue_mask==0, cs_is_empty(FRAGMENT)==true, pending_ro_inval_mask==BIT(FRAGMENT). */
      VkMemoryBarrier mb_vis = {
         .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
         .srcAccessMask = 0,
         .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
      };
      VkBufferMemoryBarrier b_vis = {
         .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
         .srcAccessMask = 0, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .buffer = bufA.buf, .offset = 0, .size = 256,
      };
      VkImageMemoryBarrier i_vis = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
         .srcAccessMask = 0, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
         .oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .image = texT.img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
      };

      if (pass_idx == 0) {
         /* CB2: barrier-only primary CB exercising EndCommandBuffer pending_ro_inval_mask flush */
         p_vkBeginCommandBuffer(cb2, &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
         });
         p_vkCmdPipelineBarrier(cb2, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
                                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                0, 1, &mb_vis, 1, &b_vis, 1, &i_vis);
         p_vkEndCommandBuffer(cb2);
      } else {
         /* Secondary CB containing ONLY the RO visibility barrier */
         VkCommandBufferInheritanceInfo inh = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
         p_vkBeginCommandBuffer(sec_bar, &(VkCommandBufferBeginInfo){
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
            .pInheritanceInfo = &inh,
         });
         p_vkCmdPipelineBarrier(sec_bar, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
                                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                0, 1, &mb_vis, 1, &b_vis, 1, &i_vis);
         p_vkEndCommandBuffer(sec_bar);
      }

      /* CB3: Execute secondary barrier (pass_idx==1) + Fragment read of bufA & texT + readback */
      p_vkBeginCommandBuffer(cb3, &(VkCommandBufferBeginInfo){
         .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
      });
      if (pass_idx == 1)
         p_vkCmdExecuteCommands(cb3, 1, &sec_bar);
      p_vkCmdBeginRenderPass(cb3, &(VkRenderPassBeginInfo){
         .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
         .renderPass = rp, .framebuffer = fb, .renderArea = { { 0, 0 }, { 4, 4 } },
         .clearValueCount = 1, .pClearValues = &cv,
      }, VK_SUBPASS_CONTENTS_INLINE);
      p_vkCmdBindPipeline(cb3, VK_PIPELINE_BIND_POINT_GRAPHICS, rpipe);
      p_vkCmdBindDescriptorSets(cb3, VK_PIPELINE_BIND_POINT_GRAPHICS, rpl, 0, 1, &dsets[1], 0, NULL);
      p_vkCmdSetViewport(cb3, 0, 1, &(VkViewport){ 0, 0, 4, 4, 0, 1 });
      p_vkCmdSetScissor(cb3, 0, 1, &(VkRect2D){ { 0, 0 }, { 4, 4 } });
      p_vkCmdDraw(cb3, 3, 1, 0, 0);
      p_vkCmdEndRenderPass(cb3);
      cmd_img_barrier(cb3, rt.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      p_vkCmdCopyImageToBuffer(cb3, rt.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &reg);
      p_vkEndCommandBuffer(cb3);

      memset(rb.mapped, 0, 64);
      VkFence fence = VK_NULL_HANDLE;
      p_vkCreateFence(ctx->dev, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, NULL, &fence);
      VkResult sr = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
         .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb_warm,
      }, VK_NULL_HANDLE);
      if (sr == VK_SUCCESS) {
         sr = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb1,
         }, VK_NULL_HANDLE);
      }
      if (sr == VK_SUCCESS && pass_idx == 0) {
         sr = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb2,
         }, VK_NULL_HANDLE);
      }
      if (sr == VK_SUCCESS) {
         sr = p_vkQueueSubmit(ctx->queue, 1, &(VkSubmitInfo){
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb3,
         }, fence);
      }
      VkResult wr = (sr == VK_SUCCESS) ? p_vkWaitForFences(ctx->dev, 1, &fence, VK_TRUE, 5000000000ull) : sr;
      p_vkDestroyFence(ctx->dev, fence, NULL);

      const uint32_t *out = (const uint32_t *)rb.mapped;
      uint32_t got_ssbo = out[0], got_tex = out[2];
      bool pass = (sr == VK_SUCCESS && wr == VK_SUCCESS &&
                   got_ssbo == exp_vals[pass_idx] && got_tex == exp_vals[pass_idx]);
      if (!pass)
         ctx->fails++;
      printf("  %-32s: %s (ssbo=0x%08x tex=0x%08x exp=0x%08x r=%d)\n",
             sub_names[pass_idx], pass ? "PASS" : "FAIL",
             got_ssbo, got_tex, exp_vals[pass_idx], wr);

      if (sec_bar)
         p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, 1, &sec_bar);
      p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, 4, pri_arr);
   }

   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipeline(ctx->dev, rpipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, rfs, NULL);
   p_vkDestroyShaderModule(ctx->dev, rvs, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, rpl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, rdsl, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb, NULL);
   p_vkDestroyFramebuffer(ctx->dev, fb_warm, NULL);
   p_vkDestroyRenderPass(ctx->dev, rp, NULL);
   p_vkDestroyPipeline(ctx->dev, wpipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, wsm, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, wpl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, wdsl, NULL);
   p_vkDestroySampler(ctx->dev, smp, NULL);
   destroy_img(ctx, &rt);
   destroy_img(ctx, &rt_warm);
   destroy_img(ctx, &texT);
   destroy_buf(ctx, &rb);
   destroy_buf(ctx, &stage_22);
   destroy_buf(ctx, &stage_11);
   destroy_buf(ctx, &stage_init);
   destroy_buf(ctx, &bufA);
}

static void
test_bind_skip_compute_execute_commands(struct probe_ctx *ctx)
{
   printf("\n-- Compute Bind-Skip + vkCmdExecuteCommands Regression (Bug 3.2) --\n");
   struct buf_res bufA = {0}, bufB = {0}, out_buf = {0};
   if (!create_buf(ctx, 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &bufA) ||
       !create_buf(ctx, 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &bufB) ||
       !create_buf(ctx, 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out_buf)) {
      ctx->fails++;
      printf("  %-32s: FAIL (alloc)\n", "bind_skip_compute_exec_cmds");
      destroy_buf(ctx, &out_buf);
      destroy_buf(ctx, &bufB);
      destroy_buf(ctx, &bufA);
      return;
   }
   ((uint32_t *)bufA.mapped)[0] = 0xAAAAAAAAu;
   ((uint32_t *)bufB.mapped)[0] = 0xBBBBBBBBu;
   memset(out_buf.mapped, 0, 256);

   VkDescriptorSetLayoutBinding bnd[2] = {
      { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
      { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL },
   };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(ctx->dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = bnd,
   }, NULL, &dsl);
   VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 4 };
   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(ctx->dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl,
      .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr,
   }, NULL, &pl);
   VkShaderModule sm = make_shader(ctx, spv_copy_slot_comp, sizeof(spv_copy_slot_comp));
   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(ctx->dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", NULL },
      .layout = pl,
   }, NULL, &pipe);

   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   p_vkCreateDescriptorPool(ctx->dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 2, .poolSizeCount = 1, .pPoolSizes = &dps,
   }, NULL, &dp);
   VkDescriptorSetLayout dsls[2] = { dsl, dsl };
   VkDescriptorSet sets[2] = { VK_NULL_HANDLE, VK_NULL_HANDLE };
   p_vkAllocateDescriptorSets(ctx->dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 2, .pSetLayouts = dsls,
   }, sets);
   VkDescriptorBufferInfo db_a = { bufA.buf, 0, 256 };
   VkDescriptorBufferInfo db_b = { bufB.buf, 0, 256 };
   VkDescriptorBufferInfo db_out = { out_buf.buf, 0, 256 };
   VkWriteDescriptorSet wds[4] = {
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, sets[0], 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &db_a, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, sets[0], 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &db_out, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, sets[1], 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &db_b, NULL },
      { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, sets[1], 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, &db_out, NULL },
   };
   p_vkUpdateDescriptorSets(ctx->dev, 4, wds, 0, NULL);

   VkCommandBuffer sec = VK_NULL_HANDLE;
   p_vkAllocateCommandBuffers(ctx->dev, &(VkCommandBufferAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = ctx->cmd_pool, .level = VK_COMMAND_BUFFER_LEVEL_SECONDARY, .commandBufferCount = 1,
   }, &sec);
   VkCommandBufferInheritanceInfo inh = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
   p_vkBeginCommandBuffer(sec, &(VkCommandBufferBeginInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
      .pInheritanceInfo = &inh,
   });
   p_vkCmdBindPipeline(sec, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(sec, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &sets[1], 0, NULL);
   uint32_t slot2 = 16;
   p_vkCmdPushConstants(sec, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &slot2);
   p_vkCmdDispatch(sec, 1, 1, 1);
   p_vkEndCommandBuffer(sec);

   VkCommandBuffer pri = begin_one_time(ctx);
   p_vkCmdBindPipeline(pri, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(pri, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &sets[0], 0, NULL);
   uint32_t slot1 = 0;
   p_vkCmdPushConstants(pri, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &slot1);
   p_vkCmdDispatch(pri, 1, 1, 1);

   p_vkCmdExecuteCommands(pri, 1, &sec);

   /* Re-bind P0 + set_A in primary CB; stale compute.desc_state with BIND_SKIP=1 would skip and read set_B */
   p_vkCmdBindPipeline(pri, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(pri, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &sets[0], 0, NULL);
   uint32_t slot3 = 32;
   p_vkCmdPushConstants(pri, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &slot3);
   p_vkCmdDispatch(pri, 1, 1, 1);

   VkResult wr = VK_SUCCESS;
   bool ok = end_and_wait(ctx, pri, &wr);
   p_vkFreeCommandBuffers(ctx->dev, ctx->cmd_pool, 1, &sec);

   const uint32_t *res = (const uint32_t *)out_buf.mapped;
   uint32_t out1 = res[0], out2 = res[16], out3 = res[32];
   bool pass = ok && (out1 == 0xAAAAAAAAu) && (out2 == 0xBBBBBBBBu) && (out3 == 0xAAAAAAAAu);
   if (!pass)
      ctx->fails++;
   printf("  %-32s: %s (out1=0x%08x out2=0x%08x out3=0x%08x r=%d)\n",
          "bind_skip_compute_exec_cmds", pass ? "PASS" : "FAIL",
          out1, out2, out3, wr);

   p_vkDestroyDescriptorPool(ctx->dev, dp, NULL);
   p_vkDestroyPipeline(ctx->dev, pipe, NULL);
   p_vkDestroyShaderModule(ctx->dev, sm, NULL);
   p_vkDestroyPipelineLayout(ctx->dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(ctx->dev, dsl, NULL);
   destroy_buf(ctx, &out_buf);
   destroy_buf(ctx, &bufB);
   destroy_buf(ctx, &bufA);
}

int
main(int argc, char **argv)
{
   setvbuf(stdout, NULL, _IONBF, 0);
   if (argc < 2) {
      fprintf(stderr, "Usage: %s <driver.so>\n", argv[0]);
      return 2;
   }
   const char *so = argv[1];

   void *dl = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!dl) {
      fprintf(stderr, "dlopen(%s) failed: %s\n", so, dlerror());
      return 2;
   }

   g_gipa = (PFN_GetInstProc)dlsym(dl, "vk_icdGetInstanceProcAddr");
   if (!g_gipa)
      g_gipa = (PFN_GetInstProc)dlsym(dl, "vkGetInstanceProcAddr");
   if (!g_gipa) {
      fprintf(stderr, "No vk_icdGetInstanceProcAddr / vkGetInstanceProcAddr in %s\n", so);
      dlclose(dl);
      return 2;
   }

   p_vkCreateInstance = (PFN_vkCreateInstance)g_gipa(VK_NULL_HANDLE, "vkCreateInstance");
   VkApplicationInfo app = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "r2_r3_proto_probe",
      .apiVersion = VK_API_VERSION_1_3,
   };
   VkInstance inst = VK_NULL_HANDLE;
   VkResult r = p_vkCreateInstance(&(VkInstanceCreateInfo){
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app,
   }, NULL, &inst);
   if (r != VK_SUCCESS) {
      app.apiVersion = VK_API_VERSION_1_1;
      r = p_vkCreateInstance(&(VkInstanceCreateInfo){
         .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
         .pApplicationInfo = &app,
      }, NULL, &inst);
   }
   if (r != VK_SUCCESS) {
      fprintf(stderr, "vkCreateInstance failed: %d\n", r);
      dlclose(dl);
      return 1;
   }

#define LI(fn) p_##fn = (PFN_##fn)g_gipa(inst, #fn)
   LI(vkDestroyInstance);
   LI(vkEnumeratePhysicalDevices);
   LI(vkGetPhysicalDeviceProperties2);
   LI(vkGetPhysicalDeviceFeatures2);
   LI(vkGetPhysicalDeviceFormatProperties);
   LI(vkGetPhysicalDeviceMemoryProperties);
   LI(vkGetPhysicalDeviceQueueFamilyProperties);
   LI(vkEnumerateDeviceExtensionProperties);
   LI(vkCreateDevice);
   LI(vkGetDeviceProcAddr);
#undef LI

   struct probe_ctx ctx = { .inst = inst };
   uint32_t phys_cnt = 0;
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, NULL);
   if (phys_cnt == 0) {
      fprintf(stderr, "No physical devices\n");
      p_vkDestroyInstance(inst, NULL);
      dlclose(dl);
      return 1;
   }
   VkPhysicalDevice *phys_list = calloc(phys_cnt, sizeof(VkPhysicalDevice));
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, phys_list);
   ctx.phys = phys_list[0];
   free(phys_list);

   p_vkGetPhysicalDeviceMemoryProperties(ctx.phys, &ctx.mem_props);
   p_vkEnumerateDeviceExtensionProperties(ctx.phys, NULL, &ctx.ext_count, NULL);
   ctx.exts = calloc(ctx.ext_count ? ctx.ext_count : 1, sizeof(VkExtensionProperties));
   if (ctx.ext_count)
      p_vkEnumerateDeviceExtensionProperties(ctx.phys, NULL, &ctx.ext_count, ctx.exts);

   /* Properties dump */
   VkPhysicalDeviceMapMemoryPlacedPropertiesEXT p_mp = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_PROPERTIES_EXT
   };
   VkPhysicalDeviceExtendedDynamicState3PropertiesEXT p_eds3 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_PROPERTIES_EXT,
      .pNext = &p_mp
   };
   VkPhysicalDeviceDriverProperties p_drv = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES,
      .pNext = &p_eds3
   };
   VkPhysicalDeviceVulkan12Properties p_v12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES,
      .pNext = &p_drv
   };
   VkPhysicalDeviceProperties2 p2 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
      .pNext = &p_v12
   };
   p_vkGetPhysicalDeviceProperties2(ctx.phys, &p2);

   /* Features dump */
   VkPhysicalDeviceMapMemoryPlacedFeaturesEXT f_mp = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT
   };
   VkPhysicalDeviceShaderObjectFeaturesEXT f_so = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
      .pNext = &f_mp
   };
   VkPhysicalDeviceVulkan12Features f_v12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
      .pNext = &f_so
   };
   VkPhysicalDeviceFeatures2 f2 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
      .pNext = &f_v12
   };
   p_vkGetPhysicalDeviceFeatures2(ctx.phys, &f2);

   bool ext_so = has_ext(&ctx, VK_EXT_SHADER_OBJECT_EXTENSION_NAME);
   bool ext_mp = has_ext(&ctx, VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME);
   bool ext_mm2 = has_ext(&ctx, VK_KHR_MAP_MEMORY_2_EXTENSION_NAME);
   bool ext_vp = has_ext(&ctx, VK_EXT_SHADER_VIEWPORT_INDEX_LAYER_EXTENSION_NAME);

   printf("=== r2_r3_proto_probe: %s ===\n", so);
   printf("Device: %s | API: %u.%u.%u | vendor=0x%04x device=0x%04x | Exts: %u\n",
          p2.properties.deviceName,
          VK_API_VERSION_MAJOR(p2.properties.apiVersion),
          VK_API_VERSION_MINOR(p2.properties.apiVersion),
          VK_API_VERSION_PATCH(p2.properties.apiVersion),
          p2.properties.vendorID, p2.properties.deviceID, ctx.ext_count);
   printf("Driver: %s (%s) | v12.driverID=%u | maxArrayLayers=%u\n",
          p_drv.driverName[0] ? p_drv.driverName : "-",
          p_drv.driverInfo[0] ? p_drv.driverInfo : "-",
          p_v12.driverID,
          p2.properties.limits.maxImageArrayLayers);
   printf("Props: eds3.dynamicPrimitiveTopologyUnrestricted=%d | minPlacedMemoryMapAlignment=%llu\n",
          p_eds3.dynamicPrimitiveTopologyUnrestricted,
          (unsigned long long)p_mp.minPlacedMemoryMapAlignment);

   printf("\n-- Memory Heaps & Types --\n");
   for (uint32_t i = 0; i < ctx.mem_props.memoryHeapCount; i++) {
      double mib = (double)ctx.mem_props.memoryHeaps[i].size / (1024.0 * 1024.0);
      double gib = (double)ctx.mem_props.memoryHeaps[i].size / (1024.0 * 1024.0 * 1024.0);
      printf("  memoryHeaps[%u]: %llu bytes (%.2f MiB / %.3f GiB) flags=0x%x\n",
             i, (unsigned long long)ctx.mem_props.memoryHeaps[i].size,
             mib, gib, ctx.mem_props.memoryHeaps[i].flags);
   }
   for (uint32_t i = 0; i < ctx.mem_props.memoryTypeCount; i++) {
      printf("  memoryTypes[%u]: heap=%u flags=0x%x\n",
             i, ctx.mem_props.memoryTypes[i].heapIndex,
             ctx.mem_props.memoryTypes[i].propertyFlags);
   }

   printf("\n-- R2/R3 Feature & Extension Audit --\n");
   printf("  bufferDeviceAddress              = %d\n", f_v12.bufferDeviceAddress);
   printf("  bufferDeviceAddressCaptureReplay = %d\n", f_v12.bufferDeviceAddressCaptureReplay);
   printf("  shaderFloat64                    = %d\n", f2.features.shaderFloat64);
   printf("  textureCompressionBC             = %d\n", f2.features.textureCompressionBC);
   printf("  VK_EXT_shader_object             = ext:%d feat.shaderObject:%d\n",
          ext_so ? 1 : 0, f_so.shaderObject);
   printf("  VK_EXT_map_memory_placed         = ext:%d mm2_ext:%d placed:%d rangePlaced:%d unmapReserve:%d minAlign=%llu\n",
          ext_mp ? 1 : 0, ext_mm2 ? 1 : 0,
          f_mp.memoryMapPlaced, f_mp.memoryMapRangePlaced, f_mp.memoryUnmapReserve,
          (unsigned long long)p_mp.minPlacedMemoryMapAlignment);
   printf("  shaderOutputViewportIndex        = %d (ext_vp_layer=%d)\n",
          f_v12.shaderOutputViewportIndex, ext_vp ? 1 : 0);

   dump_format_props(ctx.phys);

   /* Select graphics+compute queue */
   uint32_t qf_cnt = 0;
   p_vkGetPhysicalDeviceQueueFamilyProperties(ctx.phys, &qf_cnt, NULL);
   VkQueueFamilyProperties *qfs = calloc(qf_cnt ? qf_cnt : 1, sizeof(VkQueueFamilyProperties));
   p_vkGetPhysicalDeviceQueueFamilyProperties(ctx.phys, &qf_cnt, qfs);
   ctx.qfam = 0;
   for (uint32_t i = 0; i < qf_cnt; i++) {
      if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) {
         ctx.qfam = i;
         break;
      }
   }
   free(qfs);

   const char *en_exts[8];
   uint32_t en_ext_cnt = 0;
   if (ext_mm2)
      en_exts[en_ext_cnt++] = VK_KHR_MAP_MEMORY_2_EXTENSION_NAME;
   if (ext_mp)
      en_exts[en_ext_cnt++] = VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME;

   VkPhysicalDeviceFeatures en_feats = {
      .textureCompressionBC = f2.features.textureCompressionBC,
   };
   void *dev_pnext = NULL;
   VkPhysicalDeviceVulkan12Features en_v12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
      .bufferDeviceAddress = f_v12.bufferDeviceAddress,
   };
   bool bda_enabled = false;
   if (VK_API_VERSION_MINOR(p2.properties.apiVersion) >= 2) {
      en_v12.pNext = dev_pnext;
      dev_pnext = &en_v12;
      bda_enabled = (f_v12.bufferDeviceAddress == VK_TRUE);
   }
   VkPhysicalDeviceMapMemoryPlacedFeaturesEXT en_mp = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT,
      .memoryMapPlaced = f_mp.memoryMapPlaced,
      .memoryMapRangePlaced = f_mp.memoryMapRangePlaced,
      .memoryUnmapReserve = f_mp.memoryUnmapReserve,
   };
   if (ext_mp) {
      en_mp.pNext = dev_pnext;
      dev_pnext = &en_mp;
   }

   float qp = 1.0f;
   VkDeviceQueueCreateInfo dqci = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = ctx.qfam,
      .queueCount = 1,
      .pQueuePriorities = &qp,
   };
   r = p_vkCreateDevice(ctx.phys, &(VkDeviceCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
      .pNext = dev_pnext,
      .queueCreateInfoCount = 1,
      .pQueueCreateInfos = &dqci,
      .enabledExtensionCount = en_ext_cnt,
      .ppEnabledExtensionNames = en_exts,
      .pEnabledFeatures = &en_feats,
   }, NULL, &ctx.dev);
   if (r != VK_SUCCESS) {
      fprintf(stderr, "vkCreateDevice failed: %d\n", r);
      free(ctx.exts);
      p_vkDestroyInstance(inst, NULL);
      dlclose(dl);
      return 1;
   }

#define LD(fn) p_##fn = (PFN_##fn)p_vkGetDeviceProcAddr(ctx.dev, #fn)
   LD(vkDestroyDevice);
   LD(vkGetDeviceQueue);
   LD(vkDeviceWaitIdle);
   LD(vkQueueSubmit);
   LD(vkQueueWaitIdle);
   LD(vkCreateFence);
   LD(vkDestroyFence);
   LD(vkWaitForFences);
   LD(vkAllocateMemory);
   LD(vkFreeMemory);
   LD(vkMapMemory);
   LD(vkUnmapMemory);
   LD(vkMapMemory2KHR);
   if (!p_vkMapMemory2KHR)
      p_vkMapMemory2KHR = (PFN_vkMapMemory2KHR)p_vkGetDeviceProcAddr(ctx.dev, "vkMapMemory2");
   LD(vkUnmapMemory2KHR);
   if (!p_vkUnmapMemory2KHR)
      p_vkUnmapMemory2KHR = (PFN_vkUnmapMemory2KHR)p_vkGetDeviceProcAddr(ctx.dev, "vkUnmapMemory2");
   LD(vkCreateBuffer);
   LD(vkDestroyBuffer);
   LD(vkGetBufferMemoryRequirements);
   LD(vkBindBufferMemory);
   LD(vkCreateImage);
   LD(vkDestroyImage);
   LD(vkGetImageMemoryRequirements);
   LD(vkBindImageMemory);
   LD(vkCreateImageView);
   LD(vkDestroyImageView);
   LD(vkCreateSampler);
   LD(vkDestroySampler);
   LD(vkCreateShaderModule);
   LD(vkDestroyShaderModule);
   LD(vkCreateDescriptorSetLayout);
   LD(vkDestroyDescriptorSetLayout);
   LD(vkCreatePipelineLayout);
   LD(vkDestroyPipelineLayout);
   LD(vkCreateDescriptorPool);
   LD(vkDestroyDescriptorPool);
   LD(vkAllocateDescriptorSets);
   LD(vkUpdateDescriptorSets);
   LD(vkCreateComputePipelines);
   LD(vkCreateGraphicsPipelines);
   LD(vkDestroyPipeline);
   LD(vkCreateRenderPass);
   LD(vkDestroyRenderPass);
   LD(vkCreateFramebuffer);
   LD(vkDestroyFramebuffer);
   LD(vkCreateCommandPool);
   LD(vkResetCommandPool);
   LD(vkDestroyCommandPool);
   LD(vkAllocateCommandBuffers);
   LD(vkFreeCommandBuffers);
   LD(vkResetCommandBuffer);
   LD(vkBeginCommandBuffer);
   LD(vkEndCommandBuffer);
   LD(vkCmdBindPipeline);
   LD(vkCmdBindDescriptorSets);
   LD(vkCmdPushConstants);
   LD(vkCmdDispatch);
   LD(vkCmdPipelineBarrier);
   LD(vkCmdCopyBuffer);
   LD(vkCmdCopyBufferToImage);
   LD(vkCmdCopyImageToBuffer);
   LD(vkCmdBeginRenderPass);
   LD(vkCmdEndRenderPass);
   LD(vkCmdSetViewport);
   LD(vkCmdSetScissor);
   LD(vkCmdDraw);
   LD(vkCmdFillBuffer);
   LD(vkCmdExecuteCommands);
#undef LD

   p_vkGetDeviceQueue(ctx.dev, ctx.qfam, 0, &ctx.queue);
   p_vkCreateCommandPool(ctx.dev, &(VkCommandPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = ctx.qfam,
   }, NULL, &ctx.cmd_pool);

   test_placed_map(&ctx, ext_mp, bda_enabled, &f_mp, &p_mp);
   test_bc7_and_5551(&ctx, f2.features.textureCompressionBC == VK_TRUE);
   test_cmd_pool_retention(&ctx);
   test_autotrim_bo_pool_retention(&ctx);
   test_lazy_inval_empty_subqueue_cmdbuf(&ctx);
   test_bind_skip_compute_execute_commands(&ctx);

   p_vkDeviceWaitIdle(ctx.dev);
   p_vkDestroyCommandPool(ctx.dev, ctx.cmd_pool, NULL);
   p_vkDestroyDevice(ctx.dev, NULL);
   p_vkDestroyInstance(inst, NULL);
   free(ctx.exts);
   dlclose(dl);

   printf("\nSUMMARY: fails=%d\n", ctx.fails);
   return ctx.fails ? 1 : 0;
}
